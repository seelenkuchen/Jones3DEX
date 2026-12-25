// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the uirender module: the painter's state, shared by the files that
// implement it. This header is not part of the module's public interface; that
// is babylon/uirender/RenderPainter.h.

#pragma once

#include "GlyphBaker.h"

#include <babylon/font/Font.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>
#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>
#include <babylon/uirender/RenderPainter.h>

#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace babylon::uirender::detail
{

    // The vertex of ui_text.vert.hlsl: a pixel position from the top left,
    // a texture coordinate and a straight-alpha color.
    struct Vertex
    {
        float x;
        float y;
        float u;
        float v;
        std::uint8_t r;
        std::uint8_t g;
        std::uint8_t b;
        std::uint8_t a;
    };
    static_assert(sizeof(Vertex) == 20);

    // One contiguous run of quads with the same texture and scissor.
    struct Batch
    {
        std::uint32_t firstVertex = 0;
        std::uint32_t vertexCount = 0;
        render::TextureHandle texture;
        render::ScissorRect scissor;
    };

}

namespace babylon::uirender
{

    struct RenderPainter::State
    {
        struct FontEntry
        {
            std::optional<font::Font> font;
            float canvasPixelHeight = 0.0f;
            float bakeScale = 1.0f;
            float bakePixelHeight = 0.0f;
            std::vector<char32_t> codepoints;
            std::vector<font::Glyph> glyphs;
            std::vector<detail::GlyphAlias> aliases;
            float ascent  = 0.0f;
            float descent = 0.0f;
            float lineGap = 0.0f;
            render::TextureHandle atlas;
            std::uint32_t atlasWidth  = 0;
            std::uint32_t atlasHeight = 0;
        };

        struct ImageEntry
        {
            render::TextureHandle texture;
        };

        explicit State(render::Device& deviceRef) : device(deviceRef) {}

        render::Device& device;
        render::SamplerHandle sampler;
        render::TextureHandle whiteTexture;
        render::BufferHandle vertexBuffer;
        std::uint32_t vertexBufferBytes = 0;
        std::vector<std::pair<render::TextureFormat, render::PipelineHandle>> pipelines;
        std::vector<FontEntry> fonts;
        std::vector<ImageEntry> images;

        bool active = false;
        render::CommandList* list = nullptr;
        std::uint32_t targetWidth  = 0;
        std::uint32_t targetHeight = 0;
        float scale       = 1.0f;
        float canvasWidth = 0.0f;
        FrameTarget target;
        render::TextureFormat currentPipelineFormat = render::TextureFormat::Bgra8;
        std::vector<ui::Rect> clips;
        std::vector<detail::Vertex> vertices;
        std::vector<detail::Batch> batches;

        bool ensureShared();

        render::PipelineHandle ensurePipeline(render::TextureFormat format);

        // Bakes entry at canvasPixelHeight canvas units and scale device pixels
        // per canvas unit. Only a successful bake changes the entry, so a
        // failed re-bake leaves the previous atlas and its scale in place.
        bool bakeFont(FontEntry& entry, float canvasPixelHeight, float pixelScale);

        bool setScale(float newScale);

        bool startFrame(std::uint32_t width, std::uint32_t height,
            const FrameTarget& frameTarget, render::CommandList* pList);

        const ui::Rect& currentClip() const
        {
            return clips.back();
        }

        void appendQuad(const ui::Rect& rect, float u0, float v0, float u1, float v1,
            render::TextureHandle texture, const ui::Color& color,
            const render::ScissorRect& scissor, bool snapToPixels = false);

        void fillRect(const ui::Rect& rect, const ui::Color& color);

        void drawImage(ui::ImageId image, const ui::Rect& rect);

        void drawImage(ui::ImageId image, const ui::Rect& rect, const ui::Color& tint);

        float inverseBakeScale(const FontEntry& entry) const;

        float fontLineHeight(const FontEntry& entry) const;

        float textWidth(const FontEntry& entry, const std::vector<char32_t>& codepoints) const;

        std::vector<char32_t> normalCodepoints(const FontEntry& entry,
            std::string_view text) const;

        void drawText(ui::FontId font, std::string_view text, const ui::Rect& rect,
            ui::TextAlign align, const ui::Color& color);

        ui::Size measureText(ui::FontId font, std::string_view text) const;

        void resetFrame();

        bool recordFrame(render::CommandList& frameList);

        bool submitFrame();
    };

}
