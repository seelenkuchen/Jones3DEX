// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Draws of depth-only shadow casters: the comparison sampler on a layered
// depth texture, depth bias and depth clip.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>
#include <babylon/shaders/babylon_render_tests.h>

#include <babylon/log/CaptureSink.h>

#include "../backends/sdl/tests/GpuRequirement.h"
#include "../backends/sdl/tests/KeepGpuDriverLoaded.h"
#include "ShaderDrawHelpers.h"

#include <doctest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test::shaderdraw;
    namespace shaders = babylon::render::test::shaders;

    // The vertex of shadowcast.vert.hlsl: a clip-space position whose z is
    // the depth the caster writes.
    struct ShadowCasterVertex
    {
        float x;
        float y;
        float z;
    };
    static_assert(sizeof(ShadowCasterVertex) == 12);

    // Renders one comparison-sampler shadow scene: a 64x64 D32F array of two
    // layers. Layer 0 is cleared to 1.0, layer 1 is cleared to 1.0 and gets a
    // caster quad at depth 0.25 over its left half. Two receiver passes then
    // sample layer 1 into target and layer 0 into second with reference 0.5
    // and LessOrEqual, white where lit and black where shadowed. With bias
    // the caster pipeline carries a large positive depth bias, so the stored
    // depth is behind the reference everywhere and nothing is shadowed.
    Drawn drawShadowComparison(Device& device, bool bias)
    {
        Drawn drawn;
        drawn.target = colorTarget(device);
        drawn.second = colorTarget(device);

        TextureDesc arrayDesc{ kSize, kSize, 1, TextureFormat::D32F,
            TextureUsage::DepthTarget | TextureUsage::Sampled };
        arrayDesc.layers = 2;
        const TextureHandle array = device.createTexture(arrayDesc);
        REQUIRE_FALSE(array.isNull());

        const std::vector<ShadowCasterVertex> caster = {
            { -1.0f, -1.0f, 0.25f }, { 0.0f, -1.0f, 0.25f }, { -1.0f, 1.0f, 0.25f },
            { -1.0f, 1.0f, 0.25f }, { 0.0f, -1.0f, 0.25f }, { 0.0f, 1.0f, 0.25f },
        };
        const BufferHandle casterBuffer = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(caster.size() * sizeof(ShadowCasterVertex)),
            BufferUsage::Vertex });
        REQUIRE_FALSE(casterBuffer.isNull());
        REQUIRE(device.uploadBuffer(casterBuffer, 0, bytesOf(caster)));

        PipelineDesc casterDesc;
        casterDesc.vertexShader = shaders::shadowcastVert();
        casterDesc.fragmentShader = shaders::shadowcastFrag();
        casterDesc.vertexLayout.bufferStrides = { sizeof(ShadowCasterVertex) };
        casterDesc.vertexLayout.attributes = {
            VertexAttribute{ 0, 0, VertexFormat::Float3, 0 },
        };
        casterDesc.depthFormat = TextureFormat::D32F;
        casterDesc.depth = DepthState{ true, true, CompareOp::LessOrEqual };
        if ( bias )
        {
            casterDesc.depth.depthBiasConstant = 1.0e8f;
        }
        const PipelineHandle casterPipeline = createPipeline(device, drawn, casterDesc);

        SamplerDesc samplerDesc{ Filter::Nearest, Filter::Nearest, Filter::Nearest,
            AddressMode::ClampToEdge, AddressMode::ClampToEdge };
        samplerDesc.compare = CompareOp::LessOrEqual;
        const SamplerHandle compareSampler = device.createSampler(samplerDesc);
        REQUIRE_FALSE(compareSampler.isNull());

        const std::vector<TexturedVertex> quad = {
            { -1.0f, 1.0f, 0.0f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 0.0f },
            { -1.0f, -1.0f, 0.0f, 1.0f },
            { 1.0f, -1.0f, 1.0f, 1.0f },
        };
        const std::vector<std::uint16_t> indices = { 0, 1, 2, 2, 1, 3 };
        const BufferHandle vertexBuffer = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(quad.size() * sizeof(TexturedVertex)), BufferUsage::Vertex });
        const BufferHandle indexBuffer = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(indices.size() * sizeof(std::uint16_t)), BufferUsage::Index });
        REQUIRE_FALSE(vertexBuffer.isNull());
        REQUIRE_FALSE(indexBuffer.isNull());
        REQUIRE(device.uploadBuffer(vertexBuffer, 0, bytesOf(quad)));
        REQUIRE(device.uploadBuffer(indexBuffer, 0, bytesOf(indices)));

        PipelineDesc receiveDesc;
        receiveDesc.vertexShader = shaders::texturedVert();
        receiveDesc.fragmentShader = shaders::shadowreceiveFrag();
        receiveDesc.vertexLayout.bufferStrides = { sizeof(TexturedVertex) };
        receiveDesc.vertexLayout.attributes = {
            VertexAttribute{ 0, 0, VertexFormat::Float2, 0 },
            VertexAttribute{ 1, 0, VertexFormat::Float2, 8 },
        };
        receiveDesc.colorTargets = { ColorTargetDesc{ TextureFormat::Rgba8, {} } };
        const PipelineHandle receivePipeline = createPipeline(device, drawn, receiveDesc);

        CommandList list = device.beginFrame();
        PassDesc clearLayer0;
        clearLayer0.depthTarget = DepthAttachment{ array, LoadOp::Clear, StoreOp::Store,
            1.0f, 0, 0 };
        REQUIRE(list.beginPass(clearLayer0));
        REQUIRE(list.endPass());

        PassDesc clearLayer1;
        clearLayer1.depthTarget = DepthAttachment{ array, LoadOp::Clear, StoreOp::Store,
            1.0f, 0, 1 };
        REQUIRE(list.beginPass(clearLayer1));
        list.setPipeline(casterPipeline);
        list.bindVertexBuffer(0, casterBuffer);
        list.draw(6);
        REQUIRE(list.endPass());

        const std::vector<float> layerOne = { 1.0f, 0.5f, 0.0f, 1.0f };
        REQUIRE(list.beginPass(clearedPass(drawn.target)));
        list.setPipeline(receivePipeline);
        list.bindVertexBuffer(0, vertexBuffer);
        list.bindIndexBuffer(indexBuffer, IndexType::Uint16);
        list.bindTexture(ShaderStage::Fragment, 0, array, compareSampler);
        list.pushUniforms(ShaderStage::Fragment, 0, bytesOf(layerOne));
        list.drawIndexed(6);
        REQUIRE(list.endPass());

        const std::vector<float> layerZero = { 0.0f, 0.5f, 0.0f, 1.0f };
        REQUIRE(list.beginPass(clearedPass(drawn.second)));
        list.setPipeline(receivePipeline);
        list.bindVertexBuffer(0, vertexBuffer);
        list.bindIndexBuffer(indexBuffer, IndexType::Uint16);
        list.bindTexture(ShaderStage::Fragment, 0, array, compareSampler);
        list.pushUniforms(ShaderStage::Fragment, 0, bytesOf(layerZero));
        list.drawIndexed(6);
        REQUIRE(list.endPass());

        submit(device, list, drawn, 1);
        return drawn;
    }

    // What one depth-clip scene rendered, or whether its caster pipeline was
    // refused.
    struct DepthClipResult
    {
        Image image;
        bool pipelineBuilt = false;
    };

    // Draws a full-screen caster quad with its top edge at z=-0.5 (in front of
    // the near plane) and bottom edge at z=+0.5 into a depth-only target, then
    // a white receiver at z=0.99 with LESS. Where the caster wrote depth below
    // 0.99 the receiver is cut and the target stays black; where the near
    // plane clipped the caster, the cleared depth 1 lets it through.
    DepthClipResult drawDepthClip(Device& device, bool depthClip)
    {
        DepthClipResult result;
        const TextureHandle target = colorTarget(device);
        const TextureHandle depth = device.createTexture(TextureDesc{ kSize, kSize, 1,
            TextureFormat::D32F, TextureUsage::DepthTarget });
        REQUIRE_FALSE(depth.isNull());

        const std::vector<ShadowCasterVertex> caster = {
            { -1.0f, 1.0f, -0.5f }, { 1.0f, 1.0f, -0.5f }, { -1.0f, -1.0f, 0.5f },
            { -1.0f, -1.0f, 0.5f }, { 1.0f, 1.0f, -0.5f }, { 1.0f, -1.0f, 0.5f },
        };
        const BufferHandle casterBuffer = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(caster.size() * sizeof(ShadowCasterVertex)),
            BufferUsage::Vertex });
        REQUIRE_FALSE(casterBuffer.isNull());
        REQUIRE(device.uploadBuffer(casterBuffer, 0, bytesOf(caster)));

        PipelineDesc casterDesc;
        casterDesc.vertexShader = shaders::shadowcastVert();
        casterDesc.fragmentShader = shaders::shadowcastFrag();
        casterDesc.vertexLayout.bufferStrides = { sizeof(ShadowCasterVertex) };
        casterDesc.vertexLayout.attributes = {
            VertexAttribute{ 0, 0, VertexFormat::Float3, 0 },
        };
        casterDesc.depthFormat = TextureFormat::D32F;
        casterDesc.depth = DepthState{ true, true, CompareOp::LessOrEqual };
        casterDesc.depthClip = depthClip;
        const PipelineHandle casterPipeline = device.createPipeline(casterDesc);
        if ( casterPipeline.isNull() )
        {
            device.destroyBuffer(casterBuffer);
            device.destroyTexture(depth);
            device.destroyTexture(target);
            return result;
        }

        std::vector<ColorVertex> receiver;
        appendQuad(receiver, -1.0f, -1.0f, 1.0f, 1.0f, 0.99f, kWhite);
        const BufferHandle receiverBuffer = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(receiver.size() * sizeof(ColorVertex)),
            BufferUsage::Vertex });
        REQUIRE_FALSE(receiverBuffer.isNull());
        REQUIRE(device.uploadBuffer(receiverBuffer, 0, bytesOf(receiver)));
        const PipelineHandle receiverPipeline = device.createPipeline(colorPipeline(true));
        REQUIRE_FALSE(receiverPipeline.isNull());

        CommandList list = device.beginFrame();
        PassDesc depthPass;
        depthPass.depthTarget = DepthAttachment{ depth, LoadOp::Clear, StoreOp::Store, 1.0f, 0 };
        REQUIRE(list.beginPass(depthPass));
        list.setPipeline(casterPipeline);
        list.bindVertexBuffer(0, casterBuffer);
        list.draw(6);
        REQUIRE(list.endPass());

        PassDesc colorPass;
        colorPass.colorTargets = { ColorAttachment{ target, 0, LoadOp::Clear, StoreOp::Store,
            ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f } } };
        colorPass.depthTarget = DepthAttachment{ depth, LoadOp::Load, StoreOp::DontCare };
        REQUIRE(list.beginPass(colorPass));
        list.setPipeline(receiverPipeline);
        list.bindVertexBuffer(0, receiverBuffer);
        list.draw(6);
        REQUIRE(list.endPass());
        REQUIRE(device.submit(list));

        result.image.bytes = device.readTexture(target, 0);
        result.pipelineBuilt = true;

        device.destroyPipeline(receiverPipeline);
        device.destroyPipeline(casterPipeline);
        device.destroyBuffer(receiverBuffer);
        device.destroyBuffer(casterBuffer);
        device.destroyTexture(depth);
        device.destroyTexture(target);
        return result;
    }
}

TEST_CASE("SDL GPU samples a layered shadow map with a comparison sampler")
{
    test::keepGpuDriverLoaded();
    CaptureSink sink;
    const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
    if ( device == nullptr )
    {
        test::noGpuDevice("no GPU device: " + joined(sink));
        return;
    }
    const Drawn drawn = drawShadowComparison(*device, false);
    const Image layerOne{ device->readTexture(drawn.target, 0) };
    const Image layerZero{ device->readTexture(drawn.second, 0) };
    INFO("captured log: " << joined(sink));
    CHECK(sink.records().empty());

    // Layer 1 stores the caster at 0.25 over its left half; with reference
    // 0.5 and LessOrEqual that half fails the comparison and is black, the
    // untouched right half passes and is white.
    checkImage(layerOne, [](std::uint32_t x, std::uint32_t) {
        return x < kSize / 2 ? kBlack : kWhite; }, 0);
    // Layer 0 was cleared to 1.0 everywhere and passes, so it is all white.
    checkImage(layerZero, [](std::uint32_t, std::uint32_t) { return kWhite; }, 0);
}

TEST_CASE("SDL GPU depth bias moves a shadow caster behind the comparison")
{
    test::keepGpuDriverLoaded();
    CaptureSink sink;
    const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
    if ( device == nullptr )
    {
        test::noGpuDevice("no GPU device: " + joined(sink));
        return;
    }
    const Drawn drawn = drawShadowComparison(*device, true);
    const Image layerOne{ device->readTexture(drawn.target, 0) };
    const Image layerZero{ device->readTexture(drawn.second, 0) };
    INFO("captured log: " << joined(sink));
    CHECK(sink.records().empty());
    // The biased caster is stored behind the reference, so both layers pass
    // everywhere.
    checkImage(layerOne, [](std::uint32_t, std::uint32_t) { return kWhite; }, 0);
    checkImage(layerZero, [](std::uint32_t, std::uint32_t) { return kWhite; }, 0);
}

TEST_CASE("SDL GPU clamps depth instead of clipping when depth clip is off")
{
    test::keepGpuDriverLoaded();
    CaptureSink sink;
    const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
    if ( device == nullptr )
    {
        test::noGpuDevice("no GPU device: " + joined(sink));
        return;
    }

    // SDL3 GPU has no capability query for depth clamping, so creating the
    // no-clip pipeline is the check: a driver that can't disable clipping
    // refuses it.
    const DepthClipResult unclipped = drawDepthClip(*device, false);
    if ( !unclipped.pipelineBuilt )
    {
        MESSAGE("skipped, the device can't disable depth clipping: " << joined(sink));
        return;
    }
    const DepthClipResult clipped = drawDepthClip(*device, true);
    REQUIRE(clipped.pipelineBuilt);

    INFO("captured log: " << joined(sink));
    // Clamp: the whole quad rasterizes. Its top half writes the clamped depth
    // 0 and its bottom half at most 0.5, so the receiver at 0.99 is cut
    // everywhere and the target keeps its black clear.
    checkImage(unclipped.image, [](std::uint32_t, std::uint32_t) { return kBlack; }, 0);
    // SDL's D3D12 backend always clamps, even with depth clip enabled
    // (SDL_gpu.h), so there is no cut to observe there.
    if ( device->info().backend.find("d3d12") != std::string::npos )
    {
        MESSAGE("skipped the clip assertion, SDL's D3D12 backend always clamps");
        return;
    }
    // Clip: the top half lies in front of the near plane and is cut, leaving
    // the clear depth 1, so the receiver there draws white; the bottom half is
    // still in front of the receiver and stays black.
    checkImage(clipped.image, [](std::uint32_t, std::uint32_t y) {
        return y < kSize / 2 ? kWhite : kBlack; }, 0);
}
