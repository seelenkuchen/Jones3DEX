// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The glyphs of the painter's fonts: the codepoint set and the fallbacks each
// font bakes, the mapping of text onto them, and the bake into an atlas
// texture.

#include "GlyphBaker.h"

#include "RenderPainterState.h"

#include <babylon/font/Font.h>
#include <babylon/log/Log.h>
#include <babylon/render/Device.h>
#include <babylon/render/Texture.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <span>
#include <vector>

namespace babylon::uirender::detail
{
    namespace
    {
        // Common General Punctuation, the euro sign, the trade mark sign and
        // the minus sign the ui draws, symbols licence and other third-party
        // texts use beyond the Latin-1 range. Candidates only: a font that
        // does not map one of them keeps showing '?' for it, as it did before
        // they were added; the minus sign has its own fallback aliases below.
        constexpr char32_t kPunctuationCodepoints[] = {
            0x2013, 0x2014, 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E,
            0x2026, 0x2030, 0x2039, 0x203A, 0x20AC, 0x2122, 0x2212,
        };

        std::vector<char32_t> bakedCodepoints()
        {
            std::vector<char32_t> codepoints;
            codepoints.reserve(0x7F - 0x20 + 0x100 - 0xA0 + 1
                + std::size(kPunctuationCodepoints));
            for ( char32_t codepoint = 0x20; codepoint <= 0x7E; ++codepoint )
            {
                codepoints.push_back(codepoint);
            }
            for ( char32_t codepoint = 0xA0; codepoint <= 0xFF; ++codepoint )
            {
                codepoints.push_back(codepoint);
            }
            codepoints.push_back(0x2022);
            for ( const char32_t codepoint : kPunctuationCodepoints )
            {
                codepoints.push_back(codepoint);
            }
            return codepoints;
        }

        char32_t chooseGlyph(const font::Font& font, std::initializer_list<char32_t> candidates)
        {
            for ( const char32_t codepoint : candidates )
            {
                if ( font.hasGlyph(codepoint) )
                {
                    return codepoint;
                }
            }
            // The last candidate is always a baked ASCII character.
            return *std::prev(candidates.end());
        }
    }

    const font::Glyph* findGlyph(const std::vector<char32_t>& codepoints,
        const std::vector<font::Glyph>& glyphs, char32_t codepoint)
    {
        const auto it = std::find(codepoints.begin(), codepoints.end(), codepoint);
        if ( it == codepoints.end() )
        {
            return nullptr;
        }
        return &glyphs[static_cast<std::size_t>(it - codepoints.begin())];
    }

    BakedGlyphs bakedGlyphs(const font::Font& font)
    {
        BakedGlyphs baked;
        baked.codepoints = bakedCodepoints();

        // A font without one of the punctuation glyphs drops it from the
        // bake, so that codepoint is normalized to '?' as before.
        for ( const char32_t codepoint : kPunctuationCodepoints )
        {
            if ( !font.hasGlyph(codepoint) )
            {
                std::erase(baked.codepoints, codepoint);
            }
        }

        const char32_t left  = chooseGlyph(font, { 0x25C0, 0x2039, U'<' });
        const char32_t right = chooseGlyph(font, { 0x25B6, 0x203A, U'>' });
        const char32_t up    = chooseGlyph(font, { 0x25B2, U'^' });
        const char32_t down  = chooseGlyph(font, { 0x25BC, U'v' });
        const char32_t minus = chooseGlyph(font, { 0x2212, 0x2013, U'-' });

        const auto addCodepoint = [&baked](char32_t codepoint)
        {
            if ( std::find(baked.codepoints.begin(), baked.codepoints.end(), codepoint)
                == baked.codepoints.end() )
            {
                baked.codepoints.push_back(codepoint);
            }
        };
        addCodepoint(left);
        addCodepoint(right);
        addCodepoint(up);
        addCodepoint(down);
        addCodepoint(minus);

        baked.aliases = {
            { 0x25C0, left },
            { 0x25B6, right },
            { 0x25B2, up },
            { 0x25BC, down },
            { 0x2212, minus },
        };
        return baked;
    }

    void normalizeCodepoints(const std::vector<char32_t>& baked,
        const std::vector<font::Glyph>& glyphs, const std::vector<GlyphAlias>& aliases,
        std::vector<char32_t>& codepoints)
    {
        for ( char32_t& codepoint : codepoints )
        {
            for ( const GlyphAlias& alias : aliases )
            {
                if ( alias.from == codepoint )
                {
                    codepoint = alias.to;
                    break;
                }
            }

            if ( !findGlyph(baked, glyphs, codepoint) )
            {
                codepoint = U'?';
            }
        }
    }

}

namespace babylon::uirender
{

    bool RenderPainter::State::bakeFont(FontEntry& entry, float canvasPixelHeight, float pixelScale)
    {
        if ( !entry.font )
        {
            return false;
        }

        const float bakePixelHeight = canvasPixelHeight * pixelScale;
        if ( !(bakePixelHeight > 0.0f) || !std::isfinite(bakePixelHeight) )
        {
            log::warning("RenderPainter: bad font pixel height");
            return false;
        }

        const std::optional<font::FontAtlas> atlas =
            entry.font->bake(bakePixelHeight, entry.codepoints);
        if ( !atlas )
        {
            log::warning("RenderPainter: the font did not bake");
            return false;
        }

        const render::DeviceLimits& limits = device.info().limits;
        if ( atlas->width == 0 || atlas->height == 0
            || atlas->width > limits.maxTextureDimension
            || atlas->height > limits.maxTextureDimension )
        {
            log::warning("RenderPainter: the font atlas is too large for the device");
            return false;
        }

        const std::size_t pixelCount =
            static_cast<std::size_t>(atlas->width) * atlas->height;
        std::vector<std::uint8_t> rgba(pixelCount * 4u);
        for ( std::size_t index = 0; index < pixelCount; ++index )
        {
            rgba[index * 4u + 0u] = 255;
            rgba[index * 4u + 1u] = 255;
            rgba[index * 4u + 2u] = 255;
            rgba[index * 4u + 3u] = atlas->coverage[index];
        }

        const render::TextureHandle texture = device.createTexture(
            render::TextureDesc{ atlas->width, atlas->height, 1,
                render::TextureFormat::Rgba8, render::TextureUsage::Sampled });
        if ( texture.isNull() )
        {
            log::warning("RenderPainter: the font atlas texture could not be created");
            return false;
        }
        if ( !device.uploadTexture(texture, 0, std::as_bytes(std::span(rgba))) )
        {
            device.destroyTexture(texture);
            log::warning("RenderPainter: the font atlas texture could not be uploaded");
            return false;
        }

        if ( !entry.atlas.isNull() )
        {
            device.destroyTexture(entry.atlas);
        }
        entry.atlas           = texture;
        entry.atlasWidth      = atlas->width;
        entry.atlasHeight     = atlas->height;
        entry.bakeScale       = pixelScale;
        entry.bakePixelHeight = bakePixelHeight;
        entry.glyphs          = atlas->glyphs;
        entry.ascent          = atlas->ascent;
        entry.descent         = atlas->descent;
        entry.lineGap         = atlas->lineGap;
        return true;
    }

}
