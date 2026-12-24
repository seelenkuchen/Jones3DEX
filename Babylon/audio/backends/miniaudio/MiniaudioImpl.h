// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the miniaudio backend: the device's state, its sounds and its
// voices, shared by the files that implement it. This header is not part of
// the module's public interface; that is babylon/audio/MiniaudioDevice.h.

#pragma once

#include "../../src/HandlePool.h"

#include <babylon/audio/Device.h>
#include <babylon/audio/Handle.h>
#include <babylon/audio/MiniaudioDevice.h>
#include <babylon/audio/Sound.h>
#include <babylon/audio/Spatial.h>
#include <babylon/audio/Stream.h>

#include <miniaudio.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <vector>

namespace babylon::audio
{
namespace miniaudio
{

    // The output format this backend requests from miniaudio: the mixer
    // produces float32 stereo at exactly this rate and lets the device
    // adapt to the hardware.
    constexpr std::uint32_t kOutputChannels = 2;
    constexpr std::uint32_t kOutputSampleRate = 48000;

    struct MiniaSound
    {
        SoundInfo info;
        // Decoded to float once at create time: one sample per channel,
        // interleaved frame by frame.
        std::vector<float> pcm;
    };

    struct MiniaVoice
    {
        bool isStream = false;
        std::shared_ptr<MiniaSound> sound;
        StreamFormat stream;

        bool started = false;
        bool paused = false;
        bool loop = false;
        bool finished = false;
        bool spatial = false;

        // Source frames consumed since the current play() began, and the
        // read cursor: for a sound the absolute source frames since play(),
        // for a stream the frames since the front of the still queued
        // bytes. position reports the whole frames consumed; the fraction
        // carries into the next block, except when a sound ends or a stream
        // underruns, where it is dropped.
        std::uint64_t position = 0;
        double cur = 0.0;

        float gain = 1.0f;
        float pan = 0.0f;
        float pitch = 1.0f;

        Vector3 position3d;
        Vector3 velocity;
        float minDistance = 1.0f;
        float maxDistance = 10000.0f;
        float rolloff = 1.0f;

        std::uint64_t queuedFrames = 0;
        std::vector<std::byte> queuedBytes;
        std::size_t readOffset = 0;
    };

    float sampleFromBytes(const std::byte* p, SampleFormat format);

}

    using namespace miniaudio;

    struct MiniaudioDevice::Impl
    {
        explicit Impl(const MiniaudioOptions& options);

        ~Impl();

        DeviceInfo info{ "miniaudio" };

        mutable std::mutex mutex;

        ma_context context{};
        ma_context_config contextConfig{};
        bool contextOk = false;
        bool nullBackend = false;

        ma_device device{};
        bool deviceUp = false; // only the caller's thread touches this
        bool open = false;     // the Device contract's state
        bool mixing = false;   // the data callback may consume frames
        bool closing = false;  // a teardown of our own; ignore notifications
        bool lossPending = false;

        std::uint32_t outputRate = kOutputSampleRate;

        std::deque<DeviceEvent> events;
        float masterGain = 1.0f;
        Listener listener;
        float distanceFactor = 1.0f;
        float dopplerFactor = 1.0f;
        HandlePool<SoundTag, std::shared_ptr<MiniaSound>> sounds;
        HandlePool<VoiceTag, MiniaVoice> voices;

        // miniaudio playback enumeration without logging, in contract order.
        // Returns false when the backend cannot enumerate.
        bool enumerate(std::vector<OutputDevice>& entries, std::vector<ma_device_id>& ids);

        // The data callback's whole job: take the lock, mix, account for the
        // consumed frames, release. Never logs.
        void mix(float* output, std::uint32_t frames);

        static void onData(ma_device* pDevice, void* pOutput, const void* /*pInput*/,
            ma_uint32 frameCount);

        // Runs on a miniaudio thread. Queue the loss for the caller's
        // pollEvent(); the device is never torn down from here.
        static void onNotification(const ma_device_notification* pNotify);

        void mixVoice(MiniaVoice& voice, float* output, std::uint32_t frames);

        float dopplerPitch(const MiniaVoice& voice, float pitchMul) const;

        void mixSound(MiniaVoice& voice, float* output, std::uint32_t frames, double step,
            float weightLeft, float weightRight) const;

        void mixStream(MiniaVoice& voice, float* output, std::uint32_t frames, double step,
            float weightLeft, float weightRight) const;
    };

}
