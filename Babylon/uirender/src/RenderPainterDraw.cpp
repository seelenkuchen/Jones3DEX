// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The painter's draw calls: fills, images and text are measured, clipped and
// turned into batched quads on the CPU.

#include "GlyphBaker.h"
#include "PainterGeometry.h"
#include "RenderPainterState.h"

#include <babylon/font/Font.h>
#include <babylon/log/Log.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Handle.h>
#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace babylon::uirender
{

    using detail::Batch;
    using detail::Vertex;
    using detail::findGlyph;
    using detail::intersect;
    using detail::intersects;
    using detail::isEmpty;
    using detail::normalizeCodepoints;
    using detail::scissorFor;
    using detail::toByte;

    namespace
    {
        // Decodes UTF-8 into codepoints, replacing each malformed byte with
        // U+FFFD. Drawing and measuring both use this, so they agree.
        std::vector<char32_t> decodeUtf8(std::string_view text)
        {
            std::vector<char32_t> codepoints;
            codepoints.reserve(text.size());

            std::size_t index = 0;
            while ( index < text.size() )
            {
                const unsigned char first = static_cast<unsigned char>(text[index]);
                if ( first < 0x80 )
                {
                    codepoints.push_back(static_cast<char32_t>(first));
                    ++index;
                    continue;
                }

                std::size_t length = 0;
                char32_t codepoint = 0;
                char32_t minimum   = 0;
                if ( (first & 0xE0u) == 0xC0u )
                {
                    length    = 2;
                    codepoint = first & 0x1Fu;
                    minimum   = 0x80;
                }
                else if ( (first & 0xF0u) == 0xE0u )
                {
                    length    = 3;
                    codepoint = first & 0x0Fu;
                    minimum   = 0x800;
                }
                else if ( (first & 0xF8u) == 0xF0u )
                {
                    length    = 4;
                    codepoint = first & 0x07u;
                    minimum   = 0x10000;
                }
                else
                {
                    codepoints.push_back(0xFFFD);
                    ++index;
                    continue;
                }

                bool valid = index + length <= text.size();
                for ( std::size_t cur = 1; valid && cur < length; ++cur )
                {
                    const unsigned char next =
                        static_cast<unsigned char>(text[index + cur]);
                    if ( (next & 0xC0u) != 0x80u )
                    {
                        valid = false;
                        break;
                    }
                    codepoint = (codepoint << 6) | (next & 0x3Fu);
                }

                if ( !valid || codepoint < minimum || codepoint > 0x10FFFF
                    || (codepoint >= 0xD800 && codepoint <= 0xDFFF) )
                {
                    codepoints.push_back(0xFFFD);
                    ++index;
                    continue;
                }

                codepoints.push_back(codepoint);
                index += length;
            }

            return codepoints;
        }
    }

    void RenderPainter::State::appendQuad(const ui::Rect& rect, float u0, float v0, float u1, float v1,
        render::TextureHandle texture, const ui::Color& color,
        const render::ScissorRect& scissor, bool snapToPixels)
    {
        if ( isEmpty(rect) )
        {
            return;
        }

        float x0 = rect.x * scale;
        float y0 = rect.y * scale;
        float x1 = (rect.x + rect.width) * scale;
        float y1 = (rect.y + rect.height) * scale;
        if ( snapToPixels )
        {
            const float pixelWidth  = std::round(x1 - x0);
            const float pixelHeight = std::round(y1 - y0);
            x0 = std::round(x0);
            y0 = std::round(y0);
            x1 = x0 + pixelWidth;
            y1 = y0 + pixelHeight;
            if ( x1 <= x0 || y1 <= y0 )
            {
                return;
            }
        }

        const float width  = static_cast<float>(targetWidth);
        const float height = static_cast<float>(targetHeight);
        const float left   = x0 * 2.0f / width - 1.0f;
        const float right  = x1 * 2.0f / width - 1.0f;
        const float top    = 1.0f - y0 * 2.0f / height;
        const float bottom = 1.0f - y1 * 2.0f / height;

        const std::uint8_t r = toByte(color.r);
        const std::uint8_t g = toByte(color.g);
        const std::uint8_t b = toByte(color.b);
        const std::uint8_t a = toByte(color.a);

        const std::uint32_t first = static_cast<std::uint32_t>(vertices.size());
        const auto addVertex = [this, r, g, b, a](float x, float y, float u, float v)
        {
            vertices.push_back(Vertex{ x, y, u, v, r, g, b, a });
        };
        addVertex(left, top, u0, v0);
        addVertex(right, top, u1, v0);
        addVertex(left, bottom, u0, v1);
        addVertex(left, bottom, u0, v1);
        addVertex(right, top, u1, v0);
        addVertex(right, bottom, u1, v1);

        if ( !batches.empty() && batches.back().texture == texture
            && batches.back().scissor == scissor )
        {
            batches.back().vertexCount += 6;
        }
        else
        {
            batches.push_back(Batch{ first, 6, texture, scissor });
        }
    }

    void RenderPainter::State::fillRect(const ui::Rect& rect, const ui::Color& color)
    {
        if ( !active || isEmpty(rect) )
        {
            return;
        }
        const std::optional<render::ScissorRect> scissor =
            scissorFor(currentClip(), scale, targetWidth, targetHeight);
        if ( !scissor )
        {
            return;
        }
        appendQuad(rect, 0.5f, 0.5f, 0.5f, 0.5f, whiteTexture, color, *scissor);
    }

    void RenderPainter::State::drawImage(ui::ImageId image, const ui::Rect& rect)
    {
        const ui::Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
        drawImage(image, rect, white);
    }

    void RenderPainter::State::drawImage(ui::ImageId image, const ui::Rect& rect,
        const ui::Color& tint)
    {
        if ( image == 0 || image > images.size() )
        {
            log::warning("RenderPainter::drawImage: unknown image {}", image);
            return;
        }
        const ImageEntry& entry = images[image - 1];
        if ( entry.texture.isNull() )
        {
            log::warning("RenderPainter::drawImage: image {} was released", image);
            return;
        }
        if ( !std::isfinite(tint.r) || !std::isfinite(tint.g) || !std::isfinite(tint.b)
            || !std::isfinite(tint.a) )
        {
            log::warning("RenderPainter::drawImage: non-finite image tint");
            return;
        }
        const ui::Color color = { std::clamp(tint.r, 0.0f, 1.0f),
            std::clamp(tint.g, 0.0f, 1.0f), std::clamp(tint.b, 0.0f, 1.0f),
            std::clamp(tint.a, 0.0f, 1.0f) };
        if ( color.a <= 0.0f || !active || isEmpty(rect) )
        {
            return;
        }
        const std::optional<render::ScissorRect> scissor =
            scissorFor(currentClip(), scale, targetWidth, targetHeight);
        if ( !scissor )
        {
            return;
        }
        appendQuad(rect, 0.0f, 0.0f, 1.0f, 1.0f, entry.texture, color, *scissor);
    }

    float RenderPainter::State::inverseBakeScale(const FontEntry& entry) const
    {
        return entry.bakeScale > 0.0f ? 1.0f / entry.bakeScale : 1.0f;
    }

    float RenderPainter::State::fontLineHeight(const FontEntry& entry) const
    {
        float lineHeight = (entry.ascent - entry.descent + entry.lineGap)
            * inverseBakeScale(entry);
        if ( !(lineHeight > 0.0f) )
        {
            lineHeight = entry.canvasPixelHeight;
        }
        return lineHeight;
    }

    float RenderPainter::State::textWidth(const FontEntry& entry, const std::vector<char32_t>& codepoints) const
    {
        if ( !entry.font )
        {
            return 0.0f;
        }

        const float inverseScale = inverseBakeScale(entry);
        float width = 0.0f;
        for ( std::size_t index = 0; index < codepoints.size(); ++index )
        {
            if ( index > 0 )
            {
                width += entry.font->kerning(codepoints[index - 1],
                    codepoints[index], entry.bakePixelHeight) * inverseScale;
            }
            if ( const font::Glyph* pGlyph =
                findGlyph(entry.codepoints, entry.glyphs, codepoints[index]) )
            {
                width += pGlyph->advance * inverseScale;
            }
        }
        return std::max(0.0f, width);
    }

    std::vector<char32_t> RenderPainter::State::normalCodepoints(const FontEntry& entry,
        std::string_view text) const
    {
        std::vector<char32_t> codepoints = decodeUtf8(text);
        normalizeCodepoints(entry.codepoints, entry.glyphs, entry.aliases, codepoints);
        return codepoints;
    }

    void RenderPainter::State::drawText(ui::FontId font, std::string_view text, const ui::Rect& rect,
        ui::TextAlign align, const ui::Color& color)
    {
        if ( font == 0 || font > fonts.size() )
        {
            log::warning("RenderPainter::drawText: unknown font {}", font);
            return;
        }
        if ( !active || text.empty() || isEmpty(rect) )
        {
            return;
        }

        const FontEntry& entry = fonts[font - 1];
        const ui::Rect visible = intersect(rect, currentClip());
        const std::optional<render::ScissorRect> scissor =
            scissorFor(visible, scale, targetWidth, targetHeight);
        if ( !scissor )
        {
            return;
        }

        const std::vector<char32_t> codepoints = normalCodepoints(entry, text);
        const float drawnWidth = textWidth(entry, codepoints);
        float penX = rect.x;
        if ( align == ui::TextAlign::Center )
        {
            penX = rect.x + (rect.width - drawnWidth) * 0.5f;
        }
        else if ( align == ui::TextAlign::Right )
        {
            penX = rect.x + rect.width - drawnWidth;
        }

        const float lineHeight = fontLineHeight(entry);
        const float lineTop    = rect.y + (rect.height - lineHeight) * 0.5f;
        const float inverseScale = inverseBakeScale(entry);
        const float baseline   = lineTop + entry.ascent * inverseScale;
        const float atlasWidth  = static_cast<float>(entry.atlasWidth);
        const float atlasHeight = static_cast<float>(entry.atlasHeight);
        const bool snapGlyphs   = (scale == entry.bakeScale);

        for ( std::size_t index = 0; index < codepoints.size(); ++index )
        {
            if ( index > 0 && entry.font )
            {
                penX += entry.font->kerning(codepoints[index - 1],
                    codepoints[index], entry.bakePixelHeight) * inverseScale;
            }

            const font::Glyph* pGlyph =
                findGlyph(entry.codepoints, entry.glyphs, codepoints[index]);
            if ( !pGlyph )
            {
                continue;
            }

            if ( pGlyph->width > 0 && pGlyph->height > 0 )
            {
                const ui::Rect destination = { penX + pGlyph->offsetX * inverseScale,
                    baseline + pGlyph->offsetY * inverseScale,
                    static_cast<float>(pGlyph->width) * inverseScale,
                    static_cast<float>(pGlyph->height) * inverseScale };
                if ( intersects(destination, visible) )
                {
                    const float u0 = static_cast<float>(pGlyph->x) / atlasWidth;
                    const float v0 = static_cast<float>(pGlyph->y) / atlasHeight;
                    const float u1 =
                        static_cast<float>(pGlyph->x + pGlyph->width) / atlasWidth;
                    const float v1 =
                        static_cast<float>(pGlyph->y + pGlyph->height) / atlasHeight;
                    appendQuad(destination, u0, v0, u1, v1, entry.atlas, color,
                        *scissor, snapGlyphs);
                }
            }

            penX += pGlyph->advance * inverseScale;
        }
    }

    ui::Size RenderPainter::State::measureText(ui::FontId font, std::string_view text) const
    {
        ui::Size size;
        if ( font == 0 || font > fonts.size() )
        {
            return size;
        }

        const FontEntry& entry = fonts[font - 1];
        const std::vector<char32_t> codepoints = normalCodepoints(entry, text);
        size.width  = textWidth(entry, codepoints);
        size.height = fontLineHeight(entry);
        return size;
    }

}
