// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The backends the render contract tests run against, and the helpers those
// tests share.

#pragma once

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>
#include <babylon/log/Log.h>

#include "../backends/sdl/tests/GpuRequirement.h"
#include "../backends/sdl/tests/KeepGpuDriverLoaded.h"

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace babylon::render::test::contract
{

    using babylon::log::CaptureSink;
    using babylon::log::Level;

    // The backends the Device contract runs against. Each factory makes a
    // fresh device; one that returns nullptr has no device here (no GPU
    // driver) and is reported as skipped, never as passed.
    struct DeviceFactory
    {
        const char* name;
        std::function<std::unique_ptr<Device>()> create;
    };

    inline const DeviceFactory kDeviceFactories[] = {
        { "null", [] { return std::unique_ptr<Device>(createNullDevice()); } },
        { "null without B4G4R4A4", []
            {
                return std::unique_ptr<Device>(
                    createNullDevice(NullDeviceDesc{ { TextureFormat::B4G4R4A4 } }));
            } },
        { "sdl-gpu headless", []
            {
                test::keepGpuDriverLoaded();
                return createSdlGpuDevice(nullptr);
            } },
    };

    // Runs check once per backend, each on its own device, with the
    // backend's name in every failure message.
    inline void forEachDevice(const std::function<void(Device&)>& check)
    {
        for ( const DeviceFactory& factory : kDeviceFactories )
        {
            INFO("device: " << std::string(factory.name));
            const std::unique_ptr<Device> device = factory.create();
            if ( device == nullptr )
            {
                test::noGpuDevice("no device: " + std::string(factory.name));
                continue;
            }
            check(*device);
        }
    }

    inline std::string joined(const CaptureSink& sink)
    {
        std::string text;
        for ( const auto& record : sink.records() )
        {
            text += text.empty() ? "" : "; ";
            text += record.message;
        }
        return text;
    }

    // Exactly one warning since the last check, then forgets it.
    inline void oneWarning(CaptureSink& sink)
    {
        INFO("captured log: " << joined(sink));
        REQUIRE(sink.records().size() == 1);
        CHECK(sink.records()[0].level == Level::Warning);
        sink.clear();
    }

    // Nothing logged since the last check.
    inline void noWarning(CaptureSink& sink)
    {
        INFO("captured log: " << joined(sink));
        CHECK(sink.records().empty());
        sink.clear();
    }

    inline std::vector<std::byte> pattern(std::size_t size, std::uint32_t seed)
    {
        std::vector<std::byte> bytes(size);
        for ( std::size_t i = 0; i < size; ++i )
        {
            bytes[i] = static_cast<std::byte>((seed * 31u + i * 7u + (i >> 5)) & 0xFFu);
        }
        return bytes;
    }

    inline std::size_t mipBytes(const TextureDesc& desc, std::uint32_t mip)
    {
        return std::size_t{ mipDimension(desc.width, mip) } * mipDimension(desc.height, mip)
            * bytesPerTexel(desc.format);
    }

    // A color attachment with the defaults of ColorAttachment: clear to
    // opaque black, store.
    inline ColorAttachment attachment(TextureHandle target)
    {
        ColorAttachment result;
        result.target = target;
        return result;
    }

    inline PassDesc clearPass(TextureHandle target, std::uint32_t mip, ClearColor color)
    {
        PassDesc pass;
        pass.colorTargets.push_back(ColorAttachment{ target, mip, LoadOp::Clear, StoreOp::Store,
            color });
        return pass;
    }

}
