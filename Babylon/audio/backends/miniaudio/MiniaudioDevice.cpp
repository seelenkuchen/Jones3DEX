// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/audio/MiniaudioDevice.h>

#include "MiniaudioImpl.h"

#include <babylon/log/Log.h>

#include <miniaudio.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace babylon::audio
{
namespace
{

    std::string hexEncode(const std::uint8_t* data, std::size_t size)
    {
        static constexpr char kDigits[] = "0123456789abcdef";
        std::string text;
        text.resize(size * 2);
        for ( std::size_t i = 0; i < size; ++i )
        {
            text[2 * i] = kDigits[data[i] >> 4];
            text[2 * i + 1] = kDigits[data[i] & 0x0FU];
        }
        return text;
    }

    bool hexDecode(std::string_view hex, std::uint8_t* data, std::size_t size)
    {
        if ( hex.size() != size * 2 )
        {
            return false;
        }
        for ( std::size_t i = 0; i < size; ++i )
        {
            int value = 0;
            for ( int k = 0; k < 2; ++k )
            {
                const char c = hex[2 * i + static_cast<std::size_t>(k)];
                int digit;
                if ( c >= '0' && c <= '9' )
                {
                    digit = c - '0';
                }
                else if ( c >= 'a' && c <= 'f' )
                {
                    digit = c - 'a' + 10;
                }
                else if ( c >= 'A' && c <= 'F' )
                {
                    digit = c - 'A' + 10;
                }
                else
                {
                    return false;
                }
                value = value * 16 + digit;
            }
            data[i] = static_cast<std::uint8_t>(value);
        }
        return true;
    }

}

    MiniaudioDevice::Impl::Impl(const MiniaudioOptions& options) :
        nullBackend(options.useNullBackend)
    {
        if ( nullBackend )
        {
            const ma_backend backends[] = { ma_backend_null };
            contextConfig = ma_context_config_init();
            contextOk = ma_context_init(backends, 1, &contextConfig, &context) == MA_SUCCESS;
        }
        else
        {
            contextOk = ma_context_init(nullptr, 0, nullptr, &context) == MA_SUCCESS;
        }
    }

    MiniaudioDevice::Impl::~Impl()
    {
        if ( deviceUp )
        {
            ma_device_uninit(&device);
            deviceUp = false;
        }
        if ( contextOk )
        {
            ma_context_uninit(&context);
            contextOk = false;
        }
    }

    bool MiniaudioDevice::Impl::enumerate(std::vector<OutputDevice>& entries,
        std::vector<ma_device_id>& ids)
    {
        std::lock_guard lock{ mutex };
        ma_device_info* pDevices = nullptr;
        ma_uint32 count = 0;
        if ( ma_context_get_devices(&context, &pDevices, &count, nullptr, nullptr)
            != MA_SUCCESS )
        {
            return false;
        }
        entries.clear();
        ids.clear();
        for ( ma_uint32 i = 0; i < count; ++i )
        {
            const ma_device_info& deviceInfo = pDevices[i];
            std::string name = deviceInfo.name;
            if ( name.empty() )
            {
                name = "Output device";
            }
            entries.push_back(OutputDevice{
                hexEncode(reinterpret_cast<const std::uint8_t*>(&deviceInfo.id),
                    sizeof(deviceInfo.id)),
                std::move(name) });
            ids.push_back(deviceInfo.id);
        }
        return true;
    }

    void MiniaudioDevice::Impl::onData(ma_device* pDevice, void* pOutput, const void* /*pInput*/,
        ma_uint32 frameCount)
    {
        static_cast<Impl*>(pDevice->pUserData)
            ->mix(static_cast<float*>(pOutput), frameCount);
    }

    void MiniaudioDevice::Impl::onNotification(const ma_device_notification* pNotify)
    {
        if ( pNotify->type != ma_device_notification_type_stopped
            && pNotify->type != ma_device_notification_type_rerouted )
        {
            return;
        }
        Impl& impl = *static_cast<Impl*>(pNotify->pDevice->pUserData);
        std::lock_guard lock{ impl.mutex };
        if ( !impl.open || impl.closing )
        {
            return;
        }
        impl.lossPending = true;
        impl.events.push_back(DeviceEvent::DeviceLost);
    }

    MiniaudioDevice::MiniaudioDevice(const MiniaudioOptions& options) :
        m_impl(std::make_unique<Impl>(options))
    {
    }

    MiniaudioDevice::~MiniaudioDevice() = default;

    const DeviceInfo& MiniaudioDevice::info() const
    {
        return m_impl->info;
    }

    std::vector<OutputDevice> MiniaudioDevice::listOutputDevices() const
    {
        if ( !m_impl->contextOk )
        {
            log::warning("audio: listOutputDevices: the miniaudio context is not available");
            return {};
        }
        std::vector<OutputDevice> entries;
        std::vector<ma_device_id> ids;
        if ( !m_impl->enumerate(entries, ids) )
        {
            log::warning("audio: listOutputDevices: the backend cannot enumerate outputs");
            return {};
        }
        return entries;
    }

    bool MiniaudioDevice::open(std::string_view deviceId)
    {
        close(); // an open output is closed first; a failed open leaves none

        if ( !m_impl->contextOk )
        {
            log::warning("audio: open: the miniaudio context is not available");
            return false;
        }

        ma_device_id target{};
        const ma_device_id* pTarget = nullptr;
        if ( !deviceId.empty() )
        {
            std::vector<OutputDevice> entries;
            std::vector<ma_device_id> ids;
            if ( !m_impl->enumerate(entries, ids) )
            {
                log::warning("audio: open: the backend cannot enumerate outputs");
                return false;
            }
            bool found = false;
            for ( std::size_t i = 0; i < entries.size(); ++i )
            {
                if ( entries[i].id == deviceId )
                {
                    target = ids[i];
                    found = true;
                    break;
                }
            }
            if ( !found
                && !hexDecode(deviceId, reinterpret_cast<std::uint8_t*>(&target), sizeof(target)) )
            {
                log::warning("audio: open: unknown output device \"{}\"", deviceId);
                return false;
            }
            pTarget = &target;
        }

        ma_device_config config = ma_device_config_init(ma_device_type_playback);
        config.playback.format = ma_format_f32;
        config.playback.channels = kOutputChannels;
        config.sampleRate = kOutputSampleRate;
        config.playback.pDeviceID = pTarget;
        config.dataCallback = &Impl::onData;
        config.notificationCallback = &Impl::onNotification;
        config.pUserData = m_impl.get();

        if ( ma_device_init(&m_impl->context, &config, &m_impl->device) != MA_SUCCESS )
        {
            log::warning("audio: open: cannot open output device \"{}\"",
                deviceId.empty() ? "default" : deviceId);
            return false;
        }
        m_impl->outputRate = m_impl->device.sampleRate;
        {
            std::lock_guard lock{ m_impl->mutex };
            m_impl->mixing = true;
            m_impl->open = true;
        }
        if ( ma_device_start(&m_impl->device) != MA_SUCCESS )
        {
            {
                std::lock_guard lock{ m_impl->mutex };
                m_impl->mixing = false;
                m_impl->open = false;
            }
            ma_device_uninit(&m_impl->device);
            log::warning("audio: open: cannot start output device \"{}\"",
                deviceId.empty() ? "default" : deviceId);
            return false;
        }
        m_impl->deviceUp = true;
        return true;
    }

    void MiniaudioDevice::close()
    {
        {
            std::lock_guard lock{ m_impl->mutex };
            m_impl->open = false;
            m_impl->mixing = false;
            if ( !m_impl->deviceUp )
            {
                return;
            }
            m_impl->closing = true;
        }
        ma_device_uninit(&m_impl->device); // fires a stopped notification, guarded
        m_impl->deviceUp = false;
        std::lock_guard lock{ m_impl->mutex };
        m_impl->closing = false;
    }

    bool MiniaudioDevice::isOpen() const
    {
        return m_impl->open;
    }

    std::optional<DeviceEvent> MiniaudioDevice::pollEvent()
    {
        std::optional<DeviceEvent> event;
        bool uninit = false;
        {
            std::lock_guard lock{ m_impl->mutex };
            if ( m_impl->lossPending && m_impl->open && !m_impl->closing )
            {
                m_impl->open = false;
                m_impl->mixing = false;
                m_impl->lossPending = false;
                m_impl->closing = true;
                uninit = true;
            }
            if ( !m_impl->events.empty() )
            {
                event = m_impl->events.front();
                m_impl->events.pop_front();
            }
        }
        if ( uninit )
        {
            // The lost output is gone; miniaudio's uninit joins its threads.
            ma_device_uninit(&m_impl->device);
            m_impl->deviceUp = false;
            std::lock_guard lock{ m_impl->mutex };
            m_impl->closing = false;
        }
        return event;
    }

    float MiniaudioDevice::masterGain() const
    {
        std::lock_guard lock{ m_impl->mutex };
        return m_impl->masterGain;
    }

    const SoundInfo* MiniaudioDevice::findSound(SoundHandle sound) const
    {
        const std::shared_ptr<MiniaSound>* const found = m_impl->sounds.find(sound);
        return found != nullptr ? &(*found)->info : nullptr;
    }

    bool MiniaudioDevice::hasVoice(VoiceHandle voice) const
    {
        std::lock_guard lock{ m_impl->mutex };
        return m_impl->voices.find(voice) != nullptr;
    }

    std::optional<StreamFormat> MiniaudioDevice::findStreamFormat(VoiceHandle voice) const
    {
        std::lock_guard lock{ m_impl->mutex };
        const MiniaVoice* const found = m_impl->voices.find(voice);
        if ( found == nullptr || !found->isStream )
        {
            return std::nullopt;
        }
        return found->stream;
    }

    std::uint64_t MiniaudioDevice::queuedFrames(VoiceHandle voice) const
    {
        std::lock_guard lock{ m_impl->mutex };
        const MiniaVoice* const found = m_impl->voices.find(voice);
        return found != nullptr ? found->queuedFrames : 0;
    }

    void MiniaudioDevice::doSetMasterGain(float gain)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->masterGain = gain;
    }

    SoundHandle MiniaudioDevice::doCreateSound(const SoundDesc& desc)
    {
        const std::uint32_t frameBytes = bytesPerFrame(desc.format, desc.channels);
        const std::uint32_t sampleBytes = bytesPerSample(desc.format);
        auto sound = std::make_shared<MiniaSound>();
        sound->info = SoundInfo{ desc.format, desc.sampleRate, desc.channels,
            desc.data.size() / frameBytes };
        sound->pcm.resize(desc.data.size() / sampleBytes);
        for ( std::size_t i = 0; i < sound->pcm.size(); ++i )
        {
            sound->pcm[i] = sampleFromBytes(desc.data.data() + i * sampleBytes, desc.format);
        }
        std::lock_guard lock{ m_impl->mutex };
        const std::optional<SoundHandle> handle = m_impl->sounds.insert(std::move(sound));
        if ( !handle.has_value() )
        {
            log::warning("audio: createSound: the device has no free slot");
            return {};
        }
        return *handle;
    }

    void MiniaudioDevice::doDestroySound(SoundHandle sound)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->sounds.erase(sound);
    }

    std::optional<SoundInfo> MiniaudioDevice::doSoundInfo(SoundHandle sound) const
    {
        std::lock_guard lock{ m_impl->mutex };
        const std::shared_ptr<MiniaSound>* const found = m_impl->sounds.find(sound);
        if ( found == nullptr )
        {
            return std::nullopt;
        }
        return (*found)->info;
    }

    VoiceHandle MiniaudioDevice::doCreateVoice(SoundHandle sound)
    {
        std::lock_guard lock{ m_impl->mutex };
        const std::shared_ptr<MiniaSound>* const found = m_impl->sounds.find(sound);
        if ( found == nullptr )
        {
            log::warning("audio: createVoice: the sound is gone");
            return {};
        }
        MiniaVoice voice;
        voice.sound = *found;
        const std::optional<VoiceHandle> handle = m_impl->voices.insert(std::move(voice));
        if ( !handle.has_value() )
        {
            log::warning("audio: createVoice: the device has no free slot");
            return {};
        }
        return *handle;
    }

    VoiceHandle MiniaudioDevice::doCreateStreamVoice(const StreamFormat& format)
    {
        MiniaVoice voice;
        voice.isStream = true;
        voice.stream = format;
        std::lock_guard lock{ m_impl->mutex };
        const std::optional<VoiceHandle> handle = m_impl->voices.insert(std::move(voice));
        if ( !handle.has_value() )
        {
            log::warning("audio: createStreamVoice: the device has no free slot");
            return {};
        }
        return *handle;
    }

    void MiniaudioDevice::doDestroyVoice(VoiceHandle voice)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.erase(voice);
    }

    void MiniaudioDevice::doPlay(VoiceHandle voice, bool loop)
    {
        std::lock_guard lock{ m_impl->mutex };
        MiniaVoice& value = *m_impl->voices.find(voice);
        value.started = true;
        value.paused = false;
        value.loop = loop;
        value.finished = false;
        value.position = 0;
        value.cur = 0.0;
        if ( value.isStream )
        {
            value.queuedFrames = 0;
            value.queuedBytes.clear();
            value.readOffset = 0;
        }
    }

    void MiniaudioDevice::doStop(VoiceHandle voice)
    {
        std::lock_guard lock{ m_impl->mutex };
        MiniaVoice& value = *m_impl->voices.find(voice);
        value.started = false;
        value.paused = false;
        value.loop = false;
        value.finished = false;
        value.position = 0;
        value.cur = 0.0;
        if ( value.isStream )
        {
            value.queuedFrames = 0;
            value.queuedBytes.clear();
            value.readOffset = 0;
        }
    }

    void MiniaudioDevice::doSetPaused(VoiceHandle voice, bool paused)
    {
        std::lock_guard lock{ m_impl->mutex };
        MiniaVoice& value = *m_impl->voices.find(voice);
        if ( !value.started )
        {
            return;
        }
        value.paused = paused;
    }

    bool MiniaudioDevice::doIsPlaying(VoiceHandle voice) const
    {
        std::lock_guard lock{ m_impl->mutex };
        const MiniaVoice& value = *m_impl->voices.find(voice);
        if ( !value.started || value.paused )
        {
            return false;
        }
        if ( value.isStream || value.loop )
        {
            return true;
        }
        return !value.finished && value.position < value.sound->info.frameCount;
    }

    std::uint64_t MiniaudioDevice::doVoicePosition(VoiceHandle voice) const
    {
        std::lock_guard lock{ m_impl->mutex };
        return m_impl->voices.find(voice)->position;
    }

    void MiniaudioDevice::doSetVoiceGain(VoiceHandle voice, float gain)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.find(voice)->gain = gain;
    }

    void MiniaudioDevice::doSetVoicePan(VoiceHandle voice, float pan)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.find(voice)->pan = pan;
    }

    void MiniaudioDevice::doSetVoicePitch(VoiceHandle voice, float ratio)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.find(voice)->pitch = ratio;
    }

    void MiniaudioDevice::doEnableVoiceSpatial(VoiceHandle voice, bool enabled)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.find(voice)->spatial = enabled;
    }

    void MiniaudioDevice::doSetVoicePosition(VoiceHandle voice, const Vector3& position)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.find(voice)->position3d = position;
    }

    void MiniaudioDevice::doSetVoiceVelocity(VoiceHandle voice, const Vector3& velocity)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.find(voice)->velocity = velocity;
    }

    void MiniaudioDevice::doSetVoiceDistanceRange(VoiceHandle voice, float minDistance,
        float maxDistance)
    {
        std::lock_guard lock{ m_impl->mutex };
        MiniaVoice& value = *m_impl->voices.find(voice);
        value.minDistance = minDistance;
        value.maxDistance = maxDistance;
    }

    void MiniaudioDevice::doSetVoiceRolloff(VoiceHandle voice, float rolloff)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->voices.find(voice)->rolloff = rolloff;
    }

    void MiniaudioDevice::doSetListener(const Listener& listener)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->listener = listener;
    }

    void MiniaudioDevice::doSetDistanceFactor(float factor)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->distanceFactor = factor;
    }

    void MiniaudioDevice::doSetDopplerFactor(float factor)
    {
        std::lock_guard lock{ m_impl->mutex };
        m_impl->dopplerFactor = factor;
    }

    void MiniaudioDevice::doPushStream(VoiceHandle voice, std::span<const std::byte> data)
    {
        std::lock_guard lock{ m_impl->mutex };
        MiniaVoice& value = *m_impl->voices.find(voice);
        const std::uint32_t frameBytes = bytesPerFrame(value.stream.format, value.stream.channels);
        value.queuedBytes.insert(value.queuedBytes.end(), data.begin(), data.end());
        value.queuedFrames += data.size() / frameBytes;
    }

    StreamState MiniaudioDevice::doStreamState(VoiceHandle voice) const
    {
        std::lock_guard lock{ m_impl->mutex };
        const MiniaVoice& value = *m_impl->voices.find(voice);
        return StreamState{ value.queuedFrames, value.position };
    }

    std::unique_ptr<MiniaudioDevice> createMiniaudioDevice(const MiniaudioOptions& options)
    {
        return std::make_unique<MiniaudioDevice>(options);
    }

}
