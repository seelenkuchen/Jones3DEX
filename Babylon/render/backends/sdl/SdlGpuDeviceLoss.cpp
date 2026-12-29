// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "SdlGpuDeviceLoss.h"

#include "SdlGpuDeviceImpl.h"

#include <babylon/log/Log.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace babylon::render::sdl
{
namespace
{

    // SDL's Direct3D 12 backend puts every code in brackets behind the text.
    constexpr std::array<std::string_view, 4> kLossCodes = {
        "(0x887a0005)", "(0x887a0006)", "(0x887a0007)", "(0x887a0020)",
    };

    // SDL replaces DEVICE_REMOVED by what GetDeviceRemovedReason() returns,
    // which can also be INVALID_CALL or S_OK. Elsewhere the first is an
    // ordinary mistake, but a valid 16-byte buffer can't cause it, and no call
    // fails with S_OK.
    constexpr std::array<std::string_view, 2> kOddRemovalReasons = {
        "(0x887a0001)", "(0x00000000)",
    };

    std::string lowercase(std::string_view text)
    {
        std::string result(text);
        for ( char& c : result )
        {
            // Not tolower(): the text can be in any language and encoding.
            c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        }
        return result;
    }

    template <typename Codes>
    bool holdsAny(const std::string& text, const Codes& codes)
    {
        return std::any_of(codes.begin(), codes.end(),
            [&text](std::string_view code) { return text.find(code) != std::string::npos; });
    }

}

    bool isDeviceLossMessage(std::string_view message)
    {
        return message.find("VK_ERROR_DEVICE_LOST") != std::string_view::npos
            || holdsAny(lowercase(message), kLossCodes);
    }

    std::optional<std::string> askForDeviceLoss(SDL_GPUDevice* device)
    {
        const auto answer = []() -> std::optional<std::string>
        {
            const std::string error = SDL_GetError();
            if ( isDeviceLossMessage(error) || holdsAny(lowercase(error), kOddRemovalReasons) )
            {
                return error;
            }
            return std::nullopt;
        };

        SDL_ClearError();
        SDL_GPUTransferBufferCreateInfo create{};
        create.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        create.size = 16;
        SDL_GPUTransferBuffer* const transfer = SDL_CreateGPUTransferBuffer(device, &create);
        if ( transfer == nullptr )
        {
            return answer();
        }
        SDL_ReleaseGPUTransferBuffer(device, transfer);

        // Vulkan can cut that buffer from memory it already has, without
        // asking the driver.
        SDL_ClearError();
        SDL_GPUCommandBuffer* const commands = SDL_AcquireGPUCommandBuffer(device);
        if ( commands == nullptr || !SDL_SubmitGPUCommandBuffer(commands) )
        {
            return answer();
        }
        return std::nullopt;
    }

    void abandonDevice(SDL_GPUDevice* device)
    {
        // Kept in reach, so a leak checker doesn't take it for a mistake.
        static auto* const abandoned = new std::vector<SDL_GPUDevice*>;
        abandoned->push_back(device);
    }

    void SdlGpuDevice::reportFailure(const char* call, const std::string& what)
    {
        const std::string error = SDL_GetError();
        const std::string text = std::format("{}: {}", what,
            error.empty() ? "SDL gave no reason" : error);
        if ( isDeviceLossMessage(error) )
        {
            markLost(call, text);
        }
        else if ( const std::optional<std::string> answer = askForDeviceLoss(m_device) )
        {
            markLost(call, std::format("{}; asked again: {}", text, *answer));
        }
        else
        {
            log::warning("render: {}: {}", call, text);
        }
    }

    bool SdlGpuDevice::lostSilently(const char* call)
    {
        const char* const error = SDL_GetError();
        if ( *error == '\0' || !isDeviceLossMessage(error) )
        {
            return false;
        }
        markLost(call, error);
        return true;
    }

    void SdlGpuDevice::release(SDL_GPUTransferBuffer* transfer)
    {
        if ( !isLost() )
        {
            SDL_ReleaseGPUTransferBuffer(m_device, transfer);
        }
    }

    void SdlGpuDevice::release(SDL_GPUFence* fence)
    {
        if ( !isLost() )
        {
            SDL_ReleaseGPUFence(m_device, fence);
        }
    }

    void SdlGpuDevice::release(SDL_GPUShader* shader)
    {
        if ( !isLost() )
        {
            SDL_ReleaseGPUShader(m_device, shader);
        }
    }

}
