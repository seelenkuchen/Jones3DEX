// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract for streams: formats, pushes, the queue cap and state.

#include <babylon/audio/Device.h>
#include <babylon/audio/Handle.h>
#include <babylon/audio/Sound.h>
#include <babylon/audio/Stream.h>

#include <babylon/log/CaptureSink.h>

#include "AudioContractHelpers.h"
#include "TestHelpers.h"

#include <doctest.h>

#include <cstddef>
#include <vector>

namespace
{
    using namespace babylon::audio;
    using namespace babylon::audio::test::contract;
    using babylon::log::CaptureSink;
}

TEST_CASE("Invalid stream formats are refused with one warning each")
{
    forEachDevice([](Device& device, const DeviceUnderTest&)
    {
        CaptureSink sink;
        const StreamFormat invalid[] = {
            { static_cast<SampleFormat>(99), 48000, 1 },
            { SampleFormat::Signed16, 0, 1 },
            { SampleFormat::Signed16, kMaxSampleRate + 1, 1 },
            { SampleFormat::Signed16, 48000, 0 },
            { SampleFormat::Signed16, 48000, 3 },
        };
        for ( const StreamFormat& format : invalid )
        {
            CHECK(device.createStreamVoice(format).isNull());
            babylon::audio::test::oneWarning(sink);
        }

        const VoiceHandle lowest = device.createStreamVoice(StreamFormat{ SampleFormat::Unsigned8,
            1, 1 });
        const VoiceHandle highest = device.createStreamVoice(StreamFormat{ SampleFormat::Signed16,
            kMaxSampleRate, 2 });
        CHECK_FALSE(lowest.isNull());
        CHECK_FALSE(highest.isNull());
        babylon::audio::test::noWarning(sink);
        device.destroyVoice(lowest);
        device.destroyVoice(highest);
    });
}

TEST_CASE("Stream pushes, the queue cap and the reported state follow the contract")
{
    forEachDevice([](Device& device, const DeviceUnderTest& harness)
    {
        CaptureSink sink;
        const VoiceHandle stream = device.createStreamVoice(StreamFormat{ SampleFormat::Signed16,
            48000, 1 });
        REQUIRE_FALSE(stream.isNull());
        babylon::audio::test::noWarning(sink);

        CHECK(babylon::audio::test::streamStateOf(device, stream) == StreamState{ 0, 0 });
        babylon::audio::test::noWarning(sink);

        const std::vector<std::byte> block = babylon::audio::test::silence(100,
            SampleFormat::Signed16, 1);
        CHECK(device.pushStream(stream, block));
        babylon::audio::test::noWarning(sink);
        CHECK(babylon::audio::test::streamStateOf(device, stream) == StreamState{ 100, 0 });
        babylon::audio::test::noWarning(sink);

        CHECK(device.pushStream(stream, {}));
        babylon::audio::test::noWarning(sink);
        CHECK(babylon::audio::test::streamStateOf(device, stream).queuedFrames == 100);

        std::vector<std::byte> odd = block;
        odd.pop_back();
        CHECK_FALSE(device.pushStream(stream, odd));
        babylon::audio::test::oneWarning(sink);
        CHECK(babylon::audio::test::streamStateOf(device, stream).queuedFrames == 100);

        // A sound voice is not a stream.
        const std::vector<std::byte> soundData = babylon::audio::test::silence(10,
            SampleFormat::Signed16, 1);
        const SoundHandle sound = device.createSound(babylon::audio::test::descOf(soundData, 48000));
        const VoiceHandle soundVoice = device.createVoice(sound);
        REQUIRE_FALSE(soundVoice.isNull());
        CHECK_FALSE(device.pushStream(soundVoice, block));
        babylon::audio::test::oneWarning(sink);
        CHECK_FALSE(device.streamState(soundVoice).has_value());
        babylon::audio::test::oneWarning(sink);

        // Fill to the cap and refuse one frame more, without changing it.
        const std::vector<std::byte> fill = babylon::audio::test::silence(
            static_cast<std::size_t>(kMaxQueuedStreamFrames) - 100, SampleFormat::Signed16, 1);
        CHECK(device.pushStream(stream, fill));
        babylon::audio::test::noWarning(sink);
        CHECK(babylon::audio::test::streamStateOf(device, stream).queuedFrames
            == kMaxQueuedStreamFrames);
        const std::vector<std::byte> one = babylon::audio::test::silence(1,
            SampleFormat::Signed16, 1);
        CHECK_FALSE(device.pushStream(stream, one));
        babylon::audio::test::oneWarning(sink);
        CHECK(babylon::audio::test::streamStateOf(device, stream).queuedFrames
            == kMaxQueuedStreamFrames);

        // Time-dependent part: play resets the queue, then push and consume.
        if ( harness.advance && openDefault(device, sink) )
        {
            CHECK(device.play(stream));
            babylon::audio::test::noWarning(sink);
            CHECK(babylon::audio::test::streamStateOf(device, stream) == StreamState{ 0, 0 });
            babylon::audio::test::noWarning(sink);

            CHECK(device.pushStream(stream, block));
            babylon::audio::test::noWarning(sink);
            harness.advance(60);
            CHECK(babylon::audio::test::streamStateOf(device, stream) == StreamState{ 40, 60 });
            CHECK(babylon::audio::test::positionOf(device, stream) == 60);
            babylon::audio::test::noWarning(sink);

            // Advancing past the queue is an underrun: silence, no position
            // movement, still playing.
            harness.advance(100);
            CHECK(babylon::audio::test::streamStateOf(device, stream) == StreamState{ 0, 100 });
            CHECK(device.isPlaying(stream));
            babylon::audio::test::noWarning(sink);
            harness.advance(100);
            CHECK(babylon::audio::test::streamStateOf(device, stream).playedFrames == 100);
            babylon::audio::test::noWarning(sink);

            // New data resumes consumption.
            CHECK(device.pushStream(stream, block));
            babylon::audio::test::noWarning(sink);
            harness.advance(10);
            CHECK(babylon::audio::test::streamStateOf(device, stream) == StreamState{ 90, 110 });
            babylon::audio::test::noWarning(sink);
        }

        device.destroyVoice(soundVoice);
        device.destroyVoice(stream);
        device.destroySound(sound);
        babylon::audio::test::noWarning(sink);
    });
}
