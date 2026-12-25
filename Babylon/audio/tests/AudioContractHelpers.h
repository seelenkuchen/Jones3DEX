// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The backends the audio contract tests run against, and the helpers those
// tests share.

#pragma once

#include <babylon/audio/Device.h>
#include <babylon/audio/MiniaudioDevice.h>
#include <babylon/audio/NullDevice.h>

#include <babylon/log/CaptureSink.h>

#include "TestHelpers.h"

#include <doctest.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

namespace babylon::audio::test::contract
{

    using babylon::log::CaptureSink;

    // One backend and, when it has one, a way to drive its output clock.
    struct DeviceUnderTest
    {
        const char* name = "";
        std::unique_ptr<Device> device;
        std::function<void(std::uint64_t)> advance;
    };

    using DeviceFactory = std::function<DeviceUnderTest()>;

    // The backends the Device contract runs against. The miniaudio backend
    // runs on miniaudio's null device so the cases work without a sound
    // card. It has no controllable clock, so advance stays empty and the
    // time-dependent cases report a skip: the voice-clock blocks of
    // "A voice keeps playing after its sound is destroyed", "Stream pushes,
    // the queue cap and the reported state follow the contract" and "Closing
    // and reopening keeps every handle and setting", and the whole "Pitch
    // and loop arithmetic follow the output clock" case. What still runs for
    // miniaudio is every handle, validation, warning, stream-queue and
    // state-retention check, plus opening and closing a real output.
    inline const DeviceFactory kDeviceFactories[] = {
        [] {
            std::unique_ptr<NullDevice> device = createNullDevice();
            NullDevice* const raw = device.get();
            return DeviceUnderTest{ "null", std::move(device),
                [raw](std::uint64_t frames) { raw->advanceFrames(frames); } };
        },
        [] {
            MiniaudioOptions options;
            options.useNullBackend = true;
            return DeviceUnderTest{ "miniaudio", createMiniaudioDevice(options), {} };
        },
    };

    inline void forEachDevice(const std::function<void(Device&, const DeviceUnderTest&)>& check)
    {
        for ( const DeviceFactory& factory : kDeviceFactories )
        {
            DeviceUnderTest harness = factory();
            INFO("device: " << harness.name);
            REQUIRE(harness.device != nullptr);
            check(*harness.device, harness);
        }
    }

    // Opens the default output, or reports a skip when the backend has none
    // in this environment.
    inline bool openDefault(Device& device, CaptureSink& sink)
    {
        if ( device.open() )
        {
            babylon::audio::test::noWarning(sink);
            return true;
        }
        MESSAGE("skipped: no default output: " << babylon::audio::test::joined(sink));
        sink.clear();
        return false;
    }

}
