// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "SdlSteamInput.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <cstdint>
#include <optional>
#include <unordered_set>

namespace babylon::platform::sdl
{

    bool isSteamPadActivity(const SDL_Event& event, Sint16 previousAxisValue)
    {
        switch ( event.type )
        {
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
            case SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN:
            case SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION:
            case SDL_EVENT_GAMEPAD_TOUCHPAD_UP:
                return true;

            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            {
                const Sint16 value = event.gaxis.value;
                if ( value == previousAxisValue )
                {
                    return false;   // resting or held still, not playing
                }
                switch ( event.gaxis.axis )
                {
                    case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:
                    case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:
                        // Triggers rest at -32768 (or 0), so only a positive
                        // value past the deadzone is a pull.
                        return value > kSteamTriggerDeadzone;
                    default:
                        return value < -kSteamStickDeadzone
                            || value > kSteamStickDeadzone;
                }
            }

            default:
                // Sensors (gyro and accelerometer), battery, connection and
                // everything else are not the player using the pad.
                return false;
        }
    }

    bool isSteamInputEcho(const SDL_Event& event,
        std::optional<std::uint64_t> latestActivityNs, bool sameBatchAsActivity,
        const std::unordered_set<int>& droppedScancodes,
        const std::unordered_set<int>& droppedButtons)
    {
        // An up follows its down: it is Steam's echo only when the down was
        // already dropped, whatever the time. An up whose down was delivered
        // is never dropped, so no key sticks.
        if ( event.type == SDL_EVENT_KEY_UP )
        {
            return droppedScancodes.contains(event.key.scancode);
        }
        if ( event.type == SDL_EVENT_MOUSE_BUTTON_UP )
        {
            return droppedButtons.contains(event.button.button);
        }

        switch ( event.type )
        {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_TEXT_INPUT:
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_WHEEL:
                break;
            default:
                return false;   // not keyboard or mouse input
        }

        if ( sameBatchAsActivity )
        {
            return true;
        }
        if ( !latestActivityNs.has_value() )
        {
            return false;
        }
        const std::uint64_t timestamp = event.common.timestamp;
        return timestamp >= *latestActivityNs
            && timestamp - *latestActivityNs <= kSteamEchoWindowNs;
    }

}
