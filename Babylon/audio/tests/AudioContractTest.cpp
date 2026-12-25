// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract: what a device reports, and opening, closing and
// reopening its output. The contracts of sounds, voices and streams have
// their own files.

#include <babylon/audio/Device.h>
#include <babylon/audio/Handle.h>
#include <babylon/audio/Sound.h>

#include <babylon/log/CaptureSink.h>

#include "AudioContractHelpers.h"
#include "TestHelpers.h"

#include <doctest.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

namespace
{
    using namespace babylon::audio;
    using namespace babylon::audio::test::contract;
    using babylon::log::CaptureSink;
    using namespace std::chrono_literals;
}

TEST_CASE("An audio device reports its backend and output devices")
{
    forEachDevice([](Device& device, const DeviceUnderTest&)
    {
        const DeviceInfo& info = device.info();
        CHECK_FALSE(info.backend.empty());
        for ( const OutputDevice& output : device.listOutputDevices() )
        {
            CHECK_FALSE(output.id.empty());
            CHECK_FALSE(output.name.empty());
        }
    });
}

TEST_CASE("Open and close control the output and keep the device usable")
{
    forEachDevice([](Device& device, const DeviceUnderTest&)
    {
        CaptureSink sink;
        if ( !openDefault(device, sink) )
        {
            return;
        }
        CHECK(device.isOpen());
        device.close();
        babylon::audio::test::noWarning(sink);
        CHECK_FALSE(device.isOpen());
        device.close();
        babylon::audio::test::noWarning(sink);
        CHECK(device.open());
        babylon::audio::test::noWarning(sink);
        CHECK(device.isOpen());
    });
}

TEST_CASE("Opening an unknown output is refused and leaves no output open")
{
    forEachDevice([](Device& device, const DeviceUnderTest&)
    {
        CaptureSink sink;
        if ( !openDefault(device, sink) )
        {
            return;
        }
        CHECK_FALSE(device.open("no such output"));
        babylon::audio::test::oneWarning(sink);
        CHECK_FALSE(device.isOpen());
    });
}

TEST_CASE("Closing and reopening keeps every handle and setting")
{
    forEachDevice([](Device& device, const DeviceUnderTest& harness)
    {
        CaptureSink sink;
        if ( !openDefault(device, sink) )
        {
            return;
        }

        const std::vector<std::byte> data = babylon::audio::test::silence(1000,
            SampleFormat::Signed16, 1);
        const SoundHandle sound = device.createSound(babylon::audio::test::descOf(data, 48000));
        REQUIRE_FALSE(sound.isNull());
        const VoiceHandle voice = device.createVoice(sound);
        REQUIRE_FALSE(voice.isNull());
        CHECK(device.setMasterGain(0.25f));
        CHECK(device.setVoiceGain(voice, 0.5f));
        CHECK(device.setVoicePan(voice, -0.5f));
        CHECK(device.setVoicePitch(voice, 1.0f));
        CHECK(device.play(voice, true));
        babylon::audio::test::noWarning(sink);
        if ( harness.advance )
        {
            harness.advance(100);
        }
        const std::uint64_t position = babylon::audio::test::positionOf(device, voice);
        if ( harness.advance )
        {
            CHECK(position == 100);
        }

        device.close();
        babylon::audio::test::noWarning(sink);
        CHECK_FALSE(device.isOpen());
        CHECK(device.masterGain() == 0.25f);
        CHECK(device.soundInfo(sound).has_value());
        CHECK(device.isPlaying(voice));
        if ( harness.advance )
        {
            CHECK(babylon::audio::test::positionOf(device, voice) == position);
        }
        else
        {
            // Without a controllable clock the audio thread may have mixed
            // more frames between the read above and close(), so the value
            // is not predictable. What close() promises is that the position
            // stops moving while closed: read it after close and check it is
            // unchanged across a real wait.
            const std::uint64_t frozen = babylon::audio::test::positionOf(device, voice);
            std::this_thread::sleep_for(50ms);
            CHECK(babylon::audio::test::positionOf(device, voice) == frozen);
        }
        babylon::audio::test::noWarning(sink);

        if ( harness.advance )
        {
            harness.advance(1000);
            CHECK(babylon::audio::test::positionOf(device, voice) == position);
            babylon::audio::test::noWarning(sink);
        }

        CHECK(device.open());
        babylon::audio::test::noWarning(sink);
        CHECK(device.isOpen());
        if ( harness.advance )
        {
            harness.advance(10);
            CHECK(babylon::audio::test::positionOf(device, voice) == position + 10);
            babylon::audio::test::noWarning(sink);
        }

        // A failed open of another id closes the output and keeps handles.
        CHECK_FALSE(device.open("nope"));
        babylon::audio::test::oneWarning(sink);
        CHECK_FALSE(device.isOpen());
        CHECK(device.soundInfo(sound).has_value());
        babylon::audio::test::noWarning(sink);
        CHECK(device.isPlaying(voice));
        babylon::audio::test::noWarning(sink);
        CHECK(device.open());
        babylon::audio::test::noWarning(sink);

        device.destroyVoice(voice);
        device.destroySound(sound);
        babylon::audio::test::noWarning(sink);
    });
}
