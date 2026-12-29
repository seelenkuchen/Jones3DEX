// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The driver runs out of Vulkan descriptor sets: SDL has to skip the draw
// and go on (the first patch in cmake/sdl-patches).

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "../../../tests/ShaderDrawHelpers.h"
#include "FaultyVulkanDriver.h"

#include <doctest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test;
    using namespace babylon::render::test::shaderdraw;

    // Draws the target's left half and then its right half in one pass, with
    // everything bound once before the first draw.
    class TwoHalves
    {
    public:
        explicit TwoHalves(Device& device) : m_device(device), m_target(colorTarget(device))
        {
            m_texture = device.createTexture(TextureDesc{ 1, 1, 1, TextureFormat::Rgba8,
                TextureUsage::Sampled });
            REQUIRE(device.uploadTexture(m_texture, 0,
                bytesOf(std::vector<std::uint8_t>{ 255, 255, 255, 255 })));
            m_sampler = device.createSampler(SamplerDesc{});
            const std::vector<TexturedVertex> halves = {
                { -1.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 1.0f, 0.0f },
                { -1.0f, -1.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 1.0f, 1.0f },
                { 0.0f, 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f },
                { 0.0f, -1.0f, 0.0f, 1.0f }, { 1.0f, -1.0f, 1.0f, 1.0f },
            };
            m_vertices = device.createBuffer(BufferDesc{
                static_cast<std::uint32_t>(halves.size() * sizeof(TexturedVertex)), BufferUsage::Vertex });
            REQUIRE(device.uploadBuffer(m_vertices, 0, bytesOf(halves)));
            const std::vector<float> data = { 0.0f, 0.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f, 1.0f };
            m_storage = device.createBuffer(BufferDesc{
                static_cast<std::uint32_t>(data.size() * sizeof(float)), BufferUsage::Storage });
            REQUIRE(device.uploadBuffer(m_storage, 0, bytesOf(data)));
            m_pipeline = device.createPipeline(storagePipeline());
            REQUIRE_FALSE(m_pipeline.isNull());
        }

        void draw(int repeat = 1)
        {
            CommandList list = m_device.beginFrame();
            REQUIRE(list.beginPass(clearedPass(m_target)));
            list.setPipeline(m_pipeline);
            list.bindVertexBuffer(0, m_vertices);
            list.bindTexture(ShaderStage::Fragment, 0, m_texture, m_sampler);
            list.bindStorageBuffer(ShaderStage::Fragment, 0, m_storage);
            for ( int i = 0; i < repeat; ++i )
            {
                list.draw(4, 0);
                list.draw(4, 4);
            }
            REQUIRE(list.endPass());
            REQUIRE(m_device.submit(list));
        }

        void check(const Rgba& left, const Rgba& right)
        {
            checkImage(Image{ m_device.readTexture(m_target, 0) },
                [&](std::uint32_t x, std::uint32_t) { return x < kSize / 2 ? left : right; }, 0);
        }

    private:
        Device& m_device;
        TextureHandle m_target;
        TextureHandle m_texture;
        SamplerHandle m_sampler;
        BufferHandle m_vertices;
        BufferHandle m_storage;
        PipelineHandle m_pipeline;
    };
}

TEST_CASE("Vulkan: a draw without a descriptor set is skipped and the next one is drawn")
{
    // The first draw needs several sets, from a pool each. Every one of them
    // fails once, on a new device, first its pool and then its allocation.
    int steps = 1;
    for ( const bool failPool : { true, false } )
    {
        for ( int step = 0; step < steps; ++step )
        {
            INFO("pools fail: " << failPool << ", failing call: " << step);
            CaptureSink sink;
            const std::unique_ptr<Device> device = createFaultyDevice(sink);
            if ( device == nullptr )
            {
                return;
            }
            TwoHalves scene(*device);
            const SdlLog log;
            Fault& fault = failPool ? gDriver.poolFault : gDriver.setFault;
            fault = Fault{ step, 1, 0 };
            scene.draw();
            scene.check(kBlack, kRed);
            REQUIRE(log.lines.size() == 1);
            CHECK(log.lines[0].find("VK_ERROR_OUT_OF_DEVICE_MEMORY") != std::string::npos);

            // The failed call was repeated once.
            steps = fault.calls - 1;
            CHECK(steps > 1);
            CHECK(gDriver.livePools == steps);

            scene.draw();
            scene.check(kRed, kRed);
            CHECK(log.lines.size() == 1);
            INFO("captured log: " << joined(sink));
            CHECK(sink.records().empty());
        }
    }
}

TEST_CASE("Vulkan: a lasting lack of descriptor sets neither leaks pools nor floods the log")
{
    CaptureSink sink;
    const std::unique_ptr<Device> device = createFaultyDevice(sink);
    if ( device == nullptr )
    {
        return;
    }
    TwoHalves scene(*device);
    const SdlLog log;
    gDriver.setFault.failures = kForever;
    constexpr int kFrames = 4;
    constexpr int kRepeat = 256;    // two draws each, 2048 in all
    for ( int frame = 0; frame < kFrames; ++frame )
    {
        scene.draw(kRepeat);
        scene.check(kBlack, kBlack);
    }
    CHECK(gDriver.setFault.calls == kFrames * kRepeat * 2);
    CHECK(gDriver.livePools == 0);
    // Skipped draws 1, 2, 4, 8 ... 2048.
    CHECK(log.lines.size() == 12);

    gDriver.setFault = Fault{};
    scene.draw();
    scene.check(kRed, kRed);
    CHECK(log.lines.size() == 12);
    INFO("captured log: " << joined(sink));
    CHECK(sink.records().empty());
}
