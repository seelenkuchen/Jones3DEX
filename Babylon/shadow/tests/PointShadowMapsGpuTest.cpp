// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/shadow/PointShadowMaps.h>
#include <babylon/shadow/ShadowMath.h>

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include <babylon/shaders/babylon_shadow_tests.h>

#include "../../render/backends/sdl/tests/GpuRequirement.h"
#include "../../render/backends/sdl/tests/KeepGpuDriverLoaded.h"

#include <doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace
{
    using namespace babylon::render;
    using namespace babylon::shadow;

    constexpr std::uint32_t kFaceSize = 128;
    constexpr float kFarRadius = 10.0f;
    constexpr float kOccluderDistance = 1.0f;
    constexpr float kOccluderHalfSize = 0.2f;
    constexpr float kReceiverDistance = 2.0f;

    struct FaceBasis
    {
        PointFace face;
        float forward[3];
        float right[3];
        float up[3];
    };

    const FaceBasis kFaces[6] = {
        { PointFace::PositiveX, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f },
            { 0.0f, -1.0f, 0.0f } },
        { PointFace::NegativeX, { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f },
            { 0.0f, -1.0f, 0.0f } },
        { PointFace::PositiveY, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f } },
        { PointFace::NegativeY, { 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, -1.0f } },
        { PointFace::PositiveZ, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f },
            { 0.0f, -1.0f, 0.0f } },
        { PointFace::NegativeZ, { 0.0f, 0.0f, -1.0f }, { -1.0f, 0.0f, 0.0f },
            { 0.0f, -1.0f, 0.0f } },
    };

    std::string joined(const babylon::log::CaptureSink& sink)
    {
        std::string text;
        for ( const auto& record : sink.records() )
        {
            text += text.empty() ? "" : "; ";
            text += record.message;
        }
        return text;
    }

    std::uint8_t redAt(const std::vector<std::byte>& pixels, std::uint32_t x, std::uint32_t y)
    {
        const std::size_t index = (static_cast<std::size_t>(y) * kFaceSize + x) * 4u;
        return static_cast<std::uint8_t>(pixels[index]);
    }

    // Adds a square quad perpendicular to forward, centered distance along it,
    // as two triangles.
    void addQuad(std::vector<float>& vertices, const FaceBasis& basis, float distance,
        float halfSize)
    {
        const std::array<std::array<float, 3>, 4> corners = { {
            { -halfSize, -halfSize, 0.0f },
            { halfSize, -halfSize, 0.0f },
            { halfSize, halfSize, 0.0f },
            { -halfSize, halfSize, 0.0f },
        } };
        constexpr std::array<std::array<int, 3>, 2> triangles = { {
            { 0, 1, 2 },
            { 0, 2, 3 },
        } };
        for ( const std::array<int, 3>& triangle : triangles )
        {
            for ( const int corner : triangle )
            {
                const std::array<float, 3>& offset = corners[static_cast<std::size_t>(corner)];
                for ( int axis = 0; axis < 3; ++axis )
                {
                    const float value = basis.forward[axis] * distance
                        + basis.right[axis] * offset[0] + basis.up[axis] * offset[1];
                    vertices.push_back(value);
                }
            }
        }
    }

    // Six receiver quads, one per face, that fill that face's clip square at
    // kReceiverDistance. Face f starts at vertex f * 6.
    std::vector<float> receiverVertices()
    {
        std::vector<float> vertices;
        for ( const FaceBasis& basis : kFaces )
        {
            addQuad(vertices, basis, kReceiverDistance, kReceiverDistance);
        }
        return vertices;
    }

    std::vector<float> occluderVertices(const FaceBasis& basis, float distance)
    {
        std::vector<float> vertices;
        addQuad(vertices, basis, distance, kOccluderHalfSize);
        return vertices;
    }

    std::vector<std::byte> renderPointFrame(Device& device, PointShadowMaps& maps,
        TextureHandle receive, PipelineHandle receivePipeline, BufferHandle receiverBuffer,
        const FaceBasis& basis, const std::vector<float>& occluder, float nearPlane,
        float ignoreRadius)
    {
        const CasterBatch batch{ occluder.data(), occluder.size() / 3 };
        const std::array<CasterBatch, 1> batches{ batch };

        PointLightShadowDesc light;
        light.farRadius = kFarRadius;
        light.ignoreRadius = ignoreRadius;
        const std::array<PointLightShadowDesc, 1> lights{ light };

        CommandList list = device.beginFrame();
        if ( !maps.record(list, std::span<const PointLightShadowDesc>(lights),
                std::span<const CasterBatch>(batches)) )
        {
            return {};
        }

        PassDesc pass;
        pass.colorTargets = { ColorAttachment{ receive, 0, LoadOp::Clear, StoreOp::Store,
            ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f } } };
        if ( !list.beginPass(pass) )
        {
            return {};
        }
        list.setPipeline(receivePipeline);
        list.bindTexture(ShaderStage::Fragment, 0, maps.texture(), maps.compareSampler());

        PointShadowUniforms uniforms{};
        if ( !maps.uniforms(&uniforms) )
        {
            return {};
        }
        list.pushUniforms(ShaderStage::Fragment, 0, std::as_bytes(std::span(&uniforms, 1)));

        Matrix4 faceClip{};
        if ( !pointFaceViewProj(basis.face, light.position, nearPlane, kFarRadius, &faceClip) )
        {
            return {};
        }
        list.pushUniforms(ShaderStage::Vertex, 0, std::as_bytes(std::span(&faceClip, 1)));
        list.bindVertexBuffer(0, receiverBuffer);
        list.draw(6, static_cast<std::uint32_t>(static_cast<int>(basis.face)) * 6);
        if ( !list.endPass() )
        {
            return {};
        }
        if ( !device.submit(list) )
        {
            return {};
        }
        return device.readTexture(receive, 0);
    }
}

TEST_CASE("Point shadow maps block a receiver behind an occluder on every face (GPU)")
{
    babylon::render::test::keepGpuDriverLoaded();
    babylon::log::CaptureSink sink;
    const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
    if ( device == nullptr )
    {
        babylon::render::test::noGpuDevice("no GPU device: " + joined(sink));
        return;
    }

    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    if ( !maps.open(desc) )
    {
        babylon::render::test::noGpuDevice("no sampled depth format: " + joined(sink));
        return;
    }
    REQUIRE(maps.isOpen());

    const std::vector<float> receivers = receiverVertices();
    const BufferHandle receiverBuffer = device->createBuffer(BufferDesc{
        static_cast<std::uint32_t>(receivers.size() * sizeof(float)),
        BufferUsage::Vertex });
    REQUIRE_FALSE(receiverBuffer.isNull());
    REQUIRE(device->uploadBuffer(receiverBuffer, 0, std::as_bytes(std::span(receivers))));

    const TextureHandle receive = device->createTexture(TextureDesc{ kFaceSize, kFaceSize, 1,
        TextureFormat::Rgba8, TextureUsage::ColorTarget });
    REQUIRE_FALSE(receive.isNull());

    PipelineDesc receiveDesc;
    receiveDesc.vertexShader   = babylon::shadow::test::shaders::pointReceiveVert();
    receiveDesc.fragmentShader = babylon::shadow::test::shaders::pointReceiveFrag();
    receiveDesc.vertexLayout.bufferStrides = { 3 * sizeof(float) };
    receiveDesc.vertexLayout.attributes = {
        VertexAttribute{ 0, 0, VertexFormat::Float3, 0 },
    };
    receiveDesc.colorTargets = { ColorTargetDesc{ TextureFormat::Rgba8, {} } };
    const PipelineHandle receivePipeline = device->createPipeline(receiveDesc);
    REQUIRE_FALSE(receivePipeline.isNull());

    for ( const FaceBasis& basis : kFaces )
    {
        const std::vector<float> occluder = occluderVertices(basis, kOccluderDistance);
        const std::vector<std::byte> pixels = renderPointFrame(*device, maps, receive,
            receivePipeline, receiverBuffer, basis, occluder, desc.nearPlane, 0.0f);
        REQUIRE(pixels.size() == static_cast<std::size_t>(kFaceSize) * kFaceSize * 4u);
        CHECK(maps.isValid());

        const std::uint32_t center = kFaceSize / 2;
        CHECK(redAt(pixels, center, center) < 64);
        CHECK(redAt(pixels, kFaceSize * 3 / 4, center) > 191);
        CHECK(redAt(pixels, kFaceSize / 4, center) > 191);
    }

    device->destroyPipeline(receivePipeline);
    device->destroyTexture(receive);
    device->destroyBuffer(receiverBuffer);

    INFO("captured log: " << joined(sink));
    CHECK(sink.records().empty());
}

TEST_CASE("An occluder within a point light's ignoreRadius casts nothing (GPU)")
{
    babylon::render::test::keepGpuDriverLoaded();
    babylon::log::CaptureSink sink;
    const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
    if ( device == nullptr )
    {
        babylon::render::test::noGpuDevice("no GPU device: " + joined(sink));
        return;
    }

    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    if ( !maps.open(desc) )
    {
        babylon::render::test::noGpuDevice("no sampled depth format: " + joined(sink));
        return;
    }
    REQUIRE(maps.isOpen());

    const std::vector<float> receivers = receiverVertices();
    const BufferHandle receiverBuffer = device->createBuffer(BufferDesc{
        static_cast<std::uint32_t>(receivers.size() * sizeof(float)),
        BufferUsage::Vertex });
    REQUIRE_FALSE(receiverBuffer.isNull());
    REQUIRE(device->uploadBuffer(receiverBuffer, 0, std::as_bytes(std::span(receivers))));

    const TextureHandle receive = device->createTexture(TextureDesc{ kFaceSize, kFaceSize, 1,
        TextureFormat::Rgba8, TextureUsage::ColorTarget });
    REQUIRE_FALSE(receive.isNull());

    PipelineDesc receiveDesc;
    receiveDesc.vertexShader   = babylon::shadow::test::shaders::pointReceiveVert();
    receiveDesc.fragmentShader = babylon::shadow::test::shaders::pointReceiveFrag();
    receiveDesc.vertexLayout.bufferStrides = { 3 * sizeof(float) };
    receiveDesc.vertexLayout.attributes = {
        VertexAttribute{ 0, 0, VertexFormat::Float3, 0 },
    };
    receiveDesc.colorTargets = { ColorTargetDesc{ TextureFormat::Rgba8, {} } };
    const PipelineHandle receivePipeline = device->createPipeline(receiveDesc);
    REQUIRE_FALSE(receivePipeline.isNull());

    const FaceBasis& basis = kFaces[static_cast<std::size_t>(PointFace::PositiveZ)];
    const std::vector<float> occluder = occluderVertices(basis, 0.5f);
    const std::uint32_t center = kFaceSize / 2;

    // With no ignore radius the close occluder blocks the center.
    const std::vector<std::byte> drawn = renderPointFrame(*device, maps, receive,
        receivePipeline, receiverBuffer, basis, occluder, desc.nearPlane, 0.0f);
    REQUIRE(drawn.size() == static_cast<std::size_t>(kFaceSize) * kFaceSize * 4u);
    CHECK(redAt(drawn, center, center) < 64);

    // An ignore radius past the occluder discards every fragment it would
    // write, so the same receiver stays lit.
    const std::vector<std::byte> ignored = renderPointFrame(*device, maps, receive,
        receivePipeline, receiverBuffer, basis, occluder, desc.nearPlane, 1.0f);
    REQUIRE(ignored.size() == static_cast<std::size_t>(kFaceSize) * kFaceSize * 4u);
    CHECK(redAt(ignored, center, center) > 191);

    device->destroyPipeline(receivePipeline);
    device->destroyTexture(receive);
    device->destroyBuffer(receiverBuffer);

    INFO("captured log: " << joined(sink));
    CHECK(sink.records().empty());
}
