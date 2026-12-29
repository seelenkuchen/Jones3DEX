// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The driver can't make a Vulkan buffer for uniform data: SDL has to skip the
// draws that need it and go on (the fourth patch in cmake/sdl-patches).

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "../../../tests/ShaderDrawHelpers.h"
#include "FaultyVulkanDriver.h"

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test;
    using namespace babylon::render::test::shaderdraw;

    constexpr int kColumns = 16;

    // SDL's uniform buffers have 32 KB, and it takes the next one while there
    // are still 4 KB left: that many pushes of kMaxUniformBytes fit.
    constexpr int kPushesPerBuffer = 6;

    // A different one for each column, so that a draw with the data of
    // another one shows.
    Rgba columnColor(int column)
    {
        return Rgba{ 255 - 16 * column, 15 + 16 * column, column % 2 * 255, 255 };
    }

    // Draws columns side by side in one pass, each after pushing its color.
    class Columns
    {
    public:
        explicit Columns(Device& device) : m_device(device), m_target(colorTarget(device))
        {
            m_texture = device.createTexture(TextureDesc{ 1, 1, 1, TextureFormat::Rgba8,
                TextureUsage::Sampled });
            REQUIRE(device.uploadTexture(m_texture, 0,
                bytesOf(std::vector<std::uint8_t>{ 255, 255, 255, 255 })));
            m_sampler = device.createSampler(SamplerDesc{});
            std::vector<TexturedVertex> vertices;
            for ( int column = 0; column < kColumns; ++column )
            {
                const float left = -1.0f + 2.0f * static_cast<float>(column) / kColumns;
                const float right = left + 2.0f / kColumns;
                vertices.push_back({ left, 1.0f, 0.0f, 0.0f });
                vertices.push_back({ right, 1.0f, 1.0f, 0.0f });
                vertices.push_back({ left, -1.0f, 0.0f, 1.0f });
                vertices.push_back({ right, -1.0f, 1.0f, 1.0f });
            }
            m_vertices = device.createBuffer(BufferDesc{
                static_cast<std::uint32_t>(vertices.size() * sizeof(TexturedVertex)),
                BufferUsage::Vertex });
            REQUIRE(device.uploadBuffer(m_vertices, 0, bytesOf(vertices)));
            PipelineDesc desc = texturedPipeline();
            desc.primitive = PrimitiveType::TriangleStrip;
            m_pipeline = device.createPipeline(desc);
            REQUIRE_FALSE(m_pipeline.isNull());
        }

        // Fills usedUp uniform buffers of a shader stage that reads none
        // first. The first color is pushed before or after the pipeline.
        void draw(int usedUp = 0, bool pushBeforePipeline = false, int repeat = 1)
        {
            CommandList list = m_device.beginFrame();
            REQUIRE(list.beginPass(clearedPass(m_target)));
            const std::vector<std::byte> filler(kMaxUniformBytes);
            for ( int i = 0; i < usedUp * kPushesPerBuffer; ++i )
            {
                list.pushUniforms(ShaderStage::Vertex, 0, filler);
            }
            if ( pushBeforePipeline )
            {
                push(list, 0);
            }
            list.setPipeline(m_pipeline);
            list.bindVertexBuffer(0, m_vertices);
            list.bindTexture(ShaderStage::Fragment, 0, m_texture, m_sampler);
            for ( int i = 0; i < repeat * kColumns; ++i )
            {
                if ( i > 0 || !pushBeforePipeline )
                {
                    push(list, i % kColumns);
                }
                list.draw(4, static_cast<std::uint32_t>(i % kColumns * 4));
            }
            REQUIRE(list.endPass());
            REQUIRE(m_device.submit(list));
        }

        // Every column has its color but numSkipped of them from firstSkipped
        // on, which are as the pass cleared them.
        void check(int firstSkipped = 0, int numSkipped = 0)
        {
            checkImage(Image{ m_device.readTexture(m_target, 0) },
                [&](std::uint32_t x, std::uint32_t)
                {
                    const int column = static_cast<int>(x * kColumns / kSize);
                    const bool skipped = column >= firstSkipped && column < firstSkipped + numSkipped;
                    return skipped ? kBlack : columnColor(column);
                }, 1);
        }

    private:
        static void push(CommandList& list, int column)
        {
            const Rgba color = columnColor(column);
            float tint[4];
            for ( std::size_t i = 0; i < color.size(); ++i )
            {
                tint[i] = static_cast<float>(color[i]) / 255.0f;
            }
            std::vector<std::byte> data(kMaxUniformBytes);
            std::memcpy(data.data(), tint, sizeof(tint));
            list.pushUniforms(ShaderStage::Fragment, 0, data);
        }

        Device& m_device;
        TextureHandle m_target;
        TextureHandle m_texture;
        SamplerHandle m_sampler;
        BufferHandle m_vertices;
        PipelineHandle m_pipeline;
    };

    struct Case
    {
        const char* name;
        bool pushBeforePipeline;
        int after;              // uniform buffers made before the failures
        int failures;
        int firstSkipped;
        int numSkipped;
        std::size_t logLines;   // for the 1st, 2nd, 4th ... skipped draw
    };

    void checkCase(const Case& test, bool failBinding)
    {
        INFO("the memory fails, not the buffer: " << failBinding);
        CaptureSink sink;
        std::unique_ptr<Device> device = createFaultyDevice(sink);
        if ( device == nullptr )
        {
            return;
        }
        Columns scene(*device);
        // SDL makes some buffers with the device. The frame uses them up
        // first, so that it needs new ones.
        const int numPooled = gDriver.liveUniformBuffers;
        REQUIRE(numPooled > 0);

        const SdlLog log;
        gDriver.uniformBufferFault = Fault{ test.after, test.failures, 0 };
        gDriver.failBinding = failBinding;
        scene.draw(numPooled, test.pushBeforePipeline);
        scene.check(test.firstSkipped, test.numSkipped);
        REQUIRE(log.lines.size() == test.logLines);
        for ( const std::string& line : log.lines )
        {
            const char* const error = failBinding ? "Failed to bind memory" : "VK_ERROR_OUT_OF_DEVICE_MEMORY";
            CHECK(line.find(error) != std::string::npos);
        }

        // The failures were all used, and what failed is gone.
        const int numCreated = gDriver.uniformBufferFault.calls - test.failures;
        CHECK(numCreated > 0);
        CHECK(gDriver.liveUniformBuffers == numPooled + numCreated);

        // Every buffer is used again, so an empty one among them would show.
        scene.draw(numPooled);
        scene.check();
        CHECK(log.lines.size() == test.logLines);
        device.reset();
        CHECK(gDriver.liveUniformBuffers == 0);
        INFO("captured log: " << joined(sink));
        CHECK(sink.records().empty());
    }

    void checkCase(const Case& test)
    {
        INFO(test.name);
        checkCase(test, false);
        checkCase(test, true);
    }
}

// The pipeline takes a buffer for every uniform block it reads that has none.
TEST_CASE("Vulkan: a pipeline that gets no uniform buffer")
{
    checkCase({ "and the push after it does", false, 0, 1, 0, 0, 0 });
}

TEST_CASE("Vulkan: a first push that gets no uniform buffer")
{
    checkCase({ "nor the pipeline before it", false, 0, 2, 0, 1, 1 });
    checkCase({ "nor the pipeline before it and two more pushes", false, 0, 4, 0, 3, 2 });
    checkCase({ "nor the pipeline after it", true, 0, 2, 0, 1, 1 });
}

// The draws after it need their descriptor set written for the new buffer:
// with the old one they would show an earlier column's color.
TEST_CASE("Vulkan: a push that gets no uniform buffer when its own is full")
{
    checkCase({ "once", false, 1, 1, kPushesPerBuffer, 1, 1 });
    checkCase({ "three times", false, 1, 3, kPushesPerBuffer, 3, 2 });
}

TEST_CASE("Vulkan: a device made while uniform buffers fail makes them later")
{
    // Without any memory, and with some of the buffers but not all.
    DriverState noMemory;
    noMemory.memoryFault.failures = kForever;
    DriverState someBuffers;
    someBuffers.uniformBufferFault = Fault{ 3, kForever, 0 };
    for ( const DriverState& state : { noMemory, someBuffers } )
    {
        INFO("uniform buffers before the failure: " << state.uniformBufferFault.after);
        CaptureSink sink;
        std::unique_ptr<Device> device = createFaultyDevice(sink, state);
        if ( device == nullptr )
        {
            return;
        }
        CHECK(gDriver.liveUniformBuffers == state.uniformBufferFault.after);
        gDriver.memoryFault = Fault{};
        gDriver.uniformBufferFault = Fault{};
        Columns scene(*device);
        for ( int frame = 0; frame < 2; ++frame )
        {
            scene.draw();
            scene.check();
        }
        device.reset();
        CHECK(gDriver.liveUniformBuffers == 0);
        INFO("captured log: " << joined(sink));
        CHECK(sink.records().empty());
    }
}

TEST_CASE("Vulkan: a lasting lack of uniform buffers neither leaks nor floods the log")
{
    for ( const bool failBinding : { false, true } )
    {
        INFO("the memory fails, not the buffer: " << failBinding);
        CaptureSink sink;
        DriverState state;
        state.uniformBufferFault.failures = kForever;
        state.failBinding = failBinding;
        std::unique_ptr<Device> device = createFaultyDevice(sink, state);
        if ( device == nullptr )
        {
            return;
        }
        Columns scene(*device);
        const SdlLog log;
        gDriver.uniformBufferFault.calls = 0;
        constexpr int kFrames = 4;
        constexpr int kRepeat = 32;     // 2048 draws in all
        for ( int frame = 0; frame < kFrames; ++frame )
        {
            scene.draw(0, false, kRepeat);
            scene.check(0, kColumns);
        }
        // One try for each push and each pipeline.
        CHECK(gDriver.uniformBufferFault.calls == kFrames * (kRepeat * kColumns + 1));
        CHECK(gDriver.liveUniformBuffers == 0);
        // Skipped draws 1, 2, 4, 8 ... 2048.
        CHECK(log.lines.size() == 12);

        gDriver.uniformBufferFault = Fault{};
        scene.draw();
        scene.check();
        CHECK(log.lines.size() == 12);
        INFO("captured log: " << joined(sink));
        CHECK(sink.records().empty());
    }
}
