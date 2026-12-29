// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract for the order and lifetime of uploads. A backend may
// collect uploads and send them later, and nobody may notice: every case here
// makes several uploads before anything looks at them. That a draw sees the
// uploads before it is in ShaderDrawTest.cpp, which never waits in between.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "RenderContractHelpers.h"

#include <doctest.h>

#include <algorithm>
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

    constexpr std::uint32_t kMebibyte = 1u << 20;

    // More than any backend collects before it sends (16 MiB on SDL GPU).
    constexpr std::uint32_t kBeyondAnyBatch = 40 * kMebibyte;

    constexpr std::uint32_t kSide = 8;
    constexpr TextureDesc kTexture{ kSide, kSide, 1, TextureFormat::Rgba8, TextureUsage::Sampled };
    constexpr std::size_t kTextureBytes = std::size_t{ kSide } * kSide * 4;

    // A frame that copies all of source to destination.
    void submitCopy(Device& device, TextureHandle source, TextureHandle destination)
    {
        CommandList list = device.beginFrame();
        list.copyTexture(source, TextureRegion{ 0, 0, 0, kSide, kSide }, destination, 0, 0, 0);
        REQUIRE(device.submit(list));
    }
}

TEST_CASE("Of several uploads to the same place the last one wins")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureHandle texture = device.createTexture(kTexture);
        const BufferHandle buffer = device.createBuffer(BufferDesc{ 256, BufferUsage::Vertex });

        std::vector<std::byte> texels;
        std::vector<std::byte> bytes;
        for ( std::uint32_t i = 0; i < 20; ++i )
        {
            texels = pattern(kTextureBytes, i);
            bytes = pattern(256, 100 + i);
            REQUIRE(device.uploadTexture(texture, 0, texels));
            REQUIRE(device.uploadBuffer(buffer, 0, bytes));
        }
        // Then two overlapping parts of each, in this order.
        const auto fill = [&](std::uint32_t at, std::uint32_t size, std::byte value)
        {
            REQUIRE(device.uploadTexture(texture, TextureRegion{ 0, at, at, size, size },
                std::vector<std::byte>(std::size_t{ size } * size * 4, value)));
            REQUIRE(device.uploadBuffer(buffer, at, std::vector<std::byte>(size, value)));
            for ( std::uint32_t y = at; y < at + size; ++y )
            {
                std::fill_n(texels.begin() + (y * kSide + at) * 4, size * 4, value);
            }
            std::fill_n(bytes.begin() + at, size, value);
        };
        fill(1, 5, std::byte{ 0xAA });
        fill(3, 4, std::byte{ 0x55 });

        CHECK(device.readTexture(texture, 0) == texels);
        CHECK(device.readBuffer(buffer, 0, 256) == bytes);
        noWarning(sink);
    });
}

TEST_CASE("A submitted list sees the uploads made before it and none made after it")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureHandle source = device.createTexture(kTexture);
        const TextureHandle first = device.createTexture(kTexture);
        const TextureHandle second = device.createTexture(kTexture);
        const std::vector<std::byte> before = pattern(kTextureBytes, 1);
        const std::vector<std::byte> between = pattern(kTextureBytes, 2);
        const std::vector<std::byte> after = pattern(kTextureBytes, 3);

        REQUIRE(device.uploadTexture(source, 0, before));
        submitCopy(device, source, first);
        REQUIRE(device.uploadTexture(source, 0, between));
        submitCopy(device, source, second);
        REQUIRE(device.uploadTexture(source, 0, after));

        CHECK(device.readTexture(first, 0) == before);
        CHECK(device.readTexture(second, 0) == between);
        CHECK(device.readTexture(source, 0) == after);
        noWarning(sink);
    });
}

TEST_CASE("A list writes over the uploads made before it, and an upload after it over the list")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const BufferHandle buffer = device.createBuffer(BufferDesc{ 64, BufferUsage::Vertex });
        const std::vector<std::byte> uploaded = pattern(64, 4);
        const std::vector<std::byte> updated = pattern(16, 5);
        const std::vector<std::byte> last = pattern(4, 6);

        // The upload is made while the list is being recorded, which changes
        // nothing: the list takes effect at its submit.
        CommandList list = device.beginFrame();
        list.updateBuffer(buffer, 8, updated);
        REQUIRE(device.uploadBuffer(buffer, 0, uploaded));
        REQUIRE(device.submit(list));
        REQUIRE(device.uploadBuffer(buffer, 12, last));

        std::vector<std::byte> expected = uploaded;
        std::copy(updated.begin(), updated.end(), expected.begin() + 8);
        std::copy(last.begin(), last.end(), expected.begin() + 12);
        CHECK(device.readBuffer(buffer, 0, 64) == expected);
        noWarning(sink);
    });
}

TEST_CASE("A read sees the uploads before it without a submit in between")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureHandle texture = device.createTexture(kTexture);
        const BufferHandle buffer = device.createBuffer(BufferDesc{ 64, BufferUsage::Index });
        for ( std::uint32_t i = 0; i < 3; ++i )
        {
            const std::vector<std::byte> texels = pattern(kTextureBytes, i);
            const std::vector<std::byte> bytes = pattern(64, 10 + i);
            REQUIRE(device.uploadTexture(texture, 0, texels));
            REQUIRE(device.uploadBuffer(buffer, 0, bytes));
            CHECK(device.readTexture(texture, 0) == texels);
            CHECK(device.readBuffer(buffer, 0, 64) == bytes);
        }
        noWarning(sink);
    });
}

// Widths that don't fill a row of any alignment, sizes that fall between the
// offsets, and texels of 2, 4 and 8 bytes.
TEST_CASE("Uploads of textures and buffers of odd sizes don't disturb each other")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        struct Uploaded
        {
            TextureHandle texture;
            BufferHandle buffer;
            std::vector<std::vector<std::byte>> mips;
            std::vector<std::byte> bytes;
        };
        constexpr TextureFormat kFormats[] = { TextureFormat::B5G6R5, TextureFormat::Rgba8,
            TextureFormat::Rgba16F };
        std::vector<Uploaded> all;
        for ( std::uint32_t i = 0; i < 60; ++i )
        {
            const TextureDesc desc{ 65 + i * 3, 64 + i, 5, kFormats[i % 3], TextureUsage::Sampled };
            const std::uint32_t size = 1 + i * 37;
            Uploaded one{ device.createTexture(desc),
                device.createBuffer(BufferDesc{ size, BufferUsage::Vertex }), {}, pattern(size, i) };
            for ( std::uint32_t mip = 0; mip < desc.mipLevels; ++mip )
            {
                one.mips.push_back(pattern(mipBytes(desc, mip), i * 8 + mip));
                REQUIRE(device.uploadTexture(one.texture, mip, one.mips.back()));
            }
            REQUIRE(device.uploadBuffer(one.buffer, 0, one.bytes));
            all.push_back(one);
        }
        for ( const Uploaded& one : all )
        {
            for ( std::uint32_t mip = 0; mip < one.mips.size(); ++mip )
            {
                REQUIRE(device.readTexture(one.texture, mip) == one.mips[mip]);
            }
            REQUIRE(device.readBuffer(one.buffer, 0, static_cast<std::uint32_t>(one.bytes.size()))
                == one.bytes);
        }
        noWarning(sink);
    });
}

TEST_CASE("Resources with an upload underway can be destroyed and made anew")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureHandle keptTexture = device.createTexture(kTexture);
        const BufferHandle keptBuffer = device.createBuffer(BufferDesc{ 64, BufferUsage::Vertex });
        const std::vector<std::byte> keptTexels = pattern(kTextureBytes, 1);
        const std::vector<std::byte> keptBytes = pattern(64, 2);
        REQUIRE(device.uploadTexture(keptTexture, 0, keptTexels));
        REQUIRE(device.uploadBuffer(keptBuffer, 0, keptBytes));

        // Each new texture is smaller than the one before, so an upload that
        // went to the wrong one would be out of bounds.
        for ( std::uint32_t side = 64; side > kSide; side /= 2 )
        {
            const TextureHandle texture = device.createTexture(
                TextureDesc{ side, side, 1, TextureFormat::Rgba8, TextureUsage::Sampled });
            const BufferHandle buffer = device.createBuffer(BufferDesc{ side * 64,
                BufferUsage::Vertex });
            REQUIRE(device.uploadTexture(texture, 0, pattern(std::size_t{ side } * side * 4, side)));
            REQUIRE(device.uploadBuffer(buffer, 0, pattern(side * 64, side)));
            device.destroyTexture(texture);
            device.destroyBuffer(buffer);
        }
        const TextureHandle newTexture = device.createTexture(kTexture);
        const BufferHandle newBuffer = device.createBuffer(BufferDesc{ 64, BufferUsage::Vertex });
        const std::vector<std::byte> newTexels = pattern(kTextureBytes, 3);
        const std::vector<std::byte> newBytes = pattern(64, 4);
        REQUIRE(device.uploadTexture(newTexture, 0, newTexels));
        REQUIRE(device.uploadBuffer(newBuffer, 0, newBytes));

        CHECK(device.readTexture(newTexture, 0) == newTexels);
        CHECK(device.readBuffer(newBuffer, 0, 64) == newBytes);
        CHECK(device.readTexture(keptTexture, 0) == keptTexels);
        CHECK(device.readBuffer(keptBuffer, 0, 64) == keptBytes);

        // Destroyed after the submit that uses it, right behind its upload.
        REQUIRE(device.uploadTexture(newTexture, 0, keptTexels));
        submitCopy(device, newTexture, keptTexture);
        device.destroyTexture(newTexture);
        CHECK(device.readTexture(keptTexture, 0) == keptTexels);
        noWarning(sink);
    });
}

TEST_CASE("More uploads than are collected at once arrive complete and in order")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureHandle texture = device.createTexture(kTexture);
        const BufferHandle buffer = device.createBuffer(BufferDesc{ kBeyondAnyBatch,
            BufferUsage::Vertex });
        const std::vector<std::byte> zeros(kBeyondAnyBatch);
        const std::vector<std::byte> bytes = pattern(kBeyondAnyBatch, 9);

        // The first upload is larger than the limit on its own, and what comes
        // before and after it is not.
        REQUIRE(device.uploadTexture(texture, 0, pattern(kTextureBytes, 1)));
        REQUIRE(device.uploadBuffer(buffer, 0, zeros));
        constexpr std::uint32_t kPart = 700001;
        for ( std::uint32_t at = 0; at < kBeyondAnyBatch; at += kPart )
        {
            REQUIRE(device.uploadBuffer(buffer, at, std::span(bytes).subspan(at,
                std::min(kPart, kBeyondAnyBatch - at))));
            REQUIRE(device.uploadTexture(texture, 0, pattern(kTextureBytes, at)));
        }
        const std::vector<std::byte> last = pattern(kTextureBytes, 2);
        REQUIRE(device.uploadTexture(texture, 0, last));

        // Not CHECK(a == b), which would print both on a failure.
        const bool same = device.readBuffer(buffer, 0, kBeyondAnyBatch) == bytes;
        CHECK(same);
        CHECK(device.readTexture(texture, 0) == last);
        noWarning(sink);
    });
}

TEST_CASE("A device ends cleanly with uploads that nothing ever looked at")
{
    for ( const DeviceFactory& factory : kDeviceFactories )
    {
        INFO("device: " << std::string(factory.name));
        CaptureSink sink;
        std::unique_ptr<Device> device = factory.create();
        if ( device == nullptr )
        {
            babylon::render::test::noGpuDevice("no device: " + std::string(factory.name));
            continue;
        }
        const TextureHandle texture = device->createTexture(kTexture);
        const BufferHandle buffer = device->createBuffer(BufferDesc{ 64, BufferUsage::Vertex });
        REQUIRE(device->uploadTexture(texture, 0, pattern(kTextureBytes, 1)));
        REQUIRE(device->uploadBuffer(buffer, 0, pattern(64, 1)));
        device.reset();
        noWarning(sink);
    }
}
