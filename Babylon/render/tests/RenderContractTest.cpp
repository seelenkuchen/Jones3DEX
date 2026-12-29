// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract: what a device reports, its present modes, and how
// command lists are recorded and submitted. The contracts of textures,
// buffers and passes have their own files.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "../backends/sdl/tests/GpuRequirement.h"
#include "RenderContractHelpers.h"

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test::contract;

    // A minimal device that accepts the shared checks and then refuses to submit, to test the
    // return value of Device::submit when the backend drops the frame.
    class RefusingSubmitDevice final : public Device
    {
    public:
        const DeviceInfo& info() const override
        {
            static const DeviceInfo info{ "refusing", ShaderFormat::None, false,
                TextureFormat::Bgra8, {}, {}, {}, {} };
            return info;
        }

        bool supportsFormat(TextureFormat, TextureUsage) const override
        {
            return false;
        }

        PresentModeSupport presentModeSupport() const override
        {
            return {};
        }

        PresentMode presentMode() const override
        {
            return PresentMode::Vsync;
        }

        bool setPresentMode(PresentMode) override
        {
            return true;
        }

    private:
        const TextureDesc* findTexture(TextureHandle) const override
        {
            return nullptr;
        }

        const BufferDesc* findBuffer(BufferHandle) const override
        {
            return nullptr;
        }

        bool hasSampler(SamplerHandle) const override
        {
            return false;
        }

        const PipelineDesc* findPipeline(PipelineHandle) const override
        {
            return nullptr;
        }

        TextureHandle doCreateTexture(const TextureDesc&) override
        {
            return {};
        }

        void doDestroyTexture(TextureHandle) override
        {
        }

        bool doUploadTexture(TextureHandle, const TextureRegion&, std::span<const std::byte>) override
        {
            return false;
        }

        std::vector<std::byte> doReadTexture(TextureHandle, std::uint32_t) override
        {
            return {};
        }

        BufferHandle doCreateBuffer(const BufferDesc&) override
        {
            return {};
        }

        void doDestroyBuffer(BufferHandle) override
        {
        }

        bool doUploadBuffer(BufferHandle, std::uint32_t, std::span<const std::byte>) override
        {
            return false;
        }

        std::vector<std::byte> doReadBuffer(BufferHandle, std::uint32_t, std::uint32_t) override
        {
            return {};
        }

        SamplerHandle doCreateSampler(const SamplerDesc&) override
        {
            return {};
        }

        void doDestroySampler(SamplerHandle) override
        {
        }

        PipelineHandle doCreatePipeline(const PipelineDesc&) override
        {
            return {};
        }

        void doDestroyPipeline(PipelineHandle) override
        {
        }

        std::uint64_t doBeginFrame() override
        {
            return ++m_frame;
        }

        std::uint64_t currentFrame() const override
        {
            return m_frame;
        }

        bool doSubmit(std::vector<Command>, bool) override
        {
            return false;
        }

        std::uint64_t m_frame = 0;
    };

    bool isColorFormat(TextureFormat format)
    {
        return !isDepthFormat(format);
    }
}

TEST_CASE("A render device reports what it is and what it accepts")
{
    forEachDevice([](Device& device)
    {
        const DeviceInfo& info = device.info();
        CHECK_FALSE(info.backend.empty());
        // Both SDL GPU backends the tests can meet and Null name their device.
        CHECK_FALSE(info.adapterName.empty());
        CHECK(info.shaderFormats != ShaderFormat::None);
        // The floors every backend must reach, so callers can rely on them.
        CHECK(info.limits.maxTextureDimension >= 4096);
        CHECK(info.limits.maxTextureLayers >= 256);
        CHECK(info.limits.maxBufferSize >= 16u * 1024u * 1024u);
        CHECK(isColorFormat(info.swapchainFormat));
        CHECK(device.supportsFormat(info.swapchainFormat, TextureUsage::ColorTarget));

        // RGBA8 and BGRA8 are on every device, depth formats never as color
        // targets and color formats never as depth targets.
        for ( const TextureFormat format : { TextureFormat::Rgba8, TextureFormat::Bgra8 } )
        {
            CHECK(device.supportsFormat(format, TextureUsage::Sampled | TextureUsage::ColorTarget));
            CHECK_FALSE(device.supportsFormat(format, TextureUsage::DepthTarget));
        }
        for ( const TextureFormat format : { TextureFormat::D24S8, TextureFormat::D32F } )
        {
            CHECK_FALSE(device.supportsFormat(format, TextureUsage::ColorTarget));
        }
        CHECK((device.supportsFormat(TextureFormat::D24S8, TextureUsage::DepthTarget)
            || device.supportsFormat(TextureFormat::D32F, TextureUsage::DepthTarget)));
    });
}

TEST_CASE("A render device offers vsync and sets the present modes it supports")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const PresentModeSupport support = device.presentModeSupport();
        CHECK(support.vsync);
        CHECK(device.presentMode() == PresentMode::Vsync);

        CHECK(device.setPresentMode(PresentMode::Vsync));
        CHECK(device.presentMode() == PresentMode::Vsync);
        noWarning(sink);

        if ( support.immediate )
        {
            CHECK(device.setPresentMode(PresentMode::Immediate));
            CHECK(device.presentMode() == PresentMode::Immediate);
            noWarning(sink);
        }

        if ( support.mailbox )
        {
            CHECK(device.setPresentMode(PresentMode::Mailbox));
            CHECK(device.presentMode() == PresentMode::Mailbox);
            noWarning(sink);
        }
        else
        {
            // An unsupported mode falls back to vsync with one warning.
            CHECK_FALSE(device.setPresentMode(PresentMode::Mailbox));
            CHECK(device.presentMode() == PresentMode::Vsync);
            oneWarning(sink);
        }

        CHECK(device.setPresentMode(PresentMode::Vsync));
        CHECK(device.presentMode() == PresentMode::Vsync);
        noWarning(sink);
    });
}

TEST_CASE("Command list misuse is refused, logged and records nothing")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureHandle target = device.createTexture(TextureDesc{ 4, 4, 1,
            TextureFormat::Rgba8, TextureUsage::ColorTarget | TextureUsage::Sampled });
        REQUIRE_FALSE(target.isNull());
        const std::vector<std::byte> payload = pattern(16, 1);

        CommandList list = device.beginFrame();

        // Render commands outside a pass, and endPass without one.
        list.draw(3);
        oneWarning(sink);
        list.drawIndexed(3);
        oneWarning(sink);
        list.setPipeline(PipelineHandle{});
        oneWarning(sink);
        list.setViewport(Viewport{ 0, 0, 4, 4 });
        oneWarning(sink);
        list.setScissor(ScissorRect{ 0, 0, 4, 4 });
        oneWarning(sink);
        list.bindVertexBuffer(0, BufferHandle{});
        oneWarning(sink);
        list.bindIndexBuffer(BufferHandle{}, IndexType::Uint16);
        oneWarning(sink);
        list.bindTexture(ShaderStage::Fragment, 0, target, SamplerHandle{});
        oneWarning(sink);
        list.pushUniforms(ShaderStage::Vertex, 0, payload);
        oneWarning(sink);
        list.bindStorageBuffer(ShaderStage::Fragment, 0, BufferHandle{});
        oneWarning(sink);
        CHECK_FALSE(list.endPass());
        oneWarning(sink);

        // Passes without attachments, with too many or with the swapchain
        // beside a texture.
        CHECK_FALSE(list.beginPass(PassDesc{}));
        oneWarning(sink);
        PassDesc tooMany;
        for ( std::uint32_t i = 0; i <= kMaxColorTargets; ++i )
        {
            tooMany.colorTargets.push_back(attachment(target));
        }
        CHECK_FALSE(list.beginPass(tooMany));
        oneWarning(sink);
        PassDesc mixed;
        mixed.colorTargets = { attachment(target), attachment(TextureHandle{}) };
        CHECK_FALSE(list.beginPass(mixed));
        oneWarning(sink);
        CHECK(list.commands().empty());

        // Inside a pass: no nesting, no copies, draws need a pipeline (and an
        // index buffer), slots and sizes in range, a sane viewport.
        REQUIRE(list.beginPass(clearPass(target, 0, ClearColor{})));
        CHECK(list.inPass());
        CHECK_FALSE(list.beginPass(clearPass(target, 0, ClearColor{})));
        oneWarning(sink);
        list.copyTexture(target, TextureRegion{ 0, 0, 0, 1, 1 }, target, 0, 1, 1);
        oneWarning(sink);
        list.draw(3);
        oneWarning(sink);
        list.drawIndexed(3);
        oneWarning(sink);
        list.bindVertexBuffer(kMaxVertexBuffers, BufferHandle{});
        oneWarning(sink);
        list.bindTexture(ShaderStage::Fragment, kMaxTextureSlots, target, SamplerHandle{});
        oneWarning(sink);
        list.pushUniforms(ShaderStage::Vertex, kMaxUniformSlots, payload);
        oneWarning(sink);
        list.bindStorageBuffer(ShaderStage::Fragment, kMaxStorageBufferSlots, BufferHandle{});
        oneWarning(sink);
        list.pushUniforms(ShaderStage::Vertex, 0, {});
        oneWarning(sink);
        list.pushUniforms(ShaderStage::Vertex, 0,
            std::vector<std::byte>(kMaxUniformBytes + 1));
        oneWarning(sink);
        list.setViewport(Viewport{ 0, 0, 0, 4 });
        oneWarning(sink);
        list.setViewport(Viewport{ 0, 0, 4, 4, 0.5f, 0.25f });
        oneWarning(sink);
        list.setViewport(Viewport{ 0, 0, 4, 4, 0.0f, 1.5f });
        oneWarning(sink);
        // Only the beginPass was recorded.
        CHECK(list.commands().size() == 1);

        // A pass still open refuses the submit and leaves the list as it was.
        CHECK_FALSE(device.submit(list));
        oneWarning(sink);
        CHECK(list.commands().size() == 1);
        CHECK_FALSE(list.submitted());
        REQUIRE(list.endPass());
        CHECK(device.submit(list));
        CHECK(list.submitted());
        noWarning(sink);

        // Submitted once: no second submit, no further recording.
        CHECK_FALSE(device.submit(list));
        oneWarning(sink);
        CHECK_FALSE(list.beginPass(clearPass(target, 0, ClearColor{})));
        oneWarning(sink);
        list.copyTexture(target, TextureRegion{ 0, 0, 0, 1, 1 }, target, 0, 1, 1);
        oneWarning(sink);

        // A list of an earlier frame is abandoned by beginFrame().
        CommandList abandoned = device.beginFrame();
        CommandList current = device.beginFrame();
        CHECK_FALSE(device.submit(abandoned));
        oneWarning(sink);
        CHECK(device.submit(current));
        noWarning(sink);

        device.destroyTexture(target);
        noWarning(sink);
    });
}

TEST_CASE("A command list belongs to the device that made it")
{
    for ( const DeviceFactory& factory : kDeviceFactories )
    {
        INFO("device: " << std::string(factory.name));
        const std::unique_ptr<Device> first = factory.create();
        const std::unique_ptr<Device> second = factory.create();
        if ( first == nullptr || second == nullptr )
        {
            test::noGpuDevice("no two devices: " + std::string(factory.name));
            continue;
        }
        CaptureSink sink;
        CommandList list = first->beginFrame();
        (void)second->beginFrame();
        CHECK_FALSE(second->submit(list));
        oneWarning(sink);
        CHECK(first->submit(list));
        noWarning(sink);
    }
}

TEST_CASE("Frames run without a window, the swapchain passes included")
{
    forEachDevice([](Device& device)
    {
        if ( device.info().hasSwapchain )
        {
            MESSAGE("not headless, nothing to check: " << device.info().backend);
            return;
        }
        CaptureSink sink;
        const TextureFormat depthFormat = device.supportsFormat(TextureFormat::D24S8,
            TextureUsage::DepthTarget) ? TextureFormat::D24S8 : TextureFormat::D32F;
        const TextureHandle depth = device.createTexture(TextureDesc{ 64, 64, 1, depthFormat,
            TextureUsage::DepthTarget });
        REQUIRE_FALSE(depth.isNull());
        for ( int i = 0; i < 3; ++i )
        {
            CommandList frame = device.beginFrame();
            PassDesc pass = clearPass(TextureHandle{}, 0, ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f });
            pass.depthTarget = DepthAttachment{ depth };
            REQUIRE(frame.beginPass(pass));
            frame.setViewport(Viewport{ 0, 0, 64, 64 });
            frame.setScissor(ScissorRect{ 0, 0, 32, 32 });
            REQUIRE(frame.endPass());
            CHECK(device.submit(frame));
        }
        noWarning(sink);
        device.destroyTexture(depth);
    });
}

TEST_CASE("submit returns false when the backend refuses to submit the frame")
{
    RefusingSubmitDevice device;
    CommandList frame = device.beginFrame();
    CHECK_FALSE(device.submit(frame));
    CHECK(frame.submitted());
    CHECK(frame.commands().empty());
}
