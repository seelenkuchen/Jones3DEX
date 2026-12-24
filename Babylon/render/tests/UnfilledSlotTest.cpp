// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Draws whose shader reads a texture, uniform or storage buffer slot that
// the pass didn't fill are dropped on every device.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "../backends/sdl/tests/GpuRequirement.h"
#include "../backends/sdl/tests/KeepGpuDriverLoaded.h"
#include "ShaderDrawHelpers.h"

#include <doctest.h>

#include <cstdint>
#include <memory>
#include <variant>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test::shaderdraw;

    // The textured quad's pipeline drawn with its texture or its tint left
    // out: the draw is dropped with one warning and the target keeps its
    // clear color, on every device.
    void checkUnfilledSlotsDropDraws(Device& device, CaptureSink& sink)
    {
        const TextureHandle target = colorTarget(device);
        const TextureHandle texture = device.createTexture(TextureDesc{ 2, 2, 1,
            TextureFormat::Rgba8, TextureUsage::Sampled });
        const SamplerHandle sampler = device.createSampler(SamplerDesc{});
        const std::vector<TexturedVertex> quad = {
            { -1.0f, 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f },
            { -1.0f, -1.0f, 0.0f, 1.0f }, { 1.0f, -1.0f, 1.0f, 1.0f },
        };
        const BufferHandle vertices = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(quad.size() * sizeof(TexturedVertex)), BufferUsage::Vertex });
        REQUIRE(device.uploadBuffer(vertices, 0, bytesOf(quad)));
        PipelineDesc desc = texturedPipeline();
        desc.primitive = PrimitiveType::TriangleStrip;
        const PipelineHandle pipeline = device.createPipeline(desc);
        REQUIRE_FALSE(pipeline.isNull());
        const std::vector<float> tint = { 1.0f, 1.0f, 1.0f, 1.0f };
        sink.clear();

        for ( const bool bindTheTexture : { false, true } )
        {
            INFO("texture bound: " << bindTheTexture);
            CommandList list = device.beginFrame();
            REQUIRE(list.beginPass(clearedPass(target)));
            list.setPipeline(pipeline);
            list.bindVertexBuffer(0, vertices);
            if ( bindTheTexture )
            {
                list.bindTexture(ShaderStage::Fragment, 0, texture, sampler);
            }
            else
            {
                list.pushUniforms(ShaderStage::Fragment, 0, bytesOf(tint));
            }
            list.draw(4);
            REQUIRE(list.endPass());
            REQUIRE(device.submit(list));
            INFO("captured log: " << joined(sink));
            REQUIRE(sink.records().size() == 1);
            CHECK(sink.records()[0].message == (bindTheTexture
                ? "render: submit: dropped draw: the fragment shader reads 1 uniform blocks, "
                    "slot 0 was not pushed"
                : "render: submit: dropped draw: the fragment shader reads 1 textures, "
                    "slot 0 is not bound"));
            sink.clear();
            const Image image{ device.readTexture(target, 0) };
            checkImage(image, [](std::uint32_t, std::uint32_t) { return kBlack; }, 0);
        }
    }
}

TEST_CASE("A draw whose shader slots weren't filled is dropped on every device")
{
    SUBCASE("null")
    {
        CaptureSink sink;
        const std::unique_ptr<NullDevice> device = createNullDevice();
        checkUnfilledSlotsDropDraws(*device, sink);
        // Nothing of the pass's draws was executed.
        for ( const RecordedCommand& command : device->recorded() )
        {
            CHECK_FALSE(std::holds_alternative<Draw>(command));
        }
    }
    SUBCASE("sdl-gpu headless")
    {
        test::keepGpuDriverLoaded();
        CaptureSink sink;
        const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
        if ( device == nullptr )
        {
            test::noGpuDevice("no GPU device: " + joined(sink));
            return;
        }
        checkUnfilledSlotsDropDraws(*device, sink);
        CHECK(sink.records().empty());
    }
}

namespace
{
    // The storage quad's pipeline drawn without its storage buffer, and with
    // a buffer that lacks Storage usage in its slot: either way the draw is
    // dropped after one warning and the target keeps its clear color.
    void checkUnboundStorageDropsDraws(Device& device, CaptureSink& sink)
    {
        const TextureHandle target = colorTarget(device);
        const TextureHandle texture = device.createTexture(TextureDesc{ 2, 2, 1,
            TextureFormat::Rgba8, TextureUsage::Sampled });
        const SamplerHandle sampler = device.createSampler(SamplerDesc{});
        const std::vector<TexturedVertex> quad = {
            { -1.0f, 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f },
            { -1.0f, -1.0f, 0.0f, 1.0f }, { 1.0f, -1.0f, 1.0f, 1.0f },
        };
        const BufferHandle vertices = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(quad.size() * sizeof(TexturedVertex)), BufferUsage::Vertex });
        REQUIRE(device.uploadBuffer(vertices, 0, bytesOf(quad)));
        const PipelineHandle pipeline = device.createPipeline(storagePipeline());
        REQUIRE_FALSE(pipeline.isNull());
        sink.clear();

        for ( const bool bindVertexBufferAsStorage : { false, true } )
        {
            INFO("a vertex buffer in the storage slot: " << bindVertexBufferAsStorage);
            CommandList list = device.beginFrame();
            REQUIRE(list.beginPass(clearedPass(target)));
            list.setPipeline(pipeline);
            list.bindVertexBuffer(0, vertices);
            list.bindTexture(ShaderStage::Fragment, 0, texture, sampler);
            if ( bindVertexBufferAsStorage )
            {
                list.bindStorageBuffer(ShaderStage::Fragment, 0, vertices);
            }
            list.draw(4);
            REQUIRE(list.endPass());
            REQUIRE(device.submit(list));
            INFO("captured log: " << joined(sink));
            REQUIRE(sink.records().size() == 1);
            CHECK(sink.records()[0].message == (bindVertexBufferAsStorage
                ? "render: submit: dropped bindStorageBuffer: the buffer has no Storage usage"
                : "render: submit: dropped draw: the fragment shader reads 1 storage buffers, "
                    "slot 0 is not bound"));
            sink.clear();
            const Image image{ device.readTexture(target, 0) };
            checkImage(image, [](std::uint32_t, std::uint32_t) { return kBlack; }, 0);
        }
    }
}

TEST_CASE("A draw whose storage buffer slot isn't filled is dropped on every device")
{
    SUBCASE("null")
    {
        CaptureSink sink;
        const std::unique_ptr<NullDevice> device = createNullDevice();
        checkUnboundStorageDropsDraws(*device, sink);
        for ( const RecordedCommand& command : device->recorded() )
        {
            CHECK_FALSE(std::holds_alternative<Draw>(command));
            CHECK_FALSE(std::holds_alternative<BindStorageBuffer>(command));
        }
    }
    SUBCASE("sdl-gpu headless")
    {
        test::keepGpuDriverLoaded();
        CaptureSink sink;
        const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
        if ( device == nullptr )
        {
            test::noGpuDevice("no GPU device: " + joined(sink));
            return;
        }
        checkUnboundStorageDropsDraws(*device, sink);
        CHECK(sink.records().empty());
    }
}
