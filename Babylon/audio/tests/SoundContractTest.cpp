// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract for sounds: handles, copies and descs.

#include <babylon/audio/Device.h>
#include <babylon/audio/Handle.h>
#include <babylon/audio/Sound.h>

#include <babylon/log/CaptureSink.h>

#include "AudioContractHelpers.h"
#include "TestHelpers.h"

#include <doctest.h>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace
{
    using namespace babylon::audio;
    using namespace babylon::audio::test::contract;
    using babylon::log::CaptureSink;
}

TEST_CASE("Sounds are immutable copies and stale handles are refused")
{
    forEachDevice([](Device& device, const DeviceUnderTest&)
    {
        CaptureSink sink;
        const std::vector<std::byte> data = babylon::audio::test::silence(64,
            SampleFormat::Signed16, 2);
        const SoundDesc desc = babylon::audio::test::descOf(data, 44100, SampleFormat::Signed16, 2);
        const SoundHandle sound = device.createSound(desc);
        REQUIRE_FALSE(sound.isNull());
        babylon::audio::test::noWarning(sink);
        const std::optional<SoundInfo> info = device.soundInfo(sound);
        REQUIRE(info.has_value());
        CHECK(*info == SoundInfo{ SampleFormat::Signed16, 44100, 2, 64 });
        babylon::audio::test::noWarning(sink);

        const SoundHandle other = device.createSound(desc);
        REQUIRE_FALSE(other.isNull());
        CHECK(other != sound);
        babylon::audio::test::noWarning(sink);

        device.destroySound(sound);
        babylon::audio::test::noWarning(sink);
        device.destroySound(sound);
        babylon::audio::test::oneWarning(sink);
        CHECK_FALSE(device.soundInfo(sound).has_value());
        babylon::audio::test::oneWarning(sink);

        device.destroySound(SoundHandle{});
        babylon::audio::test::noWarning(sink);
        CHECK_FALSE(device.soundInfo(SoundHandle{}).has_value());
        babylon::audio::test::oneWarning(sink);

        const SoundHandle third = device.createSound(desc);
        CHECK_FALSE(third.isNull());
        CHECK(third != sound);
        CHECK(device.soundInfo(third).has_value());
        babylon::audio::test::noWarning(sink);
        device.destroySound(other);
        device.destroySound(third);
        babylon::audio::test::noWarning(sink);
    });
}

TEST_CASE("Invalid sound descs are refused with one warning each")
{
    forEachDevice([](Device& device, const DeviceUnderTest&)
    {
        CaptureSink sink;
        const std::vector<std::byte> data = babylon::audio::test::silence(16,
            SampleFormat::Signed16, 1);
        std::vector<std::byte> odd = data;
        odd.push_back(std::byte{ 0 });
        const SoundDesc invalid[] = {
            { static_cast<SampleFormat>(99), 48000, 1, std::span<const std::byte>{ data } },
            { SampleFormat::Signed16, 0, 1, std::span<const std::byte>{ data } },
            { SampleFormat::Signed16, kMaxSampleRate + 1, 1,
                std::span<const std::byte>{ data } },
            { SampleFormat::Signed16, 48000, 0, std::span<const std::byte>{ data } },
            { SampleFormat::Signed16, 48000, 3, std::span<const std::byte>{ data } },
            { SampleFormat::Signed16, 48000, 1, std::span<const std::byte>{} },
            { SampleFormat::Signed16, 48000, 1, std::span<const std::byte>{ odd } },
            { SampleFormat::Unsigned8, 48000, 2, std::span<const std::byte>{ odd } },
        };
        for ( const SoundDesc& desc : invalid )
        {
            CHECK(device.createSound(desc).isNull());
            babylon::audio::test::oneWarning(sink);
        }

        // The bounds themselves are accepted.
        const std::vector<std::byte> boundary = babylon::audio::test::silence(1,
            SampleFormat::Unsigned8, 2);
        const SoundHandle lowest = device.createSound(SoundDesc{ SampleFormat::Unsigned8, 1, 2,
            std::span<const std::byte>{ boundary } });
        const SoundHandle highest = device.createSound(SoundDesc{ SampleFormat::Signed16,
            kMaxSampleRate, 1, std::span<const std::byte>{ data } });
        CHECK_FALSE(lowest.isNull());
        CHECK_FALSE(highest.isNull());
        babylon::audio::test::noWarning(sink);
        device.destroySound(lowest);
        device.destroySound(highest);
    });
}
