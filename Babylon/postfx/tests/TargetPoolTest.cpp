// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/postfx/TargetPool.h>

#include <babylon/render/Device.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include <doctest.h>

#include <cstddef>

namespace
{
    using namespace babylon::postfx;
    using namespace babylon::render;

    TEST_CASE("The target pool hands out distinct targets in one frame")
    {
        NullDevice device;
        TargetPool pool(device);

        const TextureHandle first  = pool.acquire(16, 16, TextureFormat::Rgba8);
        const TextureHandle second = pool.acquire(16, 16, TextureFormat::Rgba8);
        CHECK_FALSE(first.isNull());
        CHECK_FALSE(second.isNull());
        CHECK(first != second);
        CHECK(pool.textureCount() == 2);
    }

    TEST_CASE("The target pool reuses an idle target after endFrame")
    {
        NullDevice device;
        TargetPool pool(device);

        const TextureHandle first = pool.acquire(16, 16, TextureFormat::Rgba8);
        REQUIRE_FALSE(first.isNull());
        pool.endFrame();

        const TextureHandle second = pool.acquire(16, 16, TextureFormat::Rgba8);
        CHECK(second == first);
        CHECK(pool.textureCount() == 1);
    }

    TEST_CASE("The target pool destroys a target unused for a whole frame")
    {
        NullDevice device;
        TargetPool pool(device);

        REQUIRE_FALSE(pool.acquire(16, 16, TextureFormat::Rgba8).isNull());
        pool.endFrame();
        CHECK(pool.textureCount() == 1);

        // No acquire during this frame: the next endFrame() frees the target.
        pool.endFrame();
        CHECK(pool.textureCount() == 0);
    }

    TEST_CASE("The target pool releaseHeld returns held targets for reuse without destroying them")
    {
        NullDevice device;
        TargetPool pool(device);

        const TextureHandle first  = pool.acquire(16, 16, TextureFormat::Rgba8);
        const TextureHandle second = pool.acquire(16, 16, TextureFormat::Rgba8);
        REQUIRE_FALSE(first.isNull());
        REQUIRE_FALSE(second.isNull());
        CHECK(first != second);

        pool.releaseHeld();
        CHECK(pool.textureCount() == 2);

        const TextureHandle reusedFirst  = pool.acquire(16, 16, TextureFormat::Rgba8);
        const TextureHandle reusedSecond = pool.acquire(16, 16, TextureFormat::Rgba8);
        CHECK(reusedFirst == first);
        CHECK(reusedSecond == second);
        CHECK(pool.textureCount() == 2);
    }

    TEST_CASE("The target pool still destroys a target unused for a whole frame after releaseHeld")
    {
        NullDevice device;
        TargetPool pool(device);

        REQUIRE_FALSE(pool.acquire(16, 16, TextureFormat::Rgba8).isNull());
        pool.endFrame();
        CHECK(pool.textureCount() == 1);

        // No acquire during this frame, even with releaseHeld calls in between: endFrame frees it.
        pool.releaseHeld();
        pool.releaseHeld();
        CHECK(pool.textureCount() == 1);
        pool.endFrame();
        CHECK(pool.textureCount() == 0);
    }

    TEST_CASE("The target pool frees a capture-only target after captures stop")
    {
        NullDevice device;
        TargetPool pool(device);

        const TextureHandle target = pool.acquire(16, 16, TextureFormat::Rgba8);
        REQUIRE_FALSE(target.isNull());
        pool.endFrame();

        // An extra present acquires and releases it; once captures stop, the next endFrame frees it.
        CHECK(pool.acquire(16, 16, TextureFormat::Rgba8) == target);
        pool.releaseHeld();
        pool.endFrame();
        CHECK(pool.textureCount() == 0);
    }

    TEST_CASE("The target pool refuses bad sizes and depth formats")
    {
        babylon::log::CaptureSink sink;
        NullDevice device;
        TargetPool pool(device);

        CHECK(pool.acquire(0, 16, TextureFormat::Rgba8).isNull());
        CHECK(pool.acquire(16, 0, TextureFormat::Rgba8).isNull());
        CHECK(pool.acquire(16, 16, TextureFormat::D24S8).isNull());
        CHECK(pool.acquire(16, 16, TextureFormat::D32F).isNull());
        CHECK(pool.textureCount() == 0);
        CHECK(sink.records().size() == 4);
    }

    TEST_CASE("The target pool releaseAll empties it and stays usable")
    {
        NullDevice device;
        TargetPool pool(device);

        REQUIRE_FALSE(pool.acquire(16, 16, TextureFormat::Rgba8).isNull());
        REQUIRE_FALSE(pool.acquire(8, 8, TextureFormat::Rgba16F).isNull());
        CHECK(pool.textureCount() == 2);

        pool.releaseAll();
        CHECK(pool.textureCount() == 0);

        const TextureHandle fresh = pool.acquire(16, 16, TextureFormat::Rgba8);
        CHECK_FALSE(fresh.isNull());
        CHECK(pool.textureCount() == 1);
    }

    TEST_CASE("The target pool keeps a target out of circulation until unkeep")
    {
        NullDevice device;
        TargetPool pool(device);

        const TextureHandle kept = pool.acquire(16, 16, TextureFormat::Rgba8);
        REQUIRE(pool.keep(kept));
        CHECK(pool.keep(kept));
        for ( int index = 0; index < 3; ++index )
        {
            pool.endFrame();
            CHECK(pool.textureCount() == 1);
        }
        pool.releaseHeld();
        const TextureHandle other = pool.acquire(16, 16, TextureFormat::Rgba8);
        CHECK(other != kept);

        // Unkept and unused, it goes like any other; an unkept one can be handed out again.
        pool.unkeep(kept);
        CHECK(pool.acquire(16, 16, TextureFormat::Rgba8) == kept);
        pool.endFrame();
        CHECK(pool.textureCount() == 2);
        pool.endFrame();
        CHECK(pool.textureCount() == 0);
    }

    TEST_CASE("The target pool frees an unkept target at the next endFrame unless it was touched")
    {
        NullDevice device;
        TargetPool pool(device);

        const TextureHandle kept = pool.acquire(16, 16, TextureFormat::Rgba8);
        REQUIRE(pool.keep(kept));
        pool.endFrame();

        std::size_t expected = 0;
        SUBCASE("untouched") {}
        SUBCASE("touched")
        {
            pool.touch(kept);
            expected = 1;
        }
        pool.unkeep(kept);
        pool.endFrame();
        CHECK(pool.textureCount() == expected);
        pool.endFrame();
        CHECK(pool.textureCount() == 0);
    }

    TEST_CASE("The target pool only keeps its own targets")
    {
        babylon::log::CaptureSink sink;
        NullDevice device;
        TargetPool pool(device);
        const TextureHandle foreign = device.createTexture(TextureDesc{ 16, 16, 1,
            TextureFormat::Rgba8, TextureUsage::Sampled });

        CHECK_FALSE(pool.keep(foreign));
        CHECK(sink.records().size() == 1);
        CHECK_FALSE(pool.keep({}));
        CHECK(sink.records().size() == 2);
        pool.unkeep(foreign);
        pool.touch(foreign);
        CHECK(sink.records().size() == 2);
    }

    TEST_CASE("The target pool releaseAfter returns later targets and counts them as used")
    {
        NullDevice device;
        TargetPool pool(device);

        const TextureHandle early = pool.acquire(16, 16, TextureFormat::Rgba8);
        const TargetPool::Checkpoint checkpoint = pool.checkpoint();
        const TextureHandle late = pool.acquire(16, 16, TextureFormat::Rgba8);
        pool.releaseAfter(checkpoint);

        // Only the later target is free again.
        CHECK(pool.acquire(16, 16, TextureFormat::Rgba8) == late);
        pool.releaseAfter(checkpoint);
        pool.endFrame();
        CHECK(pool.textureCount() == 2);

        // The point 0 returns everything.
        CHECK(pool.acquire(16, 16, TextureFormat::Rgba8) == early);
        pool.releaseAfter(0);
        CHECK(pool.acquire(16, 16, TextureFormat::Rgba8) == early);
        pool.endFrame();
        CHECK(pool.textureCount() == 1);
    }

    TEST_CASE("The target pool is silent on a lost device")
    {
        babylon::log::CaptureSink sink;
        NullDevice device;
        TargetPool pool(device);
        device.loseAt(DriverCall::CreateTexture);

        // Only the device's own line about the loss is logged.
        CHECK(pool.acquire(16, 16, TextureFormat::Rgba8).isNull());
        REQUIRE(device.isLost());
        const std::size_t numRecords = sink.records().size();
        CHECK(pool.acquire(16, 16, TextureFormat::Rgba8).isNull());
        CHECK(sink.records().size() == numRecords);
    }
}
