// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// What uploads cost the Vulkan driver, and what happens when sending them
// fails. A level that sent every mip level alone had more than a thousand
// submits underway before its first frame, each with a fence, which is more
// than some systems give a process.

#include "../SdlGpuUploadBatch.h"

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "../../../tests/RenderContractHelpers.h"
#include "FaultyVulkanDriver.h"

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using namespace babylon::render;
    using namespace babylon::render::test;
    using namespace babylon::render::test::contract;

    constexpr std::size_t kBatchBytes = sdl::SdlGpuUploadBatch::kMaxBytes;

    constexpr TextureDesc kSmall{ 8, 8, 1, TextureFormat::Rgba8, TextureUsage::Sampled };
    constexpr std::size_t kSmallBytes = 8 * 8 * 4;

    bool submitEmptyFrame(Device& device)
    {
        CommandList list = device.beginFrame();
        return device.submit(list);
    }
}

TEST_CASE("Vulkan: many textures with all their mips take a few submits and transfer buffers")
{
    CaptureSink sink;
    const std::unique_ptr<Device> device = createFaultyDevice(sink);
    if ( device == nullptr )
    {
        return;
    }
    // Made and filled one after the other, as a level does it: 2 textures of
    // 256x256 for every 100 with 64x64 or less.
    constexpr int kTextures = 300;
    struct Loaded
    {
        TextureDesc desc;
        TextureHandle texture;
    };
    std::vector<Loaded> loaded;
    int uploads = 0;
    gDriver.queueSubmits = 0;
    gDriver.transferBuffers = 0;
    for ( int i = 0; i < kTextures; ++i )
    {
        const std::uint32_t mips = i % 50 == 0 ? 9 : static_cast<std::uint32_t>(4 + i % 4);
        const std::uint32_t side = 1u << (mips - 1);
        const TextureDesc desc{ side, side, mips, TextureFormat::Rgba8, TextureUsage::Sampled };
        const TextureHandle texture = device->createTexture(desc);
        for ( std::uint32_t mip = 0; mip < mips; ++mip )
        {
            REQUIRE(device->uploadTexture(texture, mip,
                pattern(mipBytes(desc, mip), static_cast<std::uint32_t>(i) + mip)));
            ++uploads;
        }
        loaded.push_back(Loaded{ desc, texture });
    }
    REQUIRE(submitEmptyFrame(*device));
    REQUIRE(uploads > 1500);

    // SDL itself submits once for every texture it makes. What is left is the
    // frame and the uploads, less than one full batch of them.
    CHECK(gDriver.queueSubmits - kTextures == 2);
    CHECK(gDriver.transferBuffers > 0);
    CHECK(gDriver.transferBuffers < 12);

    for ( std::size_t i = 0; i < loaded.size(); i += 25 )
    {
        for ( std::uint32_t mip = 0; mip < loaded[i].desc.mipLevels; ++mip )
        {
            REQUIRE(device->readTexture(loaded[i].texture, mip)
                == pattern(mipBytes(loaded[i].desc, mip), static_cast<std::uint32_t>(i) + mip));
        }
    }
    noWarning(sink);
}

TEST_CASE("Vulkan: a full batch of uploads is sent without waiting for a submit")
{
    CaptureSink sink;
    const std::unique_ptr<Device> device = createFaultyDevice(sink);
    if ( device == nullptr )
    {
        return;
    }
    constexpr std::uint32_t kPart = 1u << 20;
    constexpr int kParts = static_cast<int>(kBatchBytes / kPart);
    const BufferHandle buffer = device->createBuffer(BufferDesc{ kPart, BufferUsage::Vertex });
    const std::vector<std::byte> bytes = pattern(kPart, 1);
    gDriver.queueSubmits = 0;
    for ( int batch = 1; batch <= 3; ++batch )
    {
        for ( int i = 0; i < kParts - 1; ++i )
        {
            REQUIRE(device->uploadBuffer(buffer, 0, bytes));
        }
        CHECK(gDriver.queueSubmits == batch - 1);
        REQUIRE(device->uploadBuffer(buffer, 0, bytes));
        CHECK(gDriver.queueSubmits == batch);
    }

    // One upload larger than the limit goes out at once, in one submit.
    const auto large = static_cast<std::uint32_t>(kBatchBytes + 1);
    const BufferHandle largeBuffer = device->createBuffer(BufferDesc{ large, BufferUsage::Vertex });
    gDriver.queueSubmits = 0;
    REQUIRE(device->uploadBuffer(largeBuffer, 0, pattern(large, 2)));
    CHECK(gDriver.queueSubmits == 1);

    // Nothing is pending now, so the frame is all there is to submit.
    gDriver.queueSubmits = 0;
    REQUIRE(submitEmptyFrame(*device));
    CHECK(gDriver.queueSubmits == 1);
    noWarning(sink);
}

TEST_CASE("Vulkan: uploads to destroyed resources are dropped, and their memory stays bounded")
{
    CaptureSink sink;
    std::unique_ptr<Device> device = createFaultyDevice(sink);
    if ( device == nullptr )
    {
        return;
    }
    const std::vector<std::byte> bytes = pattern(kSmallBytes, 1);
    for ( int i = 0; i < 10; ++i )
    {
        const BufferHandle buffer = device->createBuffer(BufferDesc{ kSmallBytes, BufferUsage::Vertex });
        REQUIRE(device->uploadBuffer(buffer, 0, bytes));
        device->destroyBuffer(buffer);
    }
    gDriver.queueSubmits = 0;
    REQUIRE(submitEmptyFrame(*device));
    CHECK(gDriver.queueSubmits == 1);

    // Nobody submits, and the staged bytes still go away batch by batch.
    constexpr std::uint32_t kPart = 1u << 20;
    const std::vector<std::byte> part = pattern(kPart, 2);
    gDriver.transferBuffers = 0;
    for ( std::size_t staged = 0; staged < 4 * kBatchBytes; staged += kPart )
    {
        const BufferHandle buffer = device->createBuffer(BufferDesc{ kPart, BufferUsage::Vertex });
        REQUIRE(device->uploadBuffer(buffer, 0, part));
        device->destroyBuffer(buffer);
    }
    CHECK(gDriver.transferBuffers > 0);
    CHECK(gDriver.liveTransferBuffers < gDriver.transferBuffers);

    // The end of the device sends nothing and leaves no transfer buffer.
    const TextureHandle texture = device->createTexture(kSmall);
    REQUIRE(device->uploadTexture(texture, 0, bytes));
    gDriver.queueSubmits = 0;
    device.reset();
    CHECK(gDriver.queueSubmits == 0);
    CHECK(gDriver.liveTransferBuffers == 0);
    noWarning(sink);
}

TEST_CASE("Vulkan: uploads that can't be sent are lost with one warning, and the device goes on")
{
    struct Sender
    {
        const char* call;   // as in the logged line
        std::function<bool(Device&)> works;
        bool expected;
    };
    const std::vector<std::byte> large(kBatchBytes);
    TextureHandle read;
    BufferHandle target;
    const Sender senders[] = {
        // The frame itself is submitted.
        { "submit", [](Device& device) { return submitEmptyFrame(device); }, true },
        { "readTexture", [&read](Device& device) { return !device.readTexture(read, 0).empty(); },
            false },
        { "uploadBuffer", [&target, &large](Device& device)
            {
                return device.uploadBuffer(target, 0, large);
            }, false },
    };
    for ( const Sender& sender : senders )
    {
        INFO("sent by: " << std::string(sender.call));
        CaptureSink sink;
        const std::unique_ptr<Device> device = createFaultyDevice(sink);
        if ( device == nullptr )
        {
            return;
        }
        const std::vector<std::byte> before = pattern(kSmallBytes, 1);
        const std::vector<std::byte> after = pattern(kSmallBytes, 2);
        const TextureHandle texture = device->createTexture(kSmall);
        read = device->createTexture(kSmall);
        target = device->createBuffer(BufferDesc{ static_cast<std::uint32_t>(large.size()),
            BufferUsage::Vertex });
        REQUIRE(device->uploadTexture(texture, 0, before));
        REQUIRE(device->readTexture(texture, 0) == before);

        REQUIRE(device->uploadTexture(texture, 0, after));
        noWarning(sink);
        gDriver.endFault = Fault{ 0, 1, 0 };
        CHECK(sender.works(*device) == sender.expected);
        REQUIRE(sink.records().size() == 1);
        CHECK(sink.records()[0].message == "render: " + std::string(sender.call)
            + ": SDL_SubmitGPUCommandBuffer failed for the uploads: "
              "vkEndCommandBuffer VK_ERROR_OUT_OF_DEVICE_MEMORY");
        oneWarning(sink);
        CHECK_FALSE(device->isLost());

        // Lost, not late: the next submits don't bring it back.
        CHECK(device->readTexture(texture, 0) == before);
        REQUIRE(device->uploadTexture(texture, 0, after));
        CHECK(device->readTexture(texture, 0) == after);
        noWarning(sink);

        // SDL frees what finished submits used at the next submit. That is
        // everything, so the failed submit holds on to nothing.
        REQUIRE(submitEmptyFrame(*device));
        CHECK(gDriver.liveTransferBuffers == 0);
    }
}

TEST_CASE("Vulkan: an upload that gets no transfer buffer fails alone")
{
    CaptureSink sink;
    const std::unique_ptr<Device> device = createFaultyDevice(sink);
    if ( device == nullptr )
    {
        return;
    }
    const std::vector<std::byte> bytes = pattern(kSmallBytes, 1);
    const TextureHandle texture = device->createTexture(kSmall);
    const TextureHandle other = device->createTexture(kSmall);
    REQUIRE(device->uploadTexture(other, 0, bytes));
    REQUIRE(submitEmptyFrame(*device));

    gDriver.transferBufferFault = Fault{ 0, 1, 0 };
    CHECK_FALSE(device->uploadTexture(texture, 0, bytes));
    oneWarning(sink);
    CHECK(device->uploadTexture(texture, 0, bytes));

    // The next one needs a further transfer buffer. The upload before it is
    // still pending and arrives.
    constexpr std::uint32_t kLarge = 1u << 20;
    const BufferHandle buffer = device->createBuffer(BufferDesc{ kLarge, BufferUsage::Vertex });
    gDriver.transferBufferFault = Fault{ 0, 1, 0 };
    CHECK_FALSE(device->uploadBuffer(buffer, 0, pattern(kLarge, 2)));
    oneWarning(sink);
    CHECK_FALSE(device->isLost());
    CHECK(device->readTexture(texture, 0) == bytes);
    noWarning(sink);
}
