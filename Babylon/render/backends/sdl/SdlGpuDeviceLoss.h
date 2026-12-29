// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Telling a lost graphics device from an ordinary failure. SDL GPU has no
// call for that and no error codes; what it has is the text of SDL_GetError(),
// which quotes the driver's code: "vkQueueSubmit VK_ERROR_DEVICE_LOST" from
// Vulkan, "Could not create buffer! Error Code: <text> (0x887A0006)" from
// Direct3D 12, where <text> comes from Windows in the user's language.

#pragma once

#include <SDL3/SDL_gpu.h>

#include <optional>
#include <string>
#include <string_view>

namespace babylon::render::sdl
{

    // True when message, a text of SDL_GetError(), holds the code of a lost
    // device: VK_ERROR_DEVICE_LOST, or DXGI's DEVICE_REMOVED (0x887A0005),
    // DEVICE_HUNG (0x887A0006), DEVICE_RESET (0x887A0007) or
    // DRIVER_INTERNAL_ERROR (0x887A0020). Only the code counts, never the
    // words around it.
    bool isDeviceLossMessage(std::string_view message);

    // Asks a device that just failed whether it is lost, and returns what it
    // said if so. SDL doesn't always pass the code on: a failed present on
    // Direct3D 12 sets no error text at all, and on Vulkan a buffer or
    // texture that gets no memory hides the driver's code behind a text of
    // SDL's own. So this repeats two harmless calls that do quote it, a tiny
    // buffer and an empty submit. Neither waits for the GPU. Only for the
    // failure path; changes SDL_GetError().
    std::optional<std::string> askForDeviceLoss(SDL_GPUDevice* device);

    // Gives up device, which is lost, without another call to it, and keeps
    // it for the rest of the process. SDL_DestroyGPUDevice() and
    // SDL_ReleaseWindowFromGPUDevice() wait for the GPU without a time limit,
    // and both assume that everything before them worked.
    void abandonDevice(SDL_GPUDevice* device);

}
