// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "FaultyVulkanDriver.h"

#include <babylon/render/SdlGpuDevice.h>

#include "GpuRequirement.h"
#include "KeepGpuDriverLoaded.h"

#include <doctest.h>

#include <SDL3/SDL_loadso.h>

#include <cstring>

extern "C" SDL_FunctionPointer __real_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name);
extern "C" SDL_FunctionPointer __wrap_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name);

namespace babylon::render::test
{
    DriverState gDriver;
}

namespace
{
    using namespace babylon::render;
    using babylon::render::test::gDriver;

    // The Vulkan functions involved, with every handle and struct as void*:
    // they are only passed on.
    static_assert(sizeof(void*) == 8, "Vulkan handles are pointers only on 64-bit systems");
    using GetProcAddr = SDL_FunctionPointer (*)(void* parent, const char* name);
    using Create = std::int32_t (*)(void* device, const void* info, const void* allocator, void** object);
    using Destroy = void (*)(void* device, void* object, const void* allocator);
    using AllocateSets = std::int32_t (*)(void* device, const void* info, void** sets);
    using EndCommands = std::int32_t (*)(void* commands);
    using QueueSubmit = std::int32_t (*)(void* queue, std::uint32_t count, const void* submits,
        void* fence);
    using BindMemory = std::int32_t (*)(void* device, void* buffer, void* memory, std::uint64_t offset);

    constexpr std::int32_t kOutOfDeviceMemory = -2;     // VK_ERROR_OUT_OF_DEVICE_MEMORY

    // The start of VkBufferCreateInfo.
    struct BufferInfo
    {
        std::int32_t type;
        const void* next;
        std::uint32_t flags;
        std::uint64_t size;
        std::uint32_t usage;
    };
    constexpr std::uint32_t kUniformBuffer = 0x10;      // VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
    // VK_BUFFER_USAGE_TRANSFER_SRC_BIT and _DST_BIT. SDL gives them to every
    // buffer except uniform buffers, and to transfer buffers nothing else.
    constexpr std::uint32_t kTransferBuffer = 0x3;

    struct RealDriver
    {
        GetProcAddr getInstanceProcAddr = nullptr;
        GetProcAddr getDeviceProcAddr = nullptr;
        Create createPool = nullptr;
        Destroy destroyPool = nullptr;
        AllocateSets allocateSets = nullptr;
        Create allocateMemory = nullptr;
        Create createBuffer = nullptr;
        Destroy destroyBuffer = nullptr;
        BindMemory bindBufferMemory = nullptr;
        EndCommands endCommands = nullptr;
        QueueSubmit queueSubmit = nullptr;
    };
    RealDriver gReal;
    std::vector<void*> gUniformBuffers;
    std::vector<void*> gTransferBuffers;
    void* gUnbindable = nullptr;    // the uniform buffer whose memory fails

    std::int32_t createPool(void* device, const void* info, const void* allocator, void** pool)
    {
        if ( gDriver.poolFault.fails() )
        {
            return kOutOfDeviceMemory;
        }
        const std::int32_t result = gReal.createPool(device, info, allocator, pool);
        gDriver.livePools += result == 0 ? 1 : 0;
        return result;
    }

    void destroyPool(void* device, void* pool, const void* allocator)
    {
        gDriver.livePools -= pool != nullptr ? 1 : 0;
        gReal.destroyPool(device, pool, allocator);
    }

    std::int32_t allocateSets(void* device, const void* info, void** sets)
    {
        return gDriver.setFault.fails() ? kOutOfDeviceMemory : gReal.allocateSets(device, info, sets);
    }

    std::int32_t allocateMemory(void* device, const void* info, const void* allocator, void** memory)
    {
        return gDriver.memoryFault.fails() ? kOutOfDeviceMemory
            : gReal.allocateMemory(device, info, allocator, memory);
    }

    std::int32_t createBuffer(void* device, const void* info, const void* allocator, void** buffer)
    {
        const std::uint32_t usage = static_cast<const BufferInfo*>(info)->usage;
        const bool uniform = (usage & kUniformBuffer) != 0;
        const bool transfer = usage == kTransferBuffer;
        if ( transfer && gDriver.transferBufferFault.fails() )
        {
            return kOutOfDeviceMemory;
        }
        const bool fails = uniform && gDriver.uniformBufferFault.fails();
        if ( fails && !gDriver.failBinding )
        {
            return kOutOfDeviceMemory;
        }
        const std::int32_t result = gReal.createBuffer(device, info, allocator, buffer);
        if ( uniform && result == 0 )
        {
            gUniformBuffers.push_back(*buffer);
            ++gDriver.liveUniformBuffers;
            gUnbindable = fails ? *buffer : nullptr;
        }
        if ( transfer && result == 0 )
        {
            gTransferBuffers.push_back(*buffer);
            ++gDriver.liveTransferBuffers;
            ++gDriver.transferBuffers;
        }
        return result;
    }

    void destroyBuffer(void* device, void* buffer, const void* allocator)
    {
        gDriver.liveUniformBuffers -= static_cast<int>(std::erase(gUniformBuffers, buffer));
        gDriver.liveTransferBuffers -= static_cast<int>(std::erase(gTransferBuffers, buffer));
        if ( buffer == gUnbindable )
        {
            gUnbindable = nullptr;
        }
        gReal.destroyBuffer(device, buffer, allocator);
    }

    // SDL tries every kind of memory, so all tries for one buffer fail.
    std::int32_t bindBufferMemory(void* device, void* buffer, void* memory, std::uint64_t offset)
    {
        return buffer == gUnbindable ? kOutOfDeviceMemory
            : gReal.bindBufferMemory(device, buffer, memory, offset);
    }

    std::int32_t endCommands(void* commands)
    {
        return gDriver.endFault.fails() ? kOutOfDeviceMemory : gReal.endCommands(commands);
    }

    std::int32_t queueSubmit(void* queue, std::uint32_t count, const void* submits, void* fence)
    {
        ++gDriver.queueSubmits;
        return gReal.queueSubmit(queue, count, submits, fence);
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
        const SDL_FunctionPointer function = gReal.getDeviceProcAddr(device, name);
        if ( std::strcmp(name, "vkCreateDescriptorPool") == 0 )
        {
            return replace(function, gReal.createPool, &createPool);
        }
        if ( std::strcmp(name, "vkDestroyDescriptorPool") == 0 )
        {
            return replace(function, gReal.destroyPool, &destroyPool);
        }
        if ( std::strcmp(name, "vkAllocateDescriptorSets") == 0 )
        {
            return replace(function, gReal.allocateSets, &allocateSets);
        }
        if ( std::strcmp(name, "vkAllocateMemory") == 0 )
        {
            return replace(function, gReal.allocateMemory, &allocateMemory);
        }
        if ( std::strcmp(name, "vkCreateBuffer") == 0 )
        {
            return replace(function, gReal.createBuffer, &createBuffer);
        }
        if ( std::strcmp(name, "vkDestroyBuffer") == 0 )
        {
            return replace(function, gReal.destroyBuffer, &destroyBuffer);
        }
        if ( std::strcmp(name, "vkBindBufferMemory") == 0 )
        {
            return replace(function, gReal.bindBufferMemory, &bindBufferMemory);
        }
        if ( std::strcmp(name, "vkEndCommandBuffer") == 0 )
        {
            return replace(function, gReal.endCommands, &endCommands);
        }
        if ( std::strcmp(name, "vkQueueSubmit") == 0 )
        {
            return replace(function, gReal.queueSubmit, &queueSubmit);
        }
        return function;
    }

    SDL_FunctionPointer getInstanceProcAddr(void* instance, const char* name)
    {
        const SDL_FunctionPointer function = gReal.getInstanceProcAddr(instance, name);
        return std::strcmp(name, "vkGetDeviceProcAddr") == 0
            ? replace(function, gReal.getDeviceProcAddr, &getDeviceProcAddr) : function;
    }
}

extern "C" SDL_FunctionPointer __wrap_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name)
{
    const SDL_FunctionPointer function = __real_SDL_LoadFunction_REAL(object, name);
    return std::strcmp(name, "vkGetInstanceProcAddr") == 0
        ? replace(function, gReal.getInstanceProcAddr, &getInstanceProcAddr) : function;
}

namespace babylon::render::test
{

    std::unique_ptr<Device> createFaultyDevice(const log::CaptureSink& sink, const DriverState& state)
    {
        keepGpuDriverLoaded();
        gDriver = state;
        gReal = RealDriver{};
        gUniformBuffers.clear();
        gTransferBuffers.clear();
        gUnbindable = nullptr;
        std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
        if ( device == nullptr )
        {
            std::string text = "no GPU device: ";
            for ( const auto& record : sink.records() )
            {
                text += record.message + "; ";
            }
            noGpuDevice(text);
            return nullptr;
        }
        // Else SDL found its functions another way and these tests check nothing.
        REQUIRE(gReal.createPool != nullptr);
        REQUIRE(gReal.destroyPool != nullptr);
        REQUIRE(gReal.allocateSets != nullptr);
        REQUIRE(gReal.allocateMemory != nullptr);
        REQUIRE(gReal.createBuffer != nullptr);
        REQUIRE(gReal.destroyBuffer != nullptr);
        REQUIRE(gReal.bindBufferMemory != nullptr);
        REQUIRE(gReal.endCommands != nullptr);
        REQUIRE(gReal.queueSubmit != nullptr);
        return device;
    }

    SdlLog::SdlLog()
    {
        SDL_GetLogOutputFunction(&m_previous, &m_previousData);
        SDL_SetLogOutputFunction([](void* lines, int, SDL_LogPriority, const char* message)
        {
            static_cast<std::vector<std::string>*>(lines)->push_back(message);
        }, &lines);
    }

    SdlLog::~SdlLog()
    {
        SDL_SetLogOutputFunction(m_previous, m_previousData);
    }

}
