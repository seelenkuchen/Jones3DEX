// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// What the tests of a lost device share across backends: resources made
// before the loss, one call of everything that needs the driver, and the
// contract of a lost device.

#pragma once

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <doctest.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace babylon::render::test
{

    // Resources of a device that still works, and the calls to try on it.
    class LossScene
    {
    public:
        // How many calls useEverything() makes.
        static constexpr int kCalls = 9;

        // pipeline has one RGBA8 color target. The default is made from bytes
        // that are no shader, which only the Null device takes.
        explicit LossScene(Device& device, PipelineDesc pipeline = nullPipeline())
            : m_device(device), m_pipelineDesc(std::move(pipeline)),
              m_texture(device.createTexture(kTexture)), m_buffer(device.createBuffer(kBuffer)),
              m_sampler(device.createSampler(SamplerDesc{})),
              m_pipeline(device.createPipeline(m_pipelineDesc))
        {
            REQUIRE_FALSE(m_texture.isNull());
            REQUIRE_FALSE(m_buffer.isNull());
            REQUIRE_FALSE(m_sampler.isNull());
            REQUIRE_FALSE(m_pipeline.isNull());
        }

        // Makes one call of each kind that needs the driver, in the order of
        // DriverCall, and returns how many failed.
        int useEverything() const
        {
            const std::vector<std::byte> bytes(kBuffer.size);
            int failed = 0;
            failed += m_device.createTexture(kTexture).isNull();
            failed += !m_device.uploadTexture(m_texture, 0, bytes);
            failed += m_device.readTexture(m_texture, 0).empty();
            failed += m_device.createBuffer(kBuffer).isNull();
            failed += !m_device.uploadBuffer(m_buffer, 0, bytes);
            failed += m_device.readBuffer(m_buffer, 0, kBuffer.size).empty();
            failed += m_device.createSampler(SamplerDesc{}).isNull();
            failed += m_device.createPipeline(m_pipelineDesc).isNull();
            failed += !clear();
            return failed;
        }

        // Submits a frame that clears the texture; false when it is refused.
        bool clear() const
        {
            CommandList list = m_device.beginFrame();
            PassDesc pass;
            pass.colorTargets.push_back(ColorAttachment{ m_texture, 0, LoadOp::Clear, StoreOp::Store,
                ClearColor{ 1.0f, 0.0f, 0.0f, 1.0f } });
            static_cast<void>(list.beginPass(pass));
            static_cast<void>(list.endPass());
            return m_device.submit(list);
        }

        void destroyEverything() const
        {
            m_device.destroyTexture(m_texture);
            m_device.destroyBuffer(m_buffer);
            m_device.destroySampler(m_sampler);
            m_device.destroyPipeline(m_pipeline);
        }

        TextureHandle texture() const
        {
            return m_texture;
        }

    private:
        static constexpr TextureDesc kTexture{ 4, 4, 1, TextureFormat::Rgba8,
            TextureUsage::ColorTarget };
        static constexpr BufferDesc kBuffer{ 64, BufferUsage::Vertex };

        static PipelineDesc nullPipeline()
        {
            ShaderDesc shader;
            shader.blobs.push_back(ShaderBlob{ ShaderFormat::SpirV, { std::byte{ 0x03 } }, "main" });
            PipelineDesc desc;
            desc.vertexShader = shader;
            desc.fragmentShader = shader;
            desc.colorTargets = { ColorTargetDesc{ TextureFormat::Rgba8, {} } };
            return desc;
        }

        Device& m_device;
        PipelineDesc m_pipelineDesc;
        TextureHandle m_texture;
        BufferHandle m_buffer;
        SamplerHandle m_sampler;
        PipelineHandle m_pipeline;
    };

    // Every call on a lost device fails, as Device.h promises, and leaves it
    // as it is. The caller checks that nothing was logged and that the driver
    // was left alone.
    inline void checkLostDevice(Device& device, const LossScene& scene)
    {
        REQUIRE(device.isLost());
        const std::string reason = device.lossReason();
        const PresentMode mode = device.presentMode();
        for ( int i = 0; i < 3; ++i )
        {
            CHECK(scene.useEverything() == LossScene::kCalls);
        }
        CHECK_FALSE(device.supportsFormat(TextureFormat::Rgba8, TextureUsage::Sampled));
        CHECK_FALSE(device.setPresentMode(PresentMode::Vsync));
        CHECK(device.presentMode() == mode);
        // Not even a call that is wrong in itself is worth a warning now.
        CHECK(device.createTexture(TextureDesc{}).isNull());
        CHECK_FALSE(device.uploadTexture(TextureHandle{}, 0, {}));
        scene.destroyEverything();
        CHECK(device.isLost());
        CHECK(device.lossReason() == reason);
    }

}
