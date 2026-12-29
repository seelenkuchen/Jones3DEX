// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Which texts of SDL_GetError() mean a lost device. They are built the way
// SDL 3.4.18 does: "<call> <VkResult>" for Vulkan, and "<text>! Error Code:
// <text from Windows> (0x%08X)" for Direct3D 12.

#include "../SdlGpuDeviceLoss.h"

#include <doctest.h>

#include <string_view>

using babylon::render::sdl::isDeviceLossMessage;

TEST_CASE("SDL's texts of a lost device are recognised")
{
    for ( const std::string_view message : {
        "vkQueueSubmit VK_ERROR_DEVICE_LOST",
        "vkDeviceWaitIdle VK_ERROR_DEVICE_LOST",
        // As a player's console showed it.
        "Could not create buffer!! Error Code: The GPU will not respond to more commands, most "
        "likely because the calling application submitted an invalid command. (0x887A0006)",
        "Failed to enqueue fence signal! Error Code: The GPU device instance has been suspended. "
        "Use GetDeviceRemovedReason to determine the appropriate action. (0x887A0005)",
        "Failed to close command list! Error Code: The GPU will not respond to more commands, most "
        "likely because some other application submitted invalid commands. (0x887A0007)",
        "Failed to map upload buffer! Error Code: The driver encountered a problem and was put into "
        "the device removed state. (0x887A0020)",
        // Windows answers in the user's language; German and Japanese stand
        // for the others here, not word for word what Windows says.
        "Could not create buffer!! Error Code: Die GPU antwortet auf keine weiteren Befehle, "
        "h\xC3\xB6" "chstwahrscheinlich weil von der aufrufenden Anwendung ein ung\xC3\xBCltiger "
        "Befehl gesendet wurde. (0x887A0006)",
        "Could not create texture! Error Code: GPU \xE3\x83\x87\xE3\x83\x90\xE3\x82\xA4\xE3\x82\xB9 "
        "(0x887A0005)",
        // Without any text, as SDL does it when Windows knows none, and with
        // the digits in lower case.
        "Could not create swapchain! Error Code: (0x887a0006)" } )
    {
        INFO(message);
        CHECK(isDeviceLossMessage(message));
    }
}

TEST_CASE("Other failures are not a lost device")
{
    for ( const std::string_view message : {
        "",
        "Parameter 'device' is invalid",
        "vkAllocateMemory VK_ERROR_OUT_OF_DEVICE_MEMORY",
        "vkQueuePresentKHR VK_ERROR_SURFACE_LOST_KHR",
        "vkAcquireNextImageKHR VK_ERROR_OUT_OF_DATE_KHR",
        "Could not create buffer! Error Code: Not enough memory resources are available to "
        "complete this operation. (0x8007000E)",
        "Could not create buffer! Error Code: The application made a call that is invalid. "
        "(0x887A0001)",
        "Could not create swapchain! Error Code: The Windows Desktop Window Manager is not "
        "available. (0x887A0022)",
        // The words without the code.
        "The GPU will not respond to more commands",
        "Error Code: device removed",
        // The code's digits, but not as the code.
        "0x887A0006", "(0x887A00060)" } )
    {
        INFO(message);
        CHECK_FALSE(isDeviceLossMessage(message));
    }
}
