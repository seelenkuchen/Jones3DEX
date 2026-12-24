// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract for passes: attachments, the layers they name, clears
// and what drops a pass.

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "RenderContractHelpers.h"

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test::contract;

    std::vector<std::byte> bytesOf(std::initializer_list<unsigned> values)
    {
        std::vector<std::byte> bytes;
        for ( const unsigned value : values )
        {
            bytes.push_back(static_cast<std::byte>(value));
        }
        return bytes;
    }

    // n copies of one texel.
    std::vector<std::byte> repeated(const std::vector<std::byte>& texel, std::size_t n)
    {
        std::vector<std::byte> bytes;
        for ( std::size_t i = 0; i < n; ++i )
        {
            bytes.insert(bytes.end(), texel.begin(), texel.end());
        }
        return bytes;
    }
}

TEST_CASE("Attachments name a layer within the texture's layers")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureUsage depthUsage = TextureUsage::DepthTarget | TextureUsage::Sampled;
        const TextureFormat depthFormat = device.supportsFormat(TextureFormat::D32F, depthUsage)
            ? TextureFormat::D32F : TextureFormat::D24S8;
        const TextureUsage colorUsage = TextureUsage::ColorTarget | TextureUsage::Sampled;
        REQUIRE(device.supportsFormat(depthFormat, depthUsage));
        REQUIRE(device.supportsFormat(TextureFormat::Rgba8, colorUsage));

        TextureDesc depthDesc{ 8, 8, 1, depthFormat, depthUsage };
        depthDesc.layers = 2;
        TextureDesc colorDesc{ 8, 8, 1, TextureFormat::Rgba8, colorUsage };
        colorDesc.layers = 2;
        const TextureHandle depth = device.createTexture(depthDesc);
        const TextureHandle color = device.createTexture(colorDesc);
        REQUIRE_FALSE(depth.isNull());
        REQUIRE_FALSE(color.isNull());
        noWarning(sink);

        // A layer within range runs; a layer past the texture's layers drops
        // the pass with one warning, like the other invalid passes.
        CommandList accepted = device.beginFrame();
        PassDesc inRange;
        inRange.colorTargets = { ColorAttachment{ color, 0, LoadOp::Clear, StoreOp::Store,
            ClearColor{}, 1 } };
        inRange.depthTarget = DepthAttachment{ depth, LoadOp::Clear, StoreOp::Store, 1.0f, 0, 1 };
        REQUIRE(accepted.beginPass(inRange));
        REQUIRE(accepted.endPass());
        CHECK(device.submit(accepted));
        noWarning(sink);

        CommandList badDepth = device.beginFrame();
        PassDesc depthOutOfRange;
        depthOutOfRange.depthTarget = DepthAttachment{ depth, LoadOp::Clear, StoreOp::Store,
            1.0f, 0, 2 };
        REQUIRE(badDepth.beginPass(depthOutOfRange));
        REQUIRE(badDepth.endPass());
        CHECK(device.submit(badDepth));
        oneWarning(sink);

        CommandList badColor = device.beginFrame();
        PassDesc colorOutOfRange;
        colorOutOfRange.colorTargets = { ColorAttachment{ color, 0, LoadOp::Clear,
            StoreOp::Store, ClearColor{}, 2 } };
        REQUIRE(badColor.beginPass(colorOutOfRange));
        REQUIRE(badColor.endPass());
        CHECK(device.submit(badColor));
        oneWarning(sink);

        device.destroyTexture(depth);
        device.destroyTexture(color);
        noWarning(sink);
    });
}

TEST_CASE("A cleared color target reads back as the clear color in its format")
{
    // The expected texels are written out by hand from the layouts in
    // Texture.h, not computed by the code under test.
    struct Expected
    {
        TextureFormat format;
        std::vector<std::byte> red;    // clear (1, 0, 0, 1)
        std::vector<std::byte> cyan;   // clear (0, 1, 1, 0)
    };
    const Expected expectations[] = {
        { TextureFormat::Rgba8, bytesOf({ 0xFF, 0x00, 0x00, 0xFF }), bytesOf({ 0x00, 0xFF, 0xFF, 0x00 }) },
        { TextureFormat::Bgra8, bytesOf({ 0x00, 0x00, 0xFF, 0xFF }), bytesOf({ 0xFF, 0xFF, 0x00, 0x00 }) },
        { TextureFormat::B5G6R5, bytesOf({ 0x00, 0xF8 }), bytesOf({ 0xFF, 0x07 }) },
        { TextureFormat::B5G5R5A1, bytesOf({ 0x00, 0xFC }), bytesOf({ 0xFF, 0x03 }) },
        { TextureFormat::B4G4R4A4, bytesOf({ 0x00, 0xFF }), bytesOf({ 0xFF, 0x00 }) },
        { TextureFormat::R10G10B10A2, bytesOf({ 0xFF, 0x03, 0x00, 0xC0 }),
            bytesOf({ 0x00, 0xFC, 0xFF, 0x3F }) },
        // Half floats: 1.0 is 0x3C00, 0.0 is 0x0000, red first.
        { TextureFormat::Rgba16F, bytesOf({ 0x00, 0x3C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3C }),
            bytesOf({ 0x00, 0x00, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x00 }) },
    };

    forEachDevice([&expectations](Device& device)
    {
        CaptureSink sink;
        for ( const Expected& expected : expectations )
        {
            const TextureUsage usage = TextureUsage::Sampled | TextureUsage::ColorTarget;
            if ( !device.supportsFormat(expected.format, usage) )
            {
                continue;
            }
            INFO("format " << static_cast<int>(expected.format));
            const TextureDesc desc{ 4, 4, 2, expected.format, usage };
            const TextureHandle target = device.createTexture(desc);
            REQUIRE_FALSE(target.isNull());
            const std::vector<std::byte> mip1 = pattern(mipBytes(desc, 1), 9);
            REQUIRE(device.uploadTexture(target, 1, mip1));

            CommandList frame = device.beginFrame();
            REQUIRE(frame.beginPass(clearPass(target, 0, ClearColor{ 1.0f, 0.0f, 0.0f, 1.0f })));
            REQUIRE(frame.endPass());
            REQUIRE(device.submit(frame));
            CHECK(device.readTexture(target, 0) == repeated(expected.red, 16));
            // A pass clears only the mip it targets.
            CHECK(device.readTexture(target, 1) == mip1);

            CommandList next = device.beginFrame();
            REQUIRE(next.beginPass(clearPass(target, 1, ClearColor{ 0.0f, 1.0f, 1.0f, 0.0f })));
            REQUIRE(next.endPass());
            REQUIRE(device.submit(next));
            CHECK(device.readTexture(target, 0) == repeated(expected.red, 16));
            CHECK(device.readTexture(target, 1) == repeated(expected.cyan, 4));
            noWarning(sink);
            device.destroyTexture(target);
        }
    });
}

TEST_CASE("A pass with several color targets clears each to its own color")
{
    // The expected texels are written out by hand from Texture.h.
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureUsage usage = TextureUsage::Sampled | TextureUsage::ColorTarget;
        const TextureFormat second = device.supportsFormat(TextureFormat::R10G10B10A2, usage)
            ? TextureFormat::R10G10B10A2 : TextureFormat::Rgba8;
        const TextureHandle color = device.createTexture(TextureDesc{ 4, 2, 1,
            TextureFormat::Bgra8, usage });
        const TextureHandle other = device.createTexture(TextureDesc{ 4, 2, 1, second, usage });
        const TextureHandle loaded = device.createTexture(TextureDesc{ 4, 2, 1,
            TextureFormat::Rgba8, usage });
        REQUIRE_FALSE(color.isNull());
        REQUIRE_FALSE(other.isNull());
        REQUIRE_FALSE(loaded.isNull());
        const std::vector<std::byte> loadedBytes = pattern(32, 5);
        REQUIRE(device.uploadTexture(loaded, 0, loadedBytes));

        CommandList frame = device.beginFrame();
        PassDesc pass;
        pass.colorTargets = {
            ColorAttachment{ color, 0, LoadOp::Clear, StoreOp::Store, ClearColor{ 1, 0, 0, 1 } },
            ColorAttachment{ other, 0, LoadOp::Clear, StoreOp::Store, ClearColor{ 0, 1, 1, 0 } },
            ColorAttachment{ loaded, 0, LoadOp::Load, StoreOp::Store, ClearColor{ 1, 1, 1, 1 } },
        };
        REQUIRE(frame.beginPass(pass));
        REQUIRE(frame.endPass());
        CHECK(device.submit(frame));
        noWarning(sink);

        CHECK(device.readTexture(color, 0) == repeated(bytesOf({ 0x00, 0x00, 0xFF, 0xFF }), 8));
        CHECK(device.readTexture(other, 0) == (second == TextureFormat::R10G10B10A2
            ? repeated(bytesOf({ 0x00, 0xFC, 0xFF, 0x3F }), 8)
            : repeated(bytesOf({ 0x00, 0xFF, 0xFF, 0x00 }), 8)));
        CHECK(device.readTexture(loaded, 0) == loadedBytes);
        noWarning(sink);
        device.destroyTexture(color);
        device.destroyTexture(other);
        device.destroyTexture(loaded);
    });
}

TEST_CASE("Passes with stale attachments are dropped whole at submit")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureUsage usage = TextureUsage::ColorTarget | TextureUsage::Sampled;
        const TextureHandle kept = device.createTexture(TextureDesc{ 4, 4, 1,
            TextureFormat::Rgba8, usage });
        const TextureHandle gone = device.createTexture(TextureDesc{ 4, 4, 1,
            TextureFormat::Rgba8, usage });
        const TextureHandle sampledOnly = device.createTexture(TextureDesc{ 4, 4, 1,
            TextureFormat::Rgba8, TextureUsage::Sampled });
        const TextureHandle small = device.createTexture(TextureDesc{ 2, 2, 1,
            TextureFormat::Rgba8, usage });
        REQUIRE_FALSE(kept.isNull());
        REQUIRE_FALSE(gone.isNull());
        REQUIRE_FALSE(sampledOnly.isNull());
        REQUIRE_FALSE(small.isNull());
        const std::vector<std::byte> keptBytes = pattern(64, 2);
        REQUIRE(device.uploadTexture(kept, 0, keptBytes));

        // The stale pass goes with everything in it, the next pass runs.
        CommandList frame = device.beginFrame();
        PassDesc both;
        both.colorTargets = { ColorAttachment{ kept, 0, LoadOp::Clear, StoreOp::Store,
            ClearColor{ 1, 1, 1, 1 } }, attachment(gone) };
        REQUIRE(frame.beginPass(both));
        frame.setViewport(Viewport{ 0, 0, 4, 4 });
        REQUIRE(frame.endPass());
        device.destroyTexture(gone);
        REQUIRE(frame.beginPass(clearPass(small, 0, ClearColor{ 1, 1, 1, 1 })));
        REQUIRE(frame.endPass());
        CHECK(device.submit(frame));
        oneWarning(sink);
        CHECK(device.readTexture(kept, 0) == keptBytes);
        CHECK(device.readTexture(small, 0) == std::vector<std::byte>(16, std::byte{ 0xFF }));

        // A target without ColorTarget usage, attachments of different sizes
        // and a mip out of range are dropped the same way.
        for ( const PassDesc& pass : {
            clearPass(sampledOnly, 0, ClearColor{ 1, 1, 1, 1 }),
            PassDesc{ { attachment(kept), attachment(small) }, std::nullopt },
            clearPass(kept, 1, ClearColor{ 1, 1, 1, 1 }) } )
        {
            CommandList list = device.beginFrame();
            REQUIRE(list.beginPass(pass));
            REQUIRE(list.endPass());
            CHECK(device.submit(list));
            oneWarning(sink);
            CHECK(device.readTexture(kept, 0) == keptBytes);
        }

        device.destroyTexture(kept);
        device.destroyTexture(sampledOnly);
        device.destroyTexture(small);
        noWarning(sink);
    });
}
