// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The mixer of the miniaudio device: what the audio thread runs for each block.

#include "MiniaudioImpl.h"

#include <babylon/audio/Device.h>
#include <babylon/audio/Sound.h>
#include <babylon/audio/Spatial.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <mutex>

namespace babylon::audio
{
namespace miniaudio
{

    float sampleFromBytes(const std::byte* p, SampleFormat format)
    {
        if ( format == SampleFormat::Unsigned8 )
        {
            return (static_cast<float>(static_cast<unsigned char>(*p)) - 128.0f) / 128.0f;
        }
        const unsigned lo = static_cast<unsigned char>(p[0]);
        const unsigned hi = static_cast<unsigned char>(p[1]);
        int value = static_cast<int>(lo | (hi << 8U)); // little-endian Signed16
        if ( value >= 0x8000 )
        {
            value -= 0x10000;
        }
        return static_cast<float>(value) / 32768.0f;
    }

}

namespace
{

    // Speed of sound in caller units per second used by the approximate
    // doppler model, with distances treated as meters through the global
    // distance factor (see MiniaudioDevice.h).
    constexpr float kSpeedOfSound = 343.0f;

    constexpr float kPi = 3.14159265358979f;

    float dot(const Vector3& a, const Vector3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    Vector3 cross(const Vector3& a, const Vector3& b)
    {
        return Vector3{ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x };
    }

    float length(const Vector3& value)
    {
        return std::sqrt(dot(value, value));
    }

    Vector3 normalized(const Vector3& value)
    {
        const float size = length(value);
        if ( size <= 0.0f )
        {
            return Vector3{};
        }
        return Vector3{ value.x / size, value.y / size, value.z / size };
    }

    // The listener's right, as Spatial.h fixes it: cross(up, forward),
    // normalized, so with forward +z and up +y it is +x.
    Vector3 listenerRight(const Listener& listener)
    {
        return normalized(cross(normalized(listener.up), normalized(listener.forward)));
    }

    // One output frame of linearly interpolated sound samples. The caller
    // clamps the neighbor index so reads stay inside the data.
    void readLerp(const MiniaSound& sound, std::uint64_t frame, std::uint64_t next,
        float fraction, float& left, float& right)
    {
        const std::uint32_t channels = sound.info.channels;
        const float* p0 = sound.pcm.data() + frame * channels;
        const float* p1 = sound.pcm.data() + next * channels;
        left = p0[0] + fraction * (p1[0] - p0[0]);
        right = channels == 2 ? p0[1] + fraction * (p1[1] - p0[1]) : left;
    }

    void readLerpBytes(const std::byte* base, std::uint32_t frameBytes,
        std::uint32_t sampleBytes, std::uint32_t channels, SampleFormat format,
        std::uint64_t frame, std::uint64_t next, float fraction, float& left, float& right)
    {
        const std::byte* p0 = base + static_cast<std::size_t>(frame) * frameBytes;
        const std::byte* p1 = base + static_cast<std::size_t>(next) * frameBytes;
        const float first0 = sampleFromBytes(p0, format);
        const float first1 = sampleFromBytes(p1, format);
        left = first0 + fraction * (first1 - first0);
        if ( channels == 2 )
        {
            const float second0 = sampleFromBytes(p0 + sampleBytes, format);
            const float second1 = sampleFromBytes(p1 + sampleBytes, format);
            right = second0 + fraction * (second1 - second0);
        }
        else
        {
            right = left;
        }
    }

}

    void MiniaudioDevice::Impl::mix(float* output, std::uint32_t frames)
    {
        std::fill_n(output, static_cast<std::size_t>(frames) * kOutputChannels, 0.0f);
        std::lock_guard lock{ mutex };
        if ( !mixing )
        {
            return;
        }
        voices.forEach([this, output, frames](MiniaVoice& voice)
        {
            if ( voice.started && !voice.paused && !voice.finished )
            {
                mixVoice(voice, output, frames);
            }
        });
    }

    void MiniaudioDevice::Impl::mixVoice(MiniaVoice& voice, float* output, std::uint32_t frames)
    {
        float gain = voice.gain;
        float pan = voice.pan;
        if ( voice.spatial )
        {
            const Vector3 relative{ voice.position3d.x - listener.position.x,
                voice.position3d.y - listener.position.y,
                voice.position3d.z - listener.position.z };
            const float size = length(relative);
            const float distance = size * distanceFactor;
            float attenuation = 1.0f;
            if ( distance > voice.minDistance )
            {
                const float range = voice.maxDistance - voice.minDistance;
                const float amount = (distance - voice.minDistance) / range;
                attenuation = std::isfinite(amount)
                    ? std::clamp(1.0f - voice.rolloff * amount, 0.0f, 1.0f)
                    : (voice.rolloff == 0.0f ? 1.0f : 0.0f);
            }
            gain *= attenuation;
            pan = size > 0.0f
                ? std::clamp(dot(relative, listenerRight(listener)) / size, -1.0f, 1.0f)
                : 0.0f;
        }
        gain *= masterGain;
        if ( !(gain > 0.0f) || !std::isfinite(gain) )
        {
            return;
        }

        // Equal-power pan for mono sources, balance law for stereo ones.
        const bool monoSource = voice.isStream ? voice.stream.channels == 1
                                               : voice.sound->info.channels == 1;
        float weightLeft = gain;
        float weightRight = gain;
        if ( monoSource )
        {
            const float t = (pan + 1.0f) * 0.5f;
            weightLeft = gain * std::cos(t * 0.5f * kPi);
            weightRight = gain * std::sin(t * 0.5f * kPi);
        }
        else if ( pan > 0.0f )
        {
            weightLeft = pan >= 1.0f ? 0.0f : gain * std::cos(pan * 0.5f * kPi);
        }
        else if ( pan < 0.0f )
        {
            weightRight = pan <= -1.0f ? 0.0f : gain * std::cos(-pan * 0.5f * kPi);
        }

        const std::uint32_t sampleRate = voice.isStream ? voice.stream.sampleRate
                                                        : voice.sound->info.sampleRate;
        float pitchMul = voice.pitch;
        if ( voice.spatial && dopplerFactor > 0.0f )
        {
            pitchMul = dopplerPitch(voice, pitchMul);
        }
        if ( !std::isfinite(pitchMul) || pitchMul < kMinPitch || pitchMul > kMaxPitch )
        {
            return;
        }
        const double step = double(sampleRate) * double(pitchMul) / double(outputRate);
        if ( !(step > 0.0) || !std::isfinite(step) )
        {
            return;
        }
        if ( !std::isfinite(voice.cur) )
        {
            voice.cur = 0.0;
        }

        if ( voice.isStream )
        {
            mixStream(voice, output, frames, step, weightLeft, weightRight);
        }
        else
        {
            mixSound(voice, output, frames, step, weightLeft, weightRight);
        }
    }

    float MiniaudioDevice::Impl::dopplerPitch(const MiniaVoice& voice, float pitchMul) const
    {
        const Vector3 relative{ voice.position3d.x - listener.position.x,
            voice.position3d.y - listener.position.y,
            voice.position3d.z - listener.position.z };
        const float size = length(relative);
        if ( size <= 0.0f )
        {
            return pitchMul;
        }
        const Vector3 dir{ relative.x / size, relative.y / size, relative.z / size };
        const Vector3 lv{ listener.velocity.x * distanceFactor,
            listener.velocity.y * distanceFactor, listener.velocity.z * distanceFactor };
        const Vector3 sv{ voice.velocity.x * distanceFactor,
            voice.velocity.y * distanceFactor, voice.velocity.z * distanceFactor };
        if ( dot(lv, lv) <= 0.0f && dot(sv, sv) <= 0.0f )
        {
            return pitchMul;
        }
        // The listener moving toward the voice (num > c) and the voice
        // moving toward the listener (den < c) both raise the pitch:
        // f' = f * (c + vL) / (c - vS). dir points from the listener to
        // the voice, so the voice approaching is dot(sv, dir) < 0.
        const float num = kSpeedOfSound + dot(lv, dir);
        const float den = kSpeedOfSound + dot(sv, dir);
        if ( !std::isfinite(num) || !std::isfinite(den) || num <= 0.0f || den <= 0.0f )
        {
            return pitchMul;
        }
        const float shift = 1.0f + (num / den - 1.0f) * dopplerFactor;
        return std::clamp(pitchMul * shift, kMinPitch, kMaxPitch);
    }

    void MiniaudioDevice::Impl::mixSound(MiniaVoice& voice, float* output,
        std::uint32_t frames, double step, float weightLeft, float weightRight) const
    {
        const MiniaSound& sound = *voice.sound;
        const std::uint64_t count = sound.info.frameCount;
        std::uint32_t i = 0;
        double& cur = voice.cur; // absolute source frames since play()
        if ( voice.loop )
        {
            // cur keeps growing across blocks; position is the total
            // consumed frames and the sound index is cur modulo count.
            while ( i < frames )
            {
                const std::uint64_t whole = static_cast<std::uint64_t>(cur);
                const float fraction = float(cur - double(whole));
                float left = 0.0f;
                float right = 0.0f;
                readLerp(sound, whole % count, (whole + 1) % count, fraction, left, right);
                output[2 * i] += left * weightLeft;
                output[2 * i + 1] += right * weightRight;
                cur += step;
                ++i;
            }
            voice.position = static_cast<std::uint64_t>(cur);
            return;
        }
        while ( i < frames && cur < double(count) )
        {
            const std::uint64_t whole = static_cast<std::uint64_t>(cur);
            const float fraction = float(cur - double(whole));
            float left = 0.0f;
            float right = 0.0f;
            readLerp(sound, whole, std::min(whole + 1, count - 1), fraction, left, right);
            output[2 * i] += left * weightLeft;
            output[2 * i + 1] += right * weightRight;
            cur += step;
            ++i;
        }
        std::uint64_t whole = static_cast<std::uint64_t>(cur);
        if ( whole > count )
        {
            whole = count;
        }
        voice.position = whole;
        if ( whole >= count )
        {
            voice.finished = true;
            cur = 0.0;
        }
    }

    void MiniaudioDevice::Impl::mixStream(MiniaVoice& voice, float* output,
        std::uint32_t frames, double step, float weightLeft, float weightRight) const
    {
        const std::uint32_t frameBytes = bytesPerFrame(voice.stream.format,
            voice.stream.channels);
        const std::uint32_t sampleBytes = bytesPerSample(voice.stream.format);
        const std::uint64_t avail = voice.queuedFrames;
        const std::byte* const base
            = avail > 0 ? voice.queuedBytes.data() + voice.readOffset : nullptr;
        std::uint32_t i = 0;
        double& cur = voice.cur; // frames since the front of the queue
        while ( i < frames && cur < double(avail) )
        {
            const std::uint64_t whole = static_cast<std::uint64_t>(cur);
            const float fraction = float(cur - double(whole));
            const std::uint64_t f1 = std::min(whole + 1, avail - 1);
            float left = 0.0f;
            float right = 0.0f;
            readLerpBytes(base, frameBytes, sampleBytes, voice.stream.channels,
                voice.stream.format, whole, f1, fraction, left, right);
            output[2 * i] += left * weightLeft;
            output[2 * i + 1] += right * weightRight;
            cur += step;
            ++i;
        }
        const std::uint64_t consumed = std::min(static_cast<std::uint64_t>(cur), avail);
        voice.position += consumed;
        voice.queuedFrames -= consumed;
        voice.readOffset += static_cast<std::size_t>(consumed) * frameBytes;
        cur -= double(consumed);
        if ( cur >= double(voice.queuedFrames) )
        {
            // Underrun: the fraction cannot be played without data, so
            // drop it and start the next block cleanly.
            cur = 0.0;
        }
        if ( voice.readOffset >= voice.queuedBytes.size() )
        {
            voice.queuedBytes.clear();
            voice.readOffset = 0;
        }
        else if ( voice.readOffset >= 4096U )
        {
            voice.queuedBytes.erase(voice.queuedBytes.begin(),
                voice.queuedBytes.begin() + static_cast<std::ptrdiff_t>(voice.readOffset));
            voice.readOffset = 0;
        }
    }

}
