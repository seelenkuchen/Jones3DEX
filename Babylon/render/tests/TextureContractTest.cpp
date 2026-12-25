// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract for textures: handles, descs, layers, uploads,
// readback and copies.

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "RenderContractHelpers.h"

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test::contract;
}

TEST_CASE("Textures are created and destroyed, and stale handles are refused")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureDesc desc{ 16, 8, 1, TextureFormat::Rgba8, TextureUsage::Sampled };

        const TextureHandle first = device.createTexture(desc);
        const TextureHandle second = device.createTexture(desc);
        CHECK_FALSE(first.isNull());
        CHECK_FALSE(second.isNull());
        CHECK(first != second);
        noWarning(sink);

        device.destroyTexture(first);
        noWarning(sink);

        // Every use of the destroyed handle is a logged no-op.
        device.destroyTexture(first);
        oneWarning(sink);
        const std::vector<std::byte> data = pattern(16 * 8 * 4, 1);
        CHECK_FALSE(device.uploadTexture(first, 0, data));
        oneWarning(sink);
        CHECK(device.readTexture(first, 0).empty());
        oneWarning(sink);

        // A new texture never revives the old handle, even in a reused slot.
        const TextureHandle third = device.createTexture(desc);
        CHECK_FALSE(third.isNull());
        CHECK(third != first);
        CHECK_FALSE(device.uploadTexture(first, 0, data));
        oneWarning(sink);
        CHECK(device.uploadTexture(third, 0, data));
        CHECK(device.readTexture(third, 0) == data);
        noWarning(sink);

        // Destroying the null handle is silent; using it is refused.
        device.destroyTexture(TextureHandle{});
        noWarning(sink);
        CHECK(device.readTexture(TextureHandle{}, 0).empty());
        oneWarning(sink);

        // The survivor still works.
        CHECK(device.uploadTexture(second, 0, data));
        noWarning(sink);
        device.destroyTexture(second);
        device.destroyTexture(third);
        noWarning(sink);
    });
}

TEST_CASE("Invalid texture descs are refused with one warning each")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const std::uint32_t maxDimension = device.info().limits.maxTextureDimension;
        const TextureUsage sampled = TextureUsage::Sampled;
        const TextureFormat rgba = TextureFormat::Rgba8;

        const TextureDesc invalid[] = {
            { 0, 8, 1, rgba, sampled },
            { 8, 0, 1, rgba, sampled },
            { maxDimension + 1, 8, 1, rgba, sampled },
            { 8, maxDimension + 1, 1, rgba, sampled },
            { 8, 8, 0, rgba, sampled },
            { 8, 8, 5, rgba, sampled },            // 8x8 has 4 levels
            { 16, 2, 6, rgba, sampled },           // 16x2 has 5 levels
            { 8, 8, 1, rgba, TextureUsage::None },
            { 8, 8, 1, rgba, TextureUsage::ColorTarget | TextureUsage::DepthTarget },
            { 8, 8, 1, TextureFormat::D32F, TextureUsage::ColorTarget },
            { 8, 8, 1, TextureFormat::D24S8, TextureUsage::ColorTarget },
            { 8, 8, 1, rgba, TextureUsage::DepthTarget },
        };
        for ( const TextureDesc& desc : invalid )
        {
            INFO("desc " << desc.width << "x" << desc.height << " mips " << desc.mipLevels
                << " format " << static_cast<int>(desc.format)
                << " usage " << static_cast<int>(desc.usage));
            CHECK(device.createTexture(desc).isNull());
            oneWarning(sink);
        }

        // Every format the device lacks for a usage is refused for it.
        for ( const TextureFormat format : kAllTextureFormats )
        {
            const TextureUsage usage = isDepthFormat(format) ? TextureUsage::DepthTarget : sampled;
            if ( !device.supportsFormat(format, usage) )
            {
                INFO("unsupported format " << static_cast<int>(format));
                CHECK(device.createTexture(TextureDesc{ 8, 8, 1, format, usage }).isNull());
                oneWarning(sink);
            }
        }

        // The bounds themselves are accepted.
        const TextureHandle widest = device.createTexture(TextureDesc{ maxDimension, 1, 1, rgba,
            sampled });
        const TextureHandle fullChain = device.createTexture(TextureDesc{ 16, 2, 5, rgba,
            sampled });
        CHECK_FALSE(widest.isNull());
        CHECK_FALSE(fullChain.isNull());
        noWarning(sink);
        device.destroyTexture(widest);
        device.destroyTexture(fullChain);
    });
}

TEST_CASE("A 2D array texture is created within the layer limit")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const std::uint32_t maxLayers = device.info().limits.maxTextureLayers;
        const TextureUsage usage = TextureUsage::DepthTarget | TextureUsage::Sampled;
        const TextureFormat format = device.supportsFormat(TextureFormat::D32F, usage)
            ? TextureFormat::D32F : TextureFormat::D24S8;
        REQUIRE(device.supportsFormat(format, usage));

        TextureDesc desc{ 8, 8, 1, format, usage };
        desc.layers = 2;
        const TextureHandle two = device.createTexture(desc);
        CHECK_FALSE(two.isNull());
        desc.layers = maxLayers;
        const TextureHandle full = device.createTexture(desc);
        CHECK_FALSE(full.isNull());
        noWarning(sink);

        // 0 layers and past the limit are refused with one warning each.
        desc.layers = 0;
        CHECK(device.createTexture(desc).isNull());
        oneWarning(sink);
        desc.layers = maxLayers + 1;
        CHECK(device.createTexture(desc).isNull());
        oneWarning(sink);

        device.destroyTexture(two);
        device.destroyTexture(full);
        noWarning(sink);
    });
}

TEST_CASE("Upload, readback and copies refuse layered textures")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureUsage usage = TextureUsage::ColorTarget | TextureUsage::Sampled;
        TextureDesc arrayDesc{ 8, 8, 1, TextureFormat::Rgba8, usage };
        arrayDesc.layers = 2;
        const TextureHandle array = device.createTexture(arrayDesc);
        const TextureHandle single = device.createTexture(TextureDesc{ 8, 8, 1,
            TextureFormat::Rgba8, usage });
        REQUIRE_FALSE(array.isNull());
        REQUIRE_FALSE(single.isNull());
        const std::vector<std::byte> bytes = pattern(8 * 8 * 4, 21);
        REQUIRE(device.uploadTexture(single, 0, bytes));
        noWarning(sink);

        CHECK_FALSE(device.uploadTexture(array, 0, bytes));
        oneWarning(sink);
        CHECK(device.readTexture(array, 0).empty());
        oneWarning(sink);
        CHECK(device.readTexture(single, 0) == bytes);

        // A copy from or to a layered texture is dropped at submit with one
        // warning and changes nothing.
        CommandList fromArray = device.beginFrame();
        fromArray.copyTexture(array, TextureRegion{ 0, 0, 0, 2, 2 }, single, 0, 0, 0);
        CHECK(device.submit(fromArray));
        oneWarning(sink);
        CHECK(device.readTexture(single, 0) == bytes);

        CommandList toArray = device.beginFrame();
        toArray.copyTexture(single, TextureRegion{ 0, 0, 0, 2, 2 }, array, 0, 0, 0);
        CHECK(device.submit(toArray));
        oneWarning(sink);
        CHECK(device.readTexture(single, 0) == bytes);

        device.destroyTexture(array);
        device.destroyTexture(single);
        noWarning(sink);
    });
}

TEST_CASE("Uploaded texels read back byte-exact in every mip of every format")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        std::uint32_t seed = 0;
        for ( const TextureFormat format : kAllTextureFormats )
        {
            if ( isDepthFormat(format) || !device.supportsFormat(format, TextureUsage::Sampled) )
            {
                continue;
            }
            INFO("format " << static_cast<int>(format));
            // An odd size, so the mips round down: 13x7, 6x3, 3x1, 1x1.
            const TextureDesc desc{ 13, 7, 4, format, TextureUsage::Sampled };
            const TextureHandle texture = device.createTexture(desc);
            REQUIRE_FALSE(texture.isNull());

            std::vector<std::vector<std::byte>> uploaded;
            for ( std::uint32_t mip = 0; mip < desc.mipLevels; ++mip )
            {
                uploaded.push_back(pattern(mipBytes(desc, mip), ++seed));
                CHECK(device.uploadTexture(texture, mip, uploaded.back()));
            }
            for ( std::uint32_t mip = 0; mip < desc.mipLevels; ++mip )
            {
                INFO("mip " << mip);
                CHECK(device.readTexture(texture, mip) == uploaded[mip]);
            }

            // A region replaces exactly its rows and columns.
            const std::uint32_t texel = bytesPerTexel(format);
            const TextureRegion region{ 0, 3, 2, 4, 3 };
            const std::vector<std::byte> patch = pattern(4 * 3 * texel, ++seed);
            CHECK(device.uploadTexture(texture, region, patch));
            std::vector<std::byte> expected = uploaded[0];
            for ( std::uint32_t row = 0; row < region.height; ++row )
            {
                for ( std::uint32_t i = 0; i < region.width * texel; ++i )
                {
                    expected[((region.y + row) * desc.width + region.x) * texel + i] =
                        patch[row * region.width * texel + i];
                }
            }
            CHECK(device.readTexture(texture, 0) == expected);
            CHECK(device.readTexture(texture, 1) == uploaded[1]);
            noWarning(sink);

            // Wrong sizes, regions outside the mip and mips out of range are
            // refused and change nothing.
            CHECK_FALSE(device.uploadTexture(texture, 0, pattern(mipBytes(desc, 0) - 1, 1)));
            oneWarning(sink);
            CHECK_FALSE(device.uploadTexture(texture, 0, pattern(mipBytes(desc, 0) + 1, 1)));
            oneWarning(sink);
            CHECK_FALSE(device.uploadTexture(texture, TextureRegion{ 1, 4, 0, 3, 1 },
                pattern(3 * texel, 1)));
            oneWarning(sink);
            CHECK_FALSE(device.uploadTexture(texture, TextureRegion{ 0, 0, 0, 0, 1 }, {}));
            oneWarning(sink);
            CHECK_FALSE(device.uploadTexture(texture, 4, pattern(texel, 1)));
            oneWarning(sink);
            CHECK(device.readTexture(texture, 4).empty());
            oneWarning(sink);
            CHECK(device.readTexture(texture, 0) == expected);
            CHECK(device.readTexture(texture, 1) == uploaded[1]);
            noWarning(sink);
            device.destroyTexture(texture);
        }

        // Depth textures are never uploaded or read back.
        const TextureFormat depth = device.supportsFormat(TextureFormat::D32F,
            TextureUsage::DepthTarget) ? TextureFormat::D32F : TextureFormat::D24S8;
        const TextureHandle depthTexture = device.createTexture(TextureDesc{ 4, 4, 1, depth,
            TextureUsage::DepthTarget });
        REQUIRE_FALSE(depthTexture.isNull());
        CHECK_FALSE(device.uploadTexture(depthTexture, 0, pattern(4 * 4 * 4, 1)));
        oneWarning(sink);
        CHECK(device.readTexture(depthTexture, 0).empty());
        oneWarning(sink);
        device.destroyTexture(depthTexture);
    });
}

TEST_CASE("copyTexture copies exactly the region, and bad copies are dropped")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const TextureDesc desc{ 8, 8, 2, TextureFormat::Rgba8, TextureUsage::Sampled };
        const TextureHandle source = device.createTexture(desc);
        const TextureHandle destination = device.createTexture(desc);
        const TextureHandle other = device.createTexture(TextureDesc{ 8, 8, 1,
            TextureFormat::Bgra8, TextureUsage::Sampled });
        REQUIRE_FALSE(source.isNull());
        REQUIRE_FALSE(destination.isNull());
        REQUIRE_FALSE(other.isNull());
        const std::vector<std::byte> sourceBytes = pattern(mipBytes(desc, 0), 3);
        const std::vector<std::byte> destinationBytes = pattern(mipBytes(desc, 0), 4);
        REQUIRE(device.uploadTexture(source, 0, sourceBytes));
        REQUIRE(device.uploadTexture(destination, 0, destinationBytes));
        REQUIRE(device.uploadTexture(destination, 1, pattern(mipBytes(desc, 1), 5)));

        // 3x2 texels from (1,1) of the source to (4,5) of the destination,
        // and 4x4 of the source's mip 0 into its own mip 1.
        CommandList frame = device.beginFrame();
        frame.copyTexture(source, TextureRegion{ 0, 1, 1, 3, 2 }, destination, 0, 4, 5);
        frame.copyTexture(source, TextureRegion{ 0, 4, 4, 4, 4 }, source, 1, 0, 0);
        REQUIRE(device.submit(frame));
        noWarning(sink);

        std::vector<std::byte> expected = destinationBytes;
        for ( std::uint32_t row = 0; row < 2; ++row )
        {
            for ( std::uint32_t i = 0; i < 3 * 4; ++i )
            {
                expected[((5 + row) * 8 + 4) * 4 + i] = sourceBytes[((1 + row) * 8 + 1) * 4 + i];
            }
        }
        CHECK(device.readTexture(destination, 0) == expected);
        std::vector<std::byte> expectedMip1;
        expectedMip1.reserve(4 * 4 * 4);
        for ( std::uint32_t row = 0; row < 4; ++row )
        {
            const auto first = sourceBytes.begin() + ((4 + row) * 8 + 4) * 4;
            expectedMip1.insert(expectedMip1.end(), first, first + 4 * 4);
        }
        CHECK(device.readTexture(source, 1) == expectedMip1);

        // Out of bounds at either end, different formats, the same mip and a
        // stale texture: each dropped with one warning, nothing copied, the
        // submit itself accepted.
        const TextureHandle stale = device.createTexture(desc);
        device.destroyTexture(stale);
        const auto dropped = [&](auto record)
        {
            CommandList list = device.beginFrame();
            record(list);
            CHECK(device.submit(list));
            oneWarning(sink);
            CHECK(device.readTexture(destination, 0) == expected);
        };
        dropped([&](CommandList& list) {
            list.copyTexture(source, TextureRegion{ 0, 6, 0, 3, 1 }, destination, 0, 0, 0); });
        dropped([&](CommandList& list) {
            list.copyTexture(source, TextureRegion{ 0, 0, 0, 3, 1 }, destination, 0, 6, 0); });
        dropped([&](CommandList& list) {
            list.copyTexture(source, TextureRegion{ 0, 0, 0, 2, 2 }, destination, 1, 3, 3); });
        dropped([&](CommandList& list) {
            list.copyTexture(other, TextureRegion{ 0, 0, 0, 2, 2 }, destination, 0, 0, 0); });
        dropped([&](CommandList& list) {
            list.copyTexture(destination, TextureRegion{ 0, 0, 0, 2, 2 }, destination, 0, 4, 4); });
        dropped([&](CommandList& list) {
            list.copyTexture(stale, TextureRegion{ 0, 0, 0, 2, 2 }, destination, 0, 0, 0); });

        device.destroyTexture(source);
        device.destroyTexture(destination);
        device.destroyTexture(other);
        noWarning(sink);
    });
}
