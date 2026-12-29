// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The driver runs out of Vulkan descriptor sets: SDL has to skip the draw
// and go on (the first patch in cmake/sdl-patches). Linux with the fetched, static
// SDL only: the linker sends SDL's calls of SDL_LoadFunction_REAL to
// __wrap_SDL_LoadFunction_REAL below (render/CMakeLists.txt), which puts
// failing versions of three Vulkan functions between SDL and the driver.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "../../../tests/ShaderDrawHelpers.h"
#include "GpuRequirement.h"
#include "KeepGpuDriverLoaded.h"

#include <doctest.h>

#include <SDL3/SDL_loadso.h>
#include <SDL3/SDL_log.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

extern "C" SDL_FunctionPointer __real_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name);
extern "C" SDL_FunctionPointer __wrap_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name);

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test::shaderdraw;

    // The Vulkan functions involved, with every handle and struct as void*:
    // they are only passed on.
    static_assert(sizeof(void*) == 8, "Vulkan handles are pointers only on 64-bit systems");
    using GetProcAddr = SDL_FunctionPointer (*)(void* parent, const char* name);
    using CreatePool = std::int32_t (*)(void* device, const void* info, const void* allocator, void** pool);
    using DestroyPool = void (*)(void* device, void* pool, const void* allocator);
    using AllocateSets = std::int32_t (*)(void* device, const void* info, void** sets);

    constexpr std::int32_t kOutOfDeviceMemory = -2;     // VK_ERROR_OUT_OF_DEVICE_MEMORY
    constexpr int kForever = 1 << 30;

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

    struct Driver
    {
        GetProcAddr getInstanceProcAddr = nullptr;
        GetProcAddr getDeviceProcAddr = nullptr;
        CreatePool createPool = nullptr;
        DestroyPool destroyPool = nullptr;
        AllocateSets allocateSets = nullptr;

        Fault poolFault;
        Fault setFault;
        int livePools = 0;
    };
    Driver gDriver;

    std::int32_t createPool(void* device, const void* info, const void* allocator, void** pool)
    {
        if ( gDriver.poolFault.fails() )
        {
            return kOutOfDeviceMemory;
        }
        const std::int32_t result = gDriver.createPool(device, info, allocator, pool);
        gDriver.livePools += result == 0 ? 1 : 0;
        return result;
    }

    void destroyPool(void* device, void* pool, const void* allocator)
    {
        gDriver.livePools -= pool != nullptr ? 1 : 0;
        gDriver.destroyPool(device, pool, allocator);
    }

    std::int32_t allocateSets(void* device, const void* info, void** sets)
    {
        return gDriver.setFault.fails() ? kOutOfDeviceMemory : gDriver.allocateSets(device, info, sets);
    }

    // Keeps the driver's function in real and returns the one above for it.
    template <typename Function>
    SDL_FunctionPointer replace(SDL_FunctionPointer function, Function& real, Function replacement)
    {
        if ( function == nullptr )
        {
            return nullptr;
        }
        real = reinterpret_cast<Function>(function);
        return reinterpret_cast<SDL_FunctionPointer>(replacement);
    }

    SDL_FunctionPointer getDeviceProcAddr(void* device, const char* name)
    {
        const SDL_FunctionPointer function = gDriver.getDeviceProcAddr(device, name);
        if ( std::strcmp(name, "vkCreateDescriptorPool") == 0 )
        {
            return replace(function, gDriver.createPool, &createPool);
        }
        if ( std::strcmp(name, "vkDestroyDescriptorPool") == 0 )
        {
            return replace(function, gDriver.destroyPool, &destroyPool);
        }
        if ( std::strcmp(name, "vkAllocateDescriptorSets") == 0 )
        {
            return replace(function, gDriver.allocateSets, &allocateSets);
        }
        return function;
    }

    SDL_FunctionPointer getInstanceProcAddr(void* instance, const char* name)
    {
        const SDL_FunctionPointer function = gDriver.getInstanceProcAddr(instance, name);
        return std::strcmp(name, "vkGetDeviceProcAddr") == 0
            ? replace(function, gDriver.getDeviceProcAddr, &getDeviceProcAddr) : function;
    }

    // Collects SDL's own log lines while it lives.
    class SdlLog
    {
    public:
        SdlLog()
        {
            SDL_GetLogOutputFunction(&m_previous, &m_previousData);
            SDL_SetLogOutputFunction([](void* lines, int, SDL_LogPriority, const char* message)
            {
                static_cast<std::vector<std::string>*>(lines)->push_back(message);
            }, &lines);
        }
        ~SdlLog()
        {
            SDL_SetLogOutputFunction(m_previous, m_previousData);
        }
        SdlLog(const SdlLog&) = delete;
        SdlLog& operator=(const SdlLog&) = delete;

        std::vector<std::string> lines;

    private:
        SDL_LogOutputFunction m_previous = nullptr;
        void* m_previousData = nullptr;
    };

    // Draws the target's left half and then its right half in one pass, with
    // everything bound once before the first draw.
    class TwoHalves
    {
    public:
        explicit TwoHalves(Device& device) : m_device(device), m_target(colorTarget(device))
        {
            m_texture = device.createTexture(TextureDesc{ 1, 1, 1, TextureFormat::Rgba8,
                TextureUsage::Sampled });
            REQUIRE(device.uploadTexture(m_texture, 0,
                bytesOf(std::vector<std::uint8_t>{ 255, 255, 255, 255 })));
            m_sampler = device.createSampler(SamplerDesc{});
            const std::vector<TexturedVertex> halves = {
                { -1.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 1.0f, 0.0f },
                { -1.0f, -1.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 1.0f, 1.0f },
                { 0.0f, 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f },
                { 0.0f, -1.0f, 0.0f, 1.0f }, { 1.0f, -1.0f, 1.0f, 1.0f },
            };
            m_vertices = device.createBuffer(BufferDesc{
                static_cast<std::uint32_t>(halves.size() * sizeof(TexturedVertex)), BufferUsage::Vertex });
            REQUIRE(device.uploadBuffer(m_vertices, 0, bytesOf(halves)));
            const std::vector<float> data = { 0.0f, 0.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f, 1.0f };
            m_storage = device.createBuffer(BufferDesc{
                static_cast<std::uint32_t>(data.size() * sizeof(float)), BufferUsage::Storage });
            REQUIRE(device.uploadBuffer(m_storage, 0, bytesOf(data)));
            m_pipeline = device.createPipeline(storagePipeline());
            REQUIRE_FALSE(m_pipeline.isNull());
        }

        void draw(int repeat = 1)
        {
            CommandList list = m_device.beginFrame();
            REQUIRE(list.beginPass(clearedPass(m_target)));
            list.setPipeline(m_pipeline);
            list.bindVertexBuffer(0, m_vertices);
            list.bindTexture(ShaderStage::Fragment, 0, m_texture, m_sampler);
            list.bindStorageBuffer(ShaderStage::Fragment, 0, m_storage);
            for ( int i = 0; i < repeat; ++i )
            {
                list.draw(4, 0);
                list.draw(4, 4);
            }
            REQUIRE(list.endPass());
            REQUIRE(m_device.submit(list));
        }

        void check(const Rgba& left, const Rgba& right)
        {
            checkImage(Image{ m_device.readTexture(m_target, 0) },
                [&](std::uint32_t x, std::uint32_t) { return x < kSize / 2 ? left : right; }, 0);
        }

    private:
        Device& m_device;
        TextureHandle m_target;
        TextureHandle m_texture;
        SamplerHandle m_sampler;
        BufferHandle m_vertices;
        BufferHandle m_storage;
        PipelineHandle m_pipeline;
    };

    // A device whose driver calls go through gDriver, reset; null without a
    // GPU (skipped, or failed with BABYLON_REQUIRE_GPU=1).
    std::unique_ptr<Device> createFaultyDevice(const CaptureSink& sink)
    {
        test::keepGpuDriverLoaded();
        gDriver = Driver{};
        std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
        if ( device == nullptr )
        {
            test::noGpuDevice("no GPU device: " + joined(sink));
            return nullptr;
        }
        // Else SDL found its functions another way and these tests check nothing.
        REQUIRE(gDriver.createPool != nullptr);
        REQUIRE(gDriver.destroyPool != nullptr);
        REQUIRE(gDriver.allocateSets != nullptr);
        return device;
    }
}

extern "C" SDL_FunctionPointer __wrap_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name)
{
    const SDL_FunctionPointer function = __real_SDL_LoadFunction_REAL(object, name);
    return std::strcmp(name, "vkGetInstanceProcAddr") == 0
        ? replace(function, gDriver.getInstanceProcAddr, &getInstanceProcAddr) : function;
}

TEST_CASE("Vulkan: a draw without a descriptor set is skipped and the next one is drawn")
{
    // The first draw needs several sets, from a pool each. Every one of them
    // fails once, on a new device, first its pool and then its allocation.
    int steps = 1;
    for ( const bool failPool : { true, false } )
    {
        for ( int step = 0; step < steps; ++step )
        {
            INFO("pools fail: " << failPool << ", failing call: " << step);
            CaptureSink sink;
            const std::unique_ptr<Device> device = createFaultyDevice(sink);
            if ( device == nullptr )
            {
                return;
            }
            TwoHalves scene(*device);
            const SdlLog log;
            Fault& fault = failPool ? gDriver.poolFault : gDriver.setFault;
            fault = Fault{ step, 1, 0 };
            scene.draw();
            scene.check(kBlack, kRed);
            REQUIRE(log.lines.size() == 1);
            CHECK(log.lines[0].find("VK_ERROR_OUT_OF_DEVICE_MEMORY") != std::string::npos);

            // The failed call was repeated once.
            steps = fault.calls - 1;
            CHECK(steps > 1);
            CHECK(gDriver.livePools == steps);

            scene.draw();
            scene.check(kRed, kRed);
            CHECK(log.lines.size() == 1);
            INFO("captured log: " << joined(sink));
            CHECK(sink.records().empty());
        }
    }
}

TEST_CASE("Vulkan: a lasting lack of descriptor sets neither leaks pools nor floods the log")
{
    CaptureSink sink;
    const std::unique_ptr<Device> device = createFaultyDevice(sink);
    if ( device == nullptr )
    {
        return;
    }
    TwoHalves scene(*device);
    const SdlLog log;
    gDriver.setFault.failures = kForever;
    constexpr int kFrames = 4;
    constexpr int kRepeat = 256;    // two draws each, 2048 in all
    for ( int frame = 0; frame < kFrames; ++frame )
    {
        scene.draw(kRepeat);
        scene.check(kBlack, kBlack);
    }
    CHECK(gDriver.setFault.calls == kFrames * kRepeat * 2);
    CHECK(gDriver.livePools == 0);
    // Skipped draws 1, 2, 4, 8 ... 2048.
    CHECK(log.lines.size() == 12);

    gDriver.setFault = Fault{};
    scene.draw();
    scene.check(kRed, kRed);
    CHECK(log.lines.size() == 12);
    INFO("captured log: " << joined(sink));
    CHECK(sink.records().empty());
}
