// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract for buffers and samplers.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>
#include <babylon/log/Log.h>

#include "RenderContractHelpers.h"

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using babylon::log::Level;
    using namespace babylon::render;
    using namespace babylon::render::test::contract;
}

TEST_CASE("Buffers are created, uploaded and read back within their limits")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const BufferHandle buffer = device.createBuffer(BufferDesc{ 64,
            BufferUsage::Vertex | BufferUsage::Index });
        REQUIRE_FALSE(buffer.isNull());
        const std::vector<std::byte> whole = pattern(64, 6);
        CHECK(device.uploadBuffer(buffer, 0, whole));
        const std::vector<std::byte> part = pattern(16, 7);
        CHECK(device.uploadBuffer(buffer, 48, part));
        std::vector<std::byte> expected = whole;
        std::copy(part.begin(), part.end(), expected.begin() + 48);
        CHECK(device.readBuffer(buffer, 0, 64) == expected);
        CHECK(device.readBuffer(buffer, 40, 16) == std::vector<std::byte>(
            expected.begin() + 40, expected.begin() + 56));
        noWarning(sink);

        // Size limits and ranges past the end.
        const std::uint32_t maxSize = device.info().limits.maxBufferSize;
        CHECK(device.createBuffer(BufferDesc{ 0, BufferUsage::Vertex }).isNull());
        oneWarning(sink);
        CHECK(device.createBuffer(BufferDesc{ maxSize + 1, BufferUsage::Vertex }).isNull());
        oneWarning(sink);
        CHECK(device.createBuffer(BufferDesc{ 64, BufferUsage::None }).isNull());
        oneWarning(sink);
        CHECK_FALSE(device.uploadBuffer(buffer, 49, part));
        oneWarning(sink);
        CHECK_FALSE(device.uploadBuffer(buffer, 0, {}));
        oneWarning(sink);
        CHECK(device.readBuffer(buffer, 60, 5).empty());
        oneWarning(sink);
        CHECK(device.readBuffer(buffer, 0, 0).empty());
        oneWarning(sink);
        CHECK(device.readBuffer(buffer, 0, 64) == expected);
        noWarning(sink);

        // Stale buffer handles are logged no-ops.
        device.destroyBuffer(buffer);
        noWarning(sink);
        CHECK_FALSE(device.uploadBuffer(buffer, 0, part));
        oneWarning(sink);
        CHECK(device.readBuffer(buffer, 0, 4).empty());
        oneWarning(sink);
        device.destroyBuffer(buffer);
        oneWarning(sink);
        device.destroyBuffer(BufferHandle{});
        noWarning(sink);

        // Samplers have the same handle lifetime.
        const SamplerHandle sampler = device.createSampler(SamplerDesc{});
        CHECK_FALSE(sampler.isNull());
        device.destroySampler(sampler);
        noWarning(sink);
        device.destroySampler(sampler);
        oneWarning(sink);
    });
}

TEST_CASE("Samplers accept every filter combination and anisotropy level")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;

        SamplerDesc desc;
        desc.minFilter = Filter::Nearest;
        desc.magFilter = Filter::Linear;
        desc.mipFilter = Filter::Linear;
        desc.addressU  = AddressMode::ClampToEdge;
        desc.addressV  = AddressMode::MirroredRepeat;
        desc.maxAnisotropy = 8.0f;
        const SamplerHandle sampler = device.createSampler(desc);
        CHECK_FALSE(sampler.isNull());
        noWarning(sink);

        // Off, off by a non-finite value and far past the device limit are
        // all accepted; the backend clamps what it maps.
        const float aLevels[] = { 1.0f, 2.0f, 16.0f, 1000.0f,
            std::numeric_limits<float>::quiet_NaN() };
        for ( const float level : aLevels )
        {
            SamplerDesc aniso = desc;
            aniso.maxAnisotropy = level;
            const SamplerHandle other = device.createSampler(aniso);
            CHECK_FALSE(other.isNull());
            noWarning(sink);
            device.destroySampler(other);
            noWarning(sink);
        }

        device.destroySampler(sampler);
        noWarning(sink);
    });
}

TEST_CASE("Comparison samplers are created with every compare operation")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const CompareOp ops[] = { CompareOp::Never, CompareOp::Less, CompareOp::Equal,
            CompareOp::LessOrEqual, CompareOp::Greater, CompareOp::NotEqual,
            CompareOp::GreaterOrEqual, CompareOp::Always };
        for ( const CompareOp op : ops )
        {
            SamplerDesc desc;
            desc.compare = op;
            const SamplerHandle sampler = device.createSampler(desc);
            CHECK_FALSE(sampler.isNull());
            noWarning(sink);
            device.destroySampler(sampler);
            noWarning(sink);
        }
    });
}

TEST_CASE("updateBuffer writes in list order, outside passes and within the buffer")
{
    forEachDevice([](Device& device)
    {
        CaptureSink sink;
        const BufferHandle buffer = device.createBuffer(BufferDesc{ 64, BufferUsage::Vertex });
        const TextureHandle target = device.createTexture(TextureDesc{ 4, 4, 1,
            TextureFormat::Rgba8, TextureUsage::ColorTarget });
        REQUIRE_FALSE(buffer.isNull());
        REQUIRE_FALSE(target.isNull());
        const std::vector<std::byte> initial = pattern(64, 11);
        REQUIRE(device.uploadBuffer(buffer, 0, initial));

        // Each write lands at its place in the list, later ones over earlier
        // ones, passes between them or not; the upload before the submit
        // comes first.
        const std::vector<std::byte> first = pattern(16, 12);
        const std::vector<std::byte> second = pattern(16, 13);
        const std::vector<std::byte> third = pattern(4, 14);
        CommandList frame = device.beginFrame();
        frame.updateBuffer(buffer, 0, first);
        REQUIRE(frame.beginPass(clearPass(target, 0, ClearColor{})));
        REQUIRE(frame.endPass());
        frame.updateBuffer(buffer, 8, second);
        REQUIRE(frame.beginPass(clearPass(target, 0, ClearColor{})));
        REQUIRE(frame.endPass());
        frame.updateBuffer(buffer, 0, third);
        REQUIRE(device.submit(frame));
        std::vector<std::byte> expected = initial;
        std::copy(first.begin(), first.end(), expected.begin());
        std::copy(second.begin(), second.end(), expected.begin() + 8);
        std::copy(third.begin(), third.end(), expected.begin());
        CHECK(device.readBuffer(buffer, 0, 64) == expected);
        noWarning(sink);

        // An upload after the submit replaces what the list wrote.
        const std::vector<std::byte> later = pattern(8, 15);
        REQUIRE(device.uploadBuffer(buffer, 0, later));
        std::copy(later.begin(), later.end(), expected.begin());
        CHECK(device.readBuffer(buffer, 0, 64) == expected);
        noWarning(sink);

        // Refused while recording: inside a pass, no bytes, after submit.
        CommandList refused = device.beginFrame();
        REQUIRE(refused.beginPass(clearPass(target, 0, ClearColor{})));
        refused.updateBuffer(buffer, 0, first);
        oneWarning(sink);
        CHECK(refused.commands().size() == 1);
        REQUIRE(refused.endPass());
        refused.updateBuffer(buffer, 0, {});
        oneWarning(sink);
        CHECK(refused.commands().size() == 2);
        REQUIRE(device.submit(refused));
        noWarning(sink);
        refused.updateBuffer(buffer, 0, first);
        oneWarning(sink);

        // Dropped at submit: past the end and a stale buffer, one warning
        // each, nothing written, the rest of the list executed.
        const BufferHandle stale = device.createBuffer(BufferDesc{ 64, BufferUsage::Vertex });
        device.destroyBuffer(stale);
        const std::vector<std::byte> last = pattern(4, 16);
        CommandList bad = device.beginFrame();
        bad.updateBuffer(buffer, 60, pattern(8, 17));
        bad.updateBuffer(stale, 0, pattern(8, 18));
        bad.updateBuffer(buffer, 60, last);
        CHECK(device.submit(bad));
        REQUIRE(sink.records().size() == 2);
        CHECK(sink.records()[0].level == Level::Warning);
        CHECK(sink.records()[1].level == Level::Warning);
        sink.clear();
        std::copy(last.begin(), last.end(), expected.begin() + 60);
        CHECK(device.readBuffer(buffer, 0, 64) == expected);
        noWarning(sink);

        device.destroyBuffer(buffer);
        device.destroyTexture(target);
        noWarning(sink);
    });
}
