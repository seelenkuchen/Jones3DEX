// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// A Vulkan driver that runs out of memory when a test says so and counts what
// is asked of it, for the tests of the patches in cmake/sdl-patches and of the
// uploads. Linux with the fetched, static SDL
// only: the linker sends SDL's calls of SDL_LoadFunction_REAL to
// FaultyVulkanDriver.cpp (render/CMakeLists.txt), which puts failing versions
// of some Vulkan functions between SDL and the driver.

#pragma once

#include <babylon/render/Device.h>

#include <babylon/log/CaptureSink.h>

#include <SDL3/SDL_log.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace babylon::render::test
{

    inline constexpr int kForever = 1 << 30;

    // Lets the first `after` calls through and fails the next `failures`.
    struct Fault
    {
        int after = 0;
        int failures = 0;
        int calls = 0;

        bool fails()
        {
            const int call = calls++;
            return call >= after && call - after < failures;
        }
    };

    // What fails, with VK_ERROR_OUT_OF_DEVICE_MEMORY, what is still alive, and
    // how much was asked for.
    struct DriverState
    {
        Fault poolFault;            // vkCreateDescriptorPool
        Fault setFault;             // vkAllocateDescriptorSets
        Fault memoryFault;          // vkAllocateMemory
        Fault uniformBufferFault;   // vkCreateBuffer for uniform data only ...
        bool failBinding = false;   // ... or the vkBindBufferMemory after it
        Fault transferBufferFault;  // vkCreateBuffer for transfer buffers only
        Fault endFault;             // vkEndCommandBuffer, the first step of a submit

        int livePools = 0;
        int liveUniformBuffers = 0;
        int liveTransferBuffers = 0;

        // Made or called so far; a test may set them back.
        int transferBuffers = 0;
        int queueSubmits = 0;       // vkQueueSubmit
    };
    extern DriverState gDriver;

    // A device whose driver calls go through gDriver, which starts as state;
    // null without a GPU (skipped, or failed with BABYLON_REQUIRE_GPU=1).
    std::unique_ptr<Device> createFaultyDevice(const log::CaptureSink& sink,
        const DriverState& state = {});

    // Collects SDL's own log lines while it lives.
    class SdlLog
    {
    public:
        SdlLog();
        ~SdlLog();
        SdlLog(const SdlLog&) = delete;
        SdlLog& operator=(const SdlLog&) = delete;

        std::vector<std::string> lines;

    private:
        SDL_LogOutputFunction m_previous = nullptr;
        void* m_previousData = nullptr;
    };

}
