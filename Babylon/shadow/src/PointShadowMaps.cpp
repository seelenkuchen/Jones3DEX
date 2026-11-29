// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/shadow/PointShadowMaps.h>

#include "PointShadowMapsInternal.h"

#include <babylon/shadow/StaticCasterSet.h>

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <babylon/shaders/babylon_shadow.h>

#include <babylon/log/Log.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

namespace babylon::shadow
{
namespace
{

    constexpr std::uint32_t kMinFaceSize = 64;
    constexpr std::uint32_t kMaxFaceSize = 2048;

    constexpr render::TextureUsage kDepthUsage =
        render::TextureUsage::DepthTarget | render::TextureUsage::Sampled;

}

    struct PointShadowMaps::Impl
    {
        render::TextureHandle texture;
        render::PipelineHandle pipeline;
        render::SamplerHandle sampler;
        render::BufferHandle vertexBuffer;
        std::uint64_t vertexCapacityBytes = 0;
        PointShadowMapsDesc desc{};
        PointShadowUniforms uniforms{};
        std::size_t numSlots = 0;
        Matrix4 viewToWorld{};
        bool worldAnchored = false;
        bool open = false;
        bool valid = false;
        bool failureWarned = false;
    };

    PointShadowMaps::PointShadowMaps(render::Device& device)
        : m_device(device)
        , m_impl(std::make_unique<Impl>())
    {
    }

    PointShadowMaps::~PointShadowMaps()
    {
        close();
    }

    bool PointShadowMaps::open(const PointShadowMapsDesc& desc)
    {
        if ( m_impl->open )
        {
            close();
        }

        if ( desc.faceSize < kMinFaceSize || desc.faceSize > kMaxFaceSize )
        {
            log::warning("shadow: point open: the face size {} is outside {}..{}", desc.faceSize,
                kMinFaceSize, kMaxFaceSize);
            return false;
        }

        const render::DeviceInfo& info = m_device.info();
        if ( desc.faceSize > info.limits.maxTextureDimension )
        {
            log::warning("shadow: point open: the face size {} is above the device maximum {}",
                desc.faceSize, info.limits.maxTextureDimension);
            return false;
        }
        if ( kPointShadowLayers > info.limits.maxTextureLayers )
        {
            log::warning("shadow: point open: {} layers are above the device maximum {}",
                kPointShadowLayers, info.limits.maxTextureLayers);
            return false;
        }
        if ( !std::isfinite(desc.nearPlane) || desc.nearPlane <= 0.0f )
        {
            log::warning("shadow: point open: the near plane {} is not positive", desc.nearPlane);
            return false;
        }
        if ( !std::isfinite(desc.depthBiasConstant) || !std::isfinite(desc.depthBiasSlope) )
        {
            log::warning("shadow: point open: the depth bias is not finite");
            return false;
        }

        render::TextureFormat depthFormat = render::TextureFormat::D32F;
        if ( !m_device.supportsFormat(depthFormat, kDepthUsage) )
        {
            depthFormat = render::TextureFormat::D24S8;
            if ( !m_device.supportsFormat(depthFormat, kDepthUsage) )
            {
                log::warning("shadow: point open: the device supports no sampled depth format");
                return false;
            }
        }

        m_impl->open = true;
        m_impl->desc = desc;

        m_impl->texture = m_device.createTexture(render::TextureDesc{ desc.faceSize, desc.faceSize,
            1, depthFormat, kDepthUsage, static_cast<std::uint32_t>(kPointShadowLayers) });
        if ( m_impl->texture.isNull() )
        {
            close();
            return false;
        }

        render::PipelineDesc pipelineDesc;
        pipelineDesc.vertexShader   = shaders::pointCasterVert();
        pipelineDesc.fragmentShader = shaders::pointCasterFrag();
        pipelineDesc.vertexLayout.bufferStrides = { 3 * sizeof(float) };
        pipelineDesc.vertexLayout.attributes = {
            render::VertexAttribute{ 0, 0, render::VertexFormat::Float3, 0 },
        };
        pipelineDesc.primitive   = render::PrimitiveType::TriangleList;
        pipelineDesc.depthFormat = depthFormat;
        pipelineDesc.depth.testEnabled       = true;
        pipelineDesc.depth.writeEnabled      = true;
        pipelineDesc.depth.compare           = render::CompareOp::LessOrEqual;
        pipelineDesc.depth.depthBiasConstant = desc.depthBiasConstant;
        pipelineDesc.depth.depthBiasSlope    = desc.depthBiasSlope;
        pipelineDesc.cull                    = render::CullMode::None;
        m_impl->pipeline = m_device.createPipeline(pipelineDesc);
        if ( m_impl->pipeline.isNull() )
        {
            close();
            return false;
        }

        render::SamplerDesc samplerDesc;
        samplerDesc.minFilter = render::Filter::Linear;
        samplerDesc.magFilter = render::Filter::Linear;
        samplerDesc.mipFilter = render::Filter::Nearest;
        samplerDesc.addressU  = render::AddressMode::ClampToEdge;
        samplerDesc.addressV  = render::AddressMode::ClampToEdge;
        samplerDesc.compare   = render::CompareOp::LessOrEqual;
        m_impl->sampler = m_device.createSampler(samplerDesc);
        if ( m_impl->sampler.isNull() )
        {
            close();
            return false;
        }

        m_impl->vertexCapacityBytes = std::min(pointdetail::kInitialVertexBytes,
            static_cast<std::uint64_t>(info.limits.maxBufferSize));
        if ( m_impl->vertexCapacityBytes < 3 * sizeof(float) )
        {
            log::warning("shadow: point open: the device's buffer limit is too small for a caster");
            close();
            return false;
        }
        m_impl->vertexBuffer = m_device.createBuffer(render::BufferDesc{
            static_cast<std::uint32_t>(m_impl->vertexCapacityBytes),
            render::BufferUsage::Vertex });
        if ( m_impl->vertexBuffer.isNull() )
        {
            close();
            return false;
        }

        m_impl->uniforms = PointShadowUniforms{};
        m_impl->numSlots = 0;
        m_impl->valid = false;
        m_impl->failureWarned = false;
        return true;
    }

    void PointShadowMaps::close()
    {
        if ( !m_impl->open )
        {
            return;
        }

        if ( !m_impl->vertexBuffer.isNull() )
        {
            m_device.destroyBuffer(m_impl->vertexBuffer);
            m_impl->vertexBuffer = {};
        }
        if ( !m_impl->sampler.isNull() )
        {
            m_device.destroySampler(m_impl->sampler);
            m_impl->sampler = {};
        }
        if ( !m_impl->pipeline.isNull() )
        {
            m_device.destroyPipeline(m_impl->pipeline);
            m_impl->pipeline = {};
        }
        if ( !m_impl->texture.isNull() )
        {
            m_device.destroyTexture(m_impl->texture);
            m_impl->texture = {};
        }

        m_impl->vertexCapacityBytes = 0;
        m_impl->desc                = PointShadowMapsDesc{};
        m_impl->uniforms            = PointShadowUniforms{};
        m_impl->numSlots            = 0;
        m_impl->viewToWorld         = {};
        m_impl->worldAnchored       = false;
        m_impl->open                = false;
        m_impl->valid               = false;
        m_impl->failureWarned       = false;
    }

    bool PointShadowMaps::isOpen() const
    {
        return m_impl->open;
    }

    void PointShadowMaps::setViewToWorld(const Matrix4& viewToWorld)
    {
        m_impl->viewToWorld = viewToWorld;
        m_impl->worldAnchored = true;
    }

    void PointShadowMaps::clearViewToWorld()
    {
        if ( !m_impl->worldAnchored )
        {
            return;
        }
        m_impl->viewToWorld = {};
        m_impl->worldAnchored = false;
    }

    bool PointShadowMaps::record(render::CommandList& list,
        std::span<const PointLightShadowDesc> lights,
        std::span<const CasterBatch> sharedCasters)
    {
        Impl& impl = *m_impl;
        if ( !impl.open )
        {
            return pointdetail::failRecord(impl.failureWarned, impl.valid,
                "the point shadow maps are not open");
        }
        if ( list.inPass() )
        {
            return pointdetail::failRecord(impl.failureWarned, impl.valid,
                "the command list is inside a pass");
        }
        if ( lights.empty() )
        {
            return pointdetail::failRecord(impl.failureWarned, impl.valid,
                "there are no point lights");
        }
        if ( lights.size() > kMaxPointShadowLights )
        {
            return pointdetail::failRecord(impl.failureWarned, impl.valid,
                "there are more point lights than slots");
        }

        for ( const PointLightShadowDesc& light : lights )
        {
            for ( int axis = 0; axis < 3; ++axis )
            {
                if ( !std::isfinite(light.position[axis]) )
                {
                    return pointdetail::failRecord(impl.failureWarned, impl.valid,
                        "a light position is not finite");
                }
            }
            if ( !std::isfinite(light.farRadius) || light.farRadius <= impl.desc.nearPlane )
            {
                return pointdetail::failRecord(impl.failureWarned, impl.valid,
                    "a light's far radius is not beyond the near plane");
            }
            if ( !std::isfinite(light.ignoreRadius) || light.ignoreRadius < 0.0f
                || light.ignoreRadius >= light.farRadius )
            {
                return pointdetail::failRecord(impl.failureWarned, impl.valid,
                    "a light's ignore radius is outside 0..farRadius");
            }
        }

        // Validate every batch and gather the drawn per-frame vertices once,
        // before any command is recorded.
        std::vector<float> vertices;
        std::vector<std::size_t> sharedFirst(sharedCasters.size(), 0);
        std::vector<std::vector<std::size_t>> extraFirst(lights.size());
        std::uint64_t uploadVertices = 0;
        const std::uint64_t maxVertices =
            std::numeric_limits<std::uint32_t>::max() / (3 * sizeof(float));

        for ( std::size_t index = 0; index < sharedCasters.size(); ++index )
        {
            const CasterBatch& batch = sharedCasters[index];
            if ( const char* const error = pointdetail::batchError(batch) )
            {
                return pointdetail::failRecord(impl.failureWarned, impl.valid, error);
            }
            if ( batch.pStatic != nullptr || batch.numVertices == 0 )
            {
                continue;
            }
            if ( batch.numVertices > maxVertices - uploadVertices )
            {
                return pointdetail::failRecord(impl.failureWarned, impl.valid,
                    "the casters do not fit in the vertex buffer");
            }
            sharedFirst[index] = static_cast<std::size_t>(uploadVertices);
            uploadVertices += batch.numVertices;
            vertices.insert(vertices.end(), batch.pPositions,
                batch.pPositions + batch.numVertices * 3);
        }

        for ( std::size_t slot = 0; slot < lights.size(); ++slot )
        {
            const std::span<const CasterBatch> extras = lights[slot].extraCasters;
            extraFirst[slot].assign(extras.size(), 0);
            for ( std::size_t index = 0; index < extras.size(); ++index )
            {
                const CasterBatch& batch = extras[index];
                if ( const char* const error = pointdetail::batchError(batch) )
                {
                    return pointdetail::failRecord(impl.failureWarned, impl.valid, error);
                }
                if ( batch.pStatic != nullptr || batch.numVertices == 0 )
                {
                    continue;
                }
                if ( batch.numVertices > maxVertices - uploadVertices )
                {
                    return pointdetail::failRecord(impl.failureWarned, impl.valid,
                        "the casters do not fit in the vertex buffer");
                }
                extraFirst[slot][index] = static_cast<std::size_t>(uploadVertices);
                uploadVertices += batch.numVertices;
                vertices.insert(vertices.end(), batch.pPositions,
                    batch.pPositions + batch.numVertices * 3);
            }
        }

        const std::uint64_t vertexBytes = uploadVertices * 3 * sizeof(float);
        if ( vertexBytes > m_device.info().limits.maxBufferSize )
        {
            return pointdetail::failRecord(impl.failureWarned, impl.valid,
                "the casters do not fit in the vertex buffer");
        }
        if ( vertexBytes > 0 )
        {
            if ( !pointdetail::ensureVertexCapacity(m_device, impl.vertexBuffer,
                    impl.vertexCapacityBytes, vertexBytes) )
            {
                return pointdetail::failRecord(impl.failureWarned, impl.valid,
                    "the vertex buffer could not be grown");
            }
            list.updateBuffer(impl.vertexBuffer, 0,
                std::as_bytes(std::span(vertices.data(), vertices.size())));
        }

        PointShadowUniforms next{};
        Matrix4 viewToFaceAxes = identity();
        if ( impl.worldAnchored )
        {
            viewToFaceAxes = impl.viewToWorld;
            viewToFaceAxes.m[3]  = 0.0f;
            viewToFaceAxes.m[7]  = 0.0f;
            viewToFaceAxes.m[11] = 0.0f;
        }
        next.viewToFaceAxes = viewToFaceAxes;

        for ( std::size_t slot = 0; slot < lights.size(); ++slot )
        {
            const PointLightShadowDesc& light = lights[slot];
            next.lightPositionFar[slot][0] = light.position[0];
            next.lightPositionFar[slot][1] = light.position[1];
            next.lightPositionFar[slot][2] = light.position[2];
            next.lightPositionFar[slot][3] = light.farRadius;

            float lightForFace[3];
            if ( impl.worldAnchored )
            {
                float lightWorld[4];
                transformPoint(impl.viewToWorld, light.position, lightWorld);
                lightForFace[0] = lightWorld[0];
                lightForFace[1] = lightWorld[1];
                lightForFace[2] = lightWorld[2];
            }
            else
            {
                lightForFace[0] = light.position[0];
                lightForFace[1] = light.position[1];
                lightForFace[2] = light.position[2];
            }
            const float lightAndIgnore[4] = { light.position[0], light.position[1],
                light.position[2], light.ignoreRadius };

            for ( std::uint32_t faceIndex = 0; faceIndex < kPointShadowFaces; ++faceIndex )
            {
                Matrix4 faceClip{};
                if ( !pointFaceViewProj(static_cast<PointFace>(faceIndex), lightForFace,
                        impl.desc.nearPlane, light.farRadius, &faceClip) )
                {
                    return pointdetail::failRecord(impl.failureWarned, impl.valid,
                        "a light face could not be projected");
                }
                if ( impl.worldAnchored )
                {
                    faceClip = multiply(faceClip, impl.viewToWorld);
                }
                next.viewToFaceTexture[slot * kPointShadowFaces + faceIndex]
                    = multiply(shadowClipToTexture(), faceClip);

                render::PassDesc pass;
                render::DepthAttachment depth;
                depth.target = impl.texture;
                depth.layer = static_cast<std::uint32_t>(slot * kPointShadowFaces + faceIndex);
                depth.load = render::LoadOp::Clear;
                depth.store = render::StoreOp::Store;
                depth.clearDepth = 1.0f;
                depth.clearStencil = 0;
                pass.depthTarget = depth;
                if ( !list.beginPass(pass) )
                {
                    return pointdetail::failRecord(impl.failureWarned, impl.valid,
                        "a point shadow pass could not begin");
                }

                const float faceSize = static_cast<float>(impl.desc.faceSize);
                list.setViewport(render::Viewport{ 0.0f, 0.0f, faceSize, faceSize, 0.0f, 1.0f });
                list.setPipeline(impl.pipeline);

                const auto drawBatch = [&](const CasterBatch& batch, std::size_t firstVertex) {
                    if ( batch.pStatic != nullptr )
                    {
                        const std::size_t count = batch.pStatic->numVertices();
                        if ( count == 0 )
                        {
                            return;
                        }
                        list.bindVertexBuffer(0, batch.pStatic->buffer());
                        const Matrix4 toFaceClip = pointdetail::isIdentity(batch.toView)
                            ? faceClip : multiply(faceClip, batch.toView);
                        const pointdetail::CasterUniforms uniforms{ toFaceClip, batch.toView,
                            { lightAndIgnore[0], lightAndIgnore[1], lightAndIgnore[2],
                                lightAndIgnore[3] } };
                        list.pushUniforms(render::ShaderStage::Vertex, 0,
                            std::as_bytes(std::span(&uniforms, 1)));
                        list.draw(static_cast<std::uint32_t>(count));
                        return;
                    }
                    if ( batch.numVertices == 0 )
                    {
                        return;
                    }
                    list.bindVertexBuffer(0, impl.vertexBuffer);
                    const Matrix4 toFaceClip = pointdetail::isIdentity(batch.toView)
                        ? faceClip : multiply(faceClip, batch.toView);
                    const pointdetail::CasterUniforms uniforms{ toFaceClip, batch.toView,
                        { lightAndIgnore[0], lightAndIgnore[1], lightAndIgnore[2],
                            lightAndIgnore[3] } };
                    list.pushUniforms(render::ShaderStage::Vertex, 0,
                        std::as_bytes(std::span(&uniforms, 1)));
                    list.draw(static_cast<std::uint32_t>(batch.numVertices),
                        static_cast<std::uint32_t>(firstVertex));
                };

                for ( std::size_t index = 0; index < sharedCasters.size(); ++index )
                {
                    drawBatch(sharedCasters[index], sharedFirst[index]);
                }
                const std::span<const CasterBatch> extras = light.extraCasters;
                for ( std::size_t index = 0; index < extras.size(); ++index )
                {
                    drawBatch(extras[index], extraFirst[slot][index]);
                }

                if ( !list.endPass() )
                {
                    return pointdetail::failRecord(impl.failureWarned, impl.valid,
                        "a point shadow pass could not end");
                }
            }
        }

        next.params[0] = 1.0f / static_cast<float>(impl.desc.faceSize);
        next.params[1] = static_cast<float>(lights.size());
        next.params[2] = 0.0f;
        next.params[3] = 0.0f;

        impl.uniforms = next;
        impl.numSlots = lights.size();
        impl.valid = true;
        impl.failureWarned = false;
        return true;
    }

    bool PointShadowMaps::isValid() const
    {
        return m_impl->valid;
    }

    std::size_t PointShadowMaps::numSlots() const
    {
        return m_impl->valid ? m_impl->numSlots : 0;
    }

    render::TextureHandle PointShadowMaps::texture() const
    {
        return m_impl->texture;
    }

    render::SamplerHandle PointShadowMaps::compareSampler() const
    {
        return m_impl->sampler;
    }

    std::uint32_t PointShadowMaps::faceSize() const
    {
        return m_impl->open ? m_impl->desc.faceSize : 0;
    }

    bool PointShadowMaps::uniforms(PointShadowUniforms* pOut) const
    {
        if ( pOut == nullptr || !m_impl->valid )
        {
            return false;
        }
        *pOut = m_impl->uniforms;
        return true;
    }

}
