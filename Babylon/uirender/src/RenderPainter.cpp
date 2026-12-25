// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/uirender/RenderPainter.h>

#include "GlyphBaker.h"
#include "PainterGeometry.h"
#include "RenderPainterState.h"

#include <babylon/render/Buffer.h>
#include <babylon/render/Device.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/shaders/babylon_uirender.h>

#include <babylon/log/Log.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>

namespace babylon::uirender
{

    using detail::Batch;
    using detail::BakedGlyphs;
    using detail::Vertex;
    using detail::bakedGlyphs;
    using detail::intersect;

    namespace
    {
        constexpr float kCanvasHeight = 480.0f;
    }

    bool RenderPainter::State::ensureShared()
    {
        if ( sampler.isNull() )
        {
            sampler = device.createSampler(render::SamplerDesc{ render::Filter::Linear,
                render::Filter::Linear, render::Filter::Nearest,
                render::AddressMode::ClampToEdge, render::AddressMode::ClampToEdge });
            if ( sampler.isNull() )
            {
                log::warning("RenderPainter: the sampler could not be created");
                return false;
            }
        }

        if ( whiteTexture.isNull() )
        {
            whiteTexture = device.createTexture(render::TextureDesc{ 1, 1, 1,
                render::TextureFormat::Rgba8, render::TextureUsage::Sampled });
            if ( whiteTexture.isNull() )
            {
                log::warning("RenderPainter: the white texture could not be created");
                return false;
            }
            const std::uint8_t pixel[4] = { 255, 255, 255, 255 };
            if ( !device.uploadTexture(whiteTexture, 0,
                std::as_bytes(std::span<const std::uint8_t>(pixel, 4))) )
            {
                device.destroyTexture(whiteTexture);
                whiteTexture = {};
                log::warning("RenderPainter: the white texture could not be uploaded");
                return false;
            }
        }

        return true;
    }

    render::PipelineHandle RenderPainter::State::ensurePipeline(render::TextureFormat format)
    {
        for ( const auto& [cachedFormat, pipeline] : pipelines )
        {
            if ( cachedFormat == format )
            {
                return pipeline;
            }
        }

        render::BlendState blend;
        blend.enabled    = true;
        blend.srcColor   = render::BlendFactor::SrcAlpha;
        blend.dstColor   = render::BlendFactor::OneMinusSrcAlpha;
        blend.colorOp    = render::BlendOp::Add;
        blend.srcAlpha   = render::BlendFactor::One;
        blend.dstAlpha   = render::BlendFactor::OneMinusSrcAlpha;
        blend.alphaOp    = render::BlendOp::Add;

        render::PipelineDesc desc;
        desc.vertexShader   = shaders::uiTextVert();
        desc.fragmentShader = shaders::uiTextFrag();
        desc.vertexLayout.bufferStrides = { sizeof(Vertex) };
        desc.vertexLayout.attributes = {
            render::VertexAttribute{ 0, 0, render::VertexFormat::Float2, 0 },
            render::VertexAttribute{ 1, 0, render::VertexFormat::Float2, 8 },
            render::VertexAttribute{ 2, 0, render::VertexFormat::UByte4Norm, 16 },
        };
        desc.primitive    = render::PrimitiveType::TriangleList;
        desc.colorTargets = { render::ColorTargetDesc{ format, blend } };

        const render::PipelineHandle pipeline = device.createPipeline(desc);
        if ( pipeline.isNull() )
        {
            log::warning("RenderPainter: the pipeline could not be created");
            return pipeline;
        }

        pipelines.emplace_back(format, pipeline);
        return pipeline;
    }

    bool RenderPainter::State::setScale(float newScale)
    {
        if ( !(newScale > 0.0f) || !std::isfinite(newScale) )
        {
            log::warning("RenderPainter::setPixelScale: bad pixel scale");
            return false;
        }

        bool ok = true;
        for ( FontEntry& entry : fonts )
        {
            if ( entry.bakeScale != newScale )
            {
                if ( !bakeFont(entry, entry.canvasPixelHeight, newScale) )
                {
                    ok = false;
                }
            }
        }
        scale = newScale;
        return ok;
    }

    bool RenderPainter::State::startFrame(std::uint32_t width, std::uint32_t height,
        const FrameTarget& frameTarget, render::CommandList* pList)
    {
        if ( active )
        {
            log::warning("RenderPainter::begin: a frame is already active");
            return false;
        }
        if ( width == 0 || height == 0 )
        {
            log::warning("RenderPainter::begin: bad target size {}x{}", width, height);
            return false;
        }

        const render::TextureFormat format = frameTarget.texture.isNull()
            ? device.info().swapchainFormat : frameTarget.format;
        if ( !device.supportsFormat(format, render::TextureUsage::ColorTarget) )
        {
            log::warning("RenderPainter::begin: the target format cannot be rendered to");
            return false;
        }

        if ( !ensureShared() )
        {
            return false;
        }
        if ( ensurePipeline(format).isNull() )
        {
            return false;
        }

        // Re-bake before any quad is recorded; a failed re-bake keeps the
        // old atlas and still lets the frame draw.
        static_cast<void>(setScale(static_cast<float>(height) / kCanvasHeight));

        target                = frameTarget;
        targetWidth           = width;
        targetHeight          = height;
        canvasWidth           = static_cast<float>(width) / scale;
        clips.clear();
        clips.push_back(ui::Rect{ 0.0f, 0.0f, canvasWidth, kCanvasHeight });
        vertices.clear();
        batches.clear();
        currentPipelineFormat = format;
        list                  = pList;
        active                = true;
        return true;
    }

    void RenderPainter::State::resetFrame()
    {
        vertices.clear();
        batches.clear();
        clips.clear();
        target = FrameTarget{};
        list   = nullptr;
    }

    bool RenderPainter::State::recordFrame(render::CommandList& frameList)
    {
        if ( vertices.size()
            > std::numeric_limits<std::uint32_t>::max() / sizeof(Vertex) )
        {
            log::warning("RenderPainter: the frame has too many vertices");
            return false;
        }
        const std::uint32_t vertexBytes =
            static_cast<std::uint32_t>(vertices.size() * sizeof(Vertex));
        if ( vertexBytes > 0 )
        {
            if ( vertexBuffer.isNull() || vertexBufferBytes < vertexBytes )
            {
                if ( !vertexBuffer.isNull() )
                {
                    device.destroyBuffer(vertexBuffer);
                }
                vertexBuffer = device.createBuffer(
                    render::BufferDesc{ vertexBytes, render::BufferUsage::Vertex });
                vertexBufferBytes = vertexBytes;
                if ( vertexBuffer.isNull() )
                {
                    log::warning("RenderPainter: the vertex buffer could not be created");
                    return false;
                }
            }
            frameList.updateBuffer(vertexBuffer, 0,
                std::as_bytes(std::span<const Vertex>(vertices.data(), vertices.size())));
        }

        render::PassDesc pass;
        render::ColorAttachment attachment;
        attachment.target = target.texture;
        attachment.mip    = 0;
        attachment.load   = target.load;
        attachment.store  = render::StoreOp::Store;
        attachment.clear  = target.clear;
        pass.colorTargets = { attachment };
        if ( !frameList.beginPass(pass) )
        {
            return false;
        }

        frameList.setViewport(render::Viewport{ 0.0f, 0.0f,
            static_cast<float>(targetWidth), static_cast<float>(targetHeight),
            0.0f, 1.0f });

        if ( !batches.empty() )
        {
            bool pipelineSet = false;
            for ( const auto& [format, pipeline] : pipelines )
            {
                if ( format == currentPipelineFormat )
                {
                    frameList.setPipeline(pipeline);
                    pipelineSet = true;
                    break;
                }
            }
            if ( !pipelineSet )
            {
                log::warning("RenderPainter: the frame's pipeline is missing");
                return false;
            }
            frameList.bindVertexBuffer(0, vertexBuffer);

            render::TextureHandle boundTexture;
            for ( const Batch& batch : batches )
            {
                frameList.setScissor(batch.scissor);
                if ( batch.texture != boundTexture )
                {
                    frameList.bindTexture(render::ShaderStage::Fragment, 0, batch.texture,
                        sampler);
                    boundTexture = batch.texture;
                }
                frameList.draw(batch.vertexCount, batch.firstVertex);
            }
        }

        if ( !frameList.endPass() )
        {
            return false;
        }
        return true;
    }

    bool RenderPainter::State::submitFrame()
    {
        render::CommandList frameList = device.beginFrame();
        if ( !recordFrame(frameList) )
        {
            return false;
        }
        return device.submit(frameList);
    }

    RenderPainter::RenderPainter(render::Device& device)
        : m_state(std::make_unique<State>(device))
    {
    }

    RenderPainter::~RenderPainter()
    {
        for ( State::FontEntry& entry : m_state->fonts )
        {
            if ( !entry.atlas.isNull() )
            {
                m_state->device.destroyTexture(entry.atlas);
            }
        }
        for ( State::ImageEntry& entry : m_state->images )
        {
            if ( !entry.texture.isNull() )
            {
                m_state->device.destroyTexture(entry.texture);
            }
        }
        for ( const auto& entry : m_state->pipelines )
        {
            m_state->device.destroyPipeline(entry.second);
        }
        if ( !m_state->vertexBuffer.isNull() )
        {
            m_state->device.destroyBuffer(m_state->vertexBuffer);
        }
        if ( !m_state->whiteTexture.isNull() )
        {
            m_state->device.destroyTexture(m_state->whiteTexture);
        }
        if ( !m_state->sampler.isNull() )
        {
            m_state->device.destroySampler(m_state->sampler);
        }
    }

    ui::FontId RenderPainter::addFont(const font::Font& font, float pixelHeight)
    {
        if ( !(pixelHeight > 0.0f) || !std::isfinite(pixelHeight) )
        {
            log::warning("RenderPainter::addFont: bad pixel height");
            return 0;
        }

        State::FontEntry entry;
        entry.font              = font;
        entry.canvasPixelHeight = pixelHeight;
        const BakedGlyphs baked = bakedGlyphs(font);
        entry.codepoints        = baked.codepoints;
        entry.aliases           = baked.aliases;
        if ( !m_state->bakeFont(entry, pixelHeight, m_state->scale) )
        {
            return 0;
        }

        m_state->fonts.push_back(std::move(entry));
        return static_cast<ui::FontId>(m_state->fonts.size());
    }

    bool RenderPainter::setPixelScale(float pixelsPerCanvasUnit)
    {
        if ( m_state->active )
        {
            log::warning("RenderPainter::setPixelScale: a frame is already active");
            return false;
        }
        return m_state->setScale(pixelsPerCanvasUnit);
    }

    ui::ImageId RenderPainter::addImage(const image::Image& image)
    {
        if ( image.width == 0 || image.height == 0 || image.pixels.empty() )
        {
            log::warning("RenderPainter::addImage: empty image");
            return 0;
        }

        const std::uint64_t expected =
            static_cast<std::uint64_t>(image.width) * image.height * 4u;
        if ( expected != static_cast<std::uint64_t>(image.pixels.size()) )
        {
            log::warning("RenderPainter::addImage: image size does not match its dimensions");
            return 0;
        }

        const render::DeviceLimits& limits = m_state->device.info().limits;
        if ( image.width > limits.maxTextureDimension
            || image.height > limits.maxTextureDimension )
        {
            log::warning("RenderPainter::addImage: the image is too large for the device");
            return 0;
        }

        const render::TextureHandle texture = m_state->device.createTexture(
            render::TextureDesc{ image.width, image.height, 1, render::TextureFormat::Rgba8,
                render::TextureUsage::Sampled });
        if ( texture.isNull() )
        {
            log::warning("RenderPainter::addImage: the texture could not be created");
            return 0;
        }
        if ( !m_state->device.uploadTexture(texture, 0, std::as_bytes(std::span(image.pixels))) )
        {
            m_state->device.destroyTexture(texture);
            log::warning("RenderPainter::addImage: the texture could not be uploaded");
            return 0;
        }

        m_state->images.push_back(State::ImageEntry{ texture });
        return static_cast<ui::ImageId>(m_state->images.size());
    }

    void RenderPainter::releaseImage(ui::ImageId image)
    {
        if ( m_state->active )
        {
            log::warning("RenderPainter::releaseImage: a frame is active");
            return;
        }
        if ( image == 0 || image > m_state->images.size() )
        {
            return;
        }

        State::ImageEntry& entry = m_state->images[image - 1];
        if ( !entry.texture.isNull() )
        {
            m_state->device.destroyTexture(entry.texture);
            entry.texture = {};
        }
    }

    bool RenderPainter::begin(std::uint32_t targetWidth, std::uint32_t targetHeight,
        const FrameTarget& target)
    {
        return m_state->startFrame(targetWidth, targetHeight, target, nullptr);
    }

    bool RenderPainter::begin(render::CommandList& frameList, std::uint32_t targetWidth,
        std::uint32_t targetHeight, const FrameTarget& target)
    {
        return m_state->startFrame(targetWidth, targetHeight, target, &frameList);
    }

    bool RenderPainter::end()
    {
        if ( !m_state->active )
        {
            log::warning("RenderPainter::end: no frame is active");
            return false;
        }

        m_state->active = false;
        const bool recorded = m_state->list
            ? m_state->recordFrame(*m_state->list)
            : m_state->submitFrame();
        m_state->resetFrame();
        return recorded;
    }

    void RenderPainter::fillRect(const ui::Rect& rect, const ui::Color& color)
    {
        m_state->fillRect(rect, color);
    }

    void RenderPainter::drawImage(ui::ImageId image, const ui::Rect& rect)
    {
        m_state->drawImage(image, rect);
    }

    void RenderPainter::drawImage(ui::ImageId image, const ui::Rect& rect,
        const ui::Color& tint)
    {
        m_state->drawImage(image, rect, tint);
    }

    void RenderPainter::drawText(ui::FontId font, std::string_view text, const ui::Rect& rect,
        ui::TextAlign align, const ui::Color& color)
    {
        m_state->drawText(font, text, rect, align, color);
    }

    ui::Size RenderPainter::measureText(ui::FontId font, std::string_view text) const
    {
        return m_state->measureText(font, text);
    }

    void RenderPainter::pushClip(const ui::Rect& rect)
    {
        if ( !m_state->active )
        {
            return;
        }
        m_state->clips.push_back(intersect(rect, m_state->currentClip()));
    }

    void RenderPainter::popClip()
    {
        if ( !m_state->active )
        {
            return;
        }
        if ( m_state->clips.size() <= 1 )
        {
            log::warning("RenderPainter::popClip: no matching pushClip");
            return;
        }
        m_state->clips.pop_back();
    }

}
