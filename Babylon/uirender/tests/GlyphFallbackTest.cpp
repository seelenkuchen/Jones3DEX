// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/uirender/RenderPainter.h>

#include <babylon/font/Font.h>
#include <babylon/render/Device.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Texture.h>

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#ifndef BABYLON_UIRENDER_TEST_FONT
#error "BABYLON_UIRENDER_TEST_FONT must name the committed Jost font"
#endif
#ifndef BABYLON_UIRENDER_TEST_CINZEL_FONT
#error "BABYLON_UIRENDER_TEST_CINZEL_FONT must name the committed Cinzel font"
#endif

namespace
{
    using namespace babylon::uirender;
    using babylon::render::NullDevice;
    using babylon::render::RecordedCommand;
    using babylon::render::UpdateBuffer;

    const babylon::ui::Color kWhite = { 1.0f, 1.0f, 1.0f, 1.0f };

    std::vector<std::byte> readFont(const char* path)
    {
        std::FILE* pFile = nullptr;
#ifdef _MSC_VER
        REQUIRE(fopen_s(&pFile, path, "rb") == 0);
#else
        pFile = std::fopen(path, "rb");
#endif
        REQUIRE(pFile);
        REQUIRE(std::fseek(pFile, 0, SEEK_END) == 0);
        const long size = std::ftell(pFile);
        REQUIRE(size >= 0);
        REQUIRE(std::fseek(pFile, 0, SEEK_SET) == 0);

        std::vector<std::byte> data(static_cast<std::size_t>(size));
        if ( !data.empty() )
        {
            REQUIRE(std::fread(data.data(), 1, data.size(), pFile) == data.size());
        }
        std::fclose(pFile);
        return data;
    }

    std::optional<babylon::font::Font> loadFont(const char* path)
    {
        return babylon::font::Font::load(readFont(path));
    }

    // Mirrors the candidate order in GlyphBaker.cpp.
    std::vector<char32_t> bakedCodepoints()
    {
        std::vector<char32_t> codepoints;
        for ( char32_t codepoint = 0x20; codepoint <= 0x7E; ++codepoint )
        {
            codepoints.push_back(codepoint);
        }
        for ( char32_t codepoint = 0xA0; codepoint <= 0xFF; ++codepoint )
        {
            codepoints.push_back(codepoint);
        }
        codepoints.push_back(0x2022);
        for ( const char32_t codepoint : { 0x2013, 0x2014, 0x2018, 0x2019, 0x201A,
            0x201C, 0x201D, 0x201E, 0x2026, 0x2030, 0x2039, 0x203A, 0x20AC, 0x2122,
            0x2212 } )
        {
            codepoints.push_back(codepoint);
        }
        return codepoints;
    }

    std::string utf8(char32_t codepoint)
    {
        std::string text;
        if ( codepoint < 0x80 )
        {
            text.push_back(static_cast<char>(codepoint));
        }
        else if ( codepoint < 0x800 )
        {
            text.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
            text.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        }
        else
        {
            text.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
            text.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
            text.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        }
        return text;
    }

    float advanceOf(const babylon::font::Font& font, char32_t codepoint)
    {
        const std::vector<char32_t> codepoints = bakedCodepoints();
        const std::optional<babylon::font::FontAtlas> atlas = font.bake(32.0f, codepoints);
        REQUIRE(atlas.has_value());
        const auto it = std::find(codepoints.begin(), codepoints.end(), codepoint);
        REQUIRE(it != codepoints.end());
        return atlas->glyphs[static_cast<std::size_t>(it - codepoints.begin())].advance;
    }

    std::uint16_t readU16(const std::vector<std::byte>& bytes, std::size_t offset)
    {
        return static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(bytes[offset]) << 8)
            | static_cast<std::uint16_t>(bytes[offset + 1]));
    }

    std::uint32_t readU32(const std::vector<std::byte>& bytes, std::size_t offset)
    {
        return (static_cast<std::uint32_t>(bytes[offset]) << 24)
            | (static_cast<std::uint32_t>(bytes[offset + 1]) << 16)
            | (static_cast<std::uint32_t>(bytes[offset + 2]) << 8)
            | static_cast<std::uint32_t>(bytes[offset + 3]);
    }

    void writeU16(std::vector<std::byte>& bytes, std::size_t offset, std::uint16_t value)
    {
        bytes[offset] = static_cast<std::byte>((value >> 8) & 0xFFu);
        bytes[offset + 1] = static_cast<std::byte>(value & 0xFFu);
    }

    // Makes a copy of a TrueType font whose cmap no longer maps codepoint,
    // by editing the format 4 segment or glyphIdArray entry that maps it.
    bool removeCmapCodepoint(std::vector<std::byte>& bytes, char32_t codepoint)
    {
        if ( bytes.size() < 12 || codepoint > 0xFFFF )
        {
            return false;
        }
        const std::uint16_t tableCount = readU16(bytes, 4);
        std::size_t cmap = 0;
        for ( std::uint16_t i = 0; i < tableCount; ++i )
        {
            const std::size_t record = 12u + static_cast<std::size_t>(i) * 16u;
            if ( bytes[record] == std::byte{ 'c' } && bytes[record + 1] == std::byte{ 'm' }
                && bytes[record + 2] == std::byte{ 'a' }
                && bytes[record + 3] == std::byte{ 'p' } )
            {
                cmap = readU32(bytes, record + 8);
                break;
            }
        }
        if ( cmap == 0 )
        {
            return false;
        }
        const std::uint16_t subtableCount = readU16(bytes, cmap + 2);
        std::size_t subtable = 0;
        for ( std::uint16_t i = 0; i < subtableCount; ++i )
        {
            const std::size_t record = cmap + 4u + static_cast<std::size_t>(i) * 8u;
            const std::uint16_t platform = readU16(bytes, record);
            const std::uint16_t encoding = readU16(bytes, record + 2);
            if ( platform == 0 || (platform == 3 && (encoding == 1 || encoding == 10)) )
            {
                subtable = cmap + readU32(bytes, record + 4);
            }
        }
        if ( subtable == 0 || readU16(bytes, subtable) != 4 )
        {
            return false;
        }
        const std::uint16_t segCount = static_cast<std::uint16_t>(readU16(bytes, subtable + 6) / 2u);
        const std::size_t endCodes = subtable + 14u;
        const std::size_t startCodes = endCodes + 2u * segCount + 2u;
        const std::size_t idRangeOffsets = startCodes + 4u * segCount;
        for ( std::uint16_t i = 0; i < segCount; ++i )
        {
            const std::uint16_t start = readU16(bytes, startCodes + 2u * i);
            const std::uint16_t end = readU16(bytes, endCodes + 2u * i);
            if ( codepoint < start || codepoint > end )
            {
                continue;
            }
            const std::uint16_t rangeOffset = readU16(bytes, idRangeOffsets + 2u * i);
            if ( rangeOffset != 0 )
            {
                const std::size_t address = idRangeOffsets + 2u * i + rangeOffset
                    + 2u * static_cast<std::size_t>(codepoint - start);
                if ( address + 2u > bytes.size() )
                {
                    return false;
                }
                writeU16(bytes, address, 0);
                return true;
            }
            if ( start == end )
            {
                return false;
            }
            if ( codepoint - start <= end - codepoint )
            {
                writeU16(bytes, startCodes + 2u * i, static_cast<std::uint16_t>(codepoint + 1u));
            }
            else
            {
                writeU16(bytes, endCodes + 2u * i, static_cast<std::uint16_t>(codepoint - 1u));
            }
            return true;
        }
        return false;
    }

    std::pair<float, float> drawnGlyphUV(const babylon::font::Font& font,
        const std::string& text)
    {
        NullDevice device;
        RenderPainter painter(device);
        const babylon::ui::FontId id = painter.addFont(font, 32.0f);
        REQUIRE(id != 0);
        REQUIRE(painter.begin(480, 480));
        painter.drawText(id, text, babylon::ui::Rect{ 10.0f, 10.0f, 460.0f, 40.0f },
            babylon::ui::TextAlign::Left, kWhite);
        REQUIRE(painter.end());

        const UpdateBuffer* pUpdate = nullptr;
        for ( const RecordedCommand& command : device.recorded() )
        {
            if ( const UpdateBuffer* pFound = std::get_if<UpdateBuffer>(&command) )
            {
                pUpdate = pFound;
                break;
            }
        }
        REQUIRE(pUpdate != nullptr);
        REQUIRE(pUpdate->data.size() >= 20u);
        float u = 0.0f;
        float v = 0.0f;
        std::memcpy(&u, pUpdate->data.data() + 8u, sizeof(u));
        std::memcpy(&v, pUpdate->data.data() + 12u, sizeof(v));
        return { u, v };
    }

    void checkMinusGlyph(const babylon::font::Font& font, char32_t expected)
    {
        NullDevice device;
        RenderPainter painter(device);
        const babylon::ui::FontId id = painter.addFont(font, 32.0f);
        REQUIRE(id != 0);

        const std::string minus = utf8(0x2212);
        const std::string fallback = utf8(expected);
        const std::string question = "?";

        const float advance = advanceOf(font, expected);
        CHECK(painter.measureText(id, minus).width == doctest::Approx(advance));
        CHECK(painter.measureText(id, minus).width
            == doctest::Approx(painter.measureText(id, fallback).width));
        CHECK(painter.measureText(id, minus).width
            != doctest::Approx(painter.measureText(id, question).width));

        const std::pair<float, float> minusUV = drawnGlyphUV(font, minus);
        const std::pair<float, float> fallbackUV = drawnGlyphUV(font, fallback);
        const std::pair<float, float> questionUV = drawnGlyphUV(font, question);
        CHECK(minusUV == fallbackUV);
        CHECK(minusUV != questionUV);
    }
}

TEST_CASE("The shipped menu fonts give U+2212 its own glyph, not a question mark")
{
    for ( const char* path : { BABYLON_UIRENDER_TEST_FONT, BABYLON_UIRENDER_TEST_CINZEL_FONT } )
    {
        const std::optional<babylon::font::Font> font = loadFont(path);
        REQUIRE(font.has_value());
        REQUIRE(font->hasGlyph(0x2212));
        checkMinusGlyph(*font, 0x2212);
    }
}

TEST_CASE("U+2212 falls back to the en dash and then to the hyphen")
{
    const std::vector<std::byte> original = readFont(BABYLON_UIRENDER_TEST_FONT);

    std::vector<std::byte> noMinus = original;
    REQUIRE(removeCmapCodepoint(noMinus, 0x2212));
    const std::optional<babylon::font::Font> enDashFont =
        babylon::font::Font::load(std::move(noMinus));
    REQUIRE(enDashFont.has_value());
    CHECK_FALSE(enDashFont->hasGlyph(0x2212));
    REQUIRE(enDashFont->hasGlyph(0x2013));
    checkMinusGlyph(*enDashFont, 0x2013);

    std::vector<std::byte> noMinusOrDash = original;
    REQUIRE(removeCmapCodepoint(noMinusOrDash, 0x2212));
    REQUIRE(removeCmapCodepoint(noMinusOrDash, 0x2013));
    const std::optional<babylon::font::Font> hyphenFont =
        babylon::font::Font::load(std::move(noMinusOrDash));
    REQUIRE(hyphenFont.has_value());
    CHECK_FALSE(hyphenFont->hasGlyph(0x2212));
    CHECK_FALSE(hyphenFont->hasGlyph(0x2013));
    REQUIRE(hyphenFont->hasGlyph(U'-'));
    checkMinusGlyph(*hyphenFont, U'-');
}
