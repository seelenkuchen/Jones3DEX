// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "../SdlSteamInput.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_scancode.h>

#include <doctest.h>

#include <cstdint>
#include <optional>
#include <unordered_set>

namespace
{
    using babylon::platform::sdl::isSteamInputEcho;
    using babylon::platform::sdl::isSteamPadActivity;
    using babylon::platform::sdl::kSteamEchoWindowNs;

    // A zeroed SDL_Event with one type, so each case only sets the fields
    // the check reads.
    SDL_Event sdlEvent(const SDL_EventType type)
    {
        SDL_Event event = {};
        event.type = type;
        return event;
    }

    // SDL timestamps are nanoseconds since the subsystem started.
    constexpr std::uint64_t seconds(std::uint64_t value)
    {
        return value * 1'000'000'000;
    }
}

TEST_CASE("Steam pad activity is a button, a moved axis or the touchpad")
{
    CHECK(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN), 0));
    CHECK(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_BUTTON_UP), 0));

    SDL_Event event = sdlEvent(SDL_EVENT_GAMEPAD_AXIS_MOTION);
    event.gaxis.axis = SDL_GAMEPAD_AXIS_LEFTX;

    // A stick past the deadzone that changed since the last event is play.
    event.gaxis.value = 12000;
    CHECK(isSteamPadActivity(event, 0));

    // Inside the deadzone it is rest, even when the value moved a little.
    event.gaxis.value = 1000;
    CHECK_FALSE(isSteamPadActivity(event, 0));

    // The same value again is a held or resting axis, not a new move.
    event.gaxis.value = 12000;
    CHECK_FALSE(isSteamPadActivity(event, 12000));

    // Triggers rest at -32768, so only a positive pull past the deadzone
    // counts.
    event.gaxis.axis = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
    event.gaxis.value = -32768;
    CHECK_FALSE(isSteamPadActivity(event, -32768));
    event.gaxis.value = 9000;
    CHECK(isSteamPadActivity(event, -32768));
    event.gaxis.value = 2000;
    CHECK_FALSE(isSteamPadActivity(event, 9000));

    // Touchpad down, motion and up are all play.
    CHECK(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN), 0));
    CHECK(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION), 0));
    CHECK(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_TOUCHPAD_UP), 0));
}

TEST_CASE("Sensors, battery and connection events never count as play")
{
    CHECK_FALSE(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_SENSOR_UPDATE), 0));
    CHECK_FALSE(isSteamPadActivity(sdlEvent(SDL_EVENT_JOYSTICK_BATTERY_UPDATED), 0));
    CHECK_FALSE(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_ADDED), 0));
    CHECK_FALSE(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_REMOVED), 0));
    CHECK_FALSE(isSteamPadActivity(sdlEvent(SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED), 0));

    // A keyboard event is not pad activity either.
    CHECK_FALSE(isSteamPadActivity(sdlEvent(SDL_EVENT_KEY_DOWN), 0));
}

TEST_CASE("Steam's keyboard echo is dropped in the batch and for 0.3 s after")
{
    const std::unordered_set<int> noScancodes;
    const std::unordered_set<int> noButtons;
    const std::uint64_t activity = seconds(5);

    SDL_Event keyDown = sdlEvent(SDL_EVENT_KEY_DOWN);
    keyDown.key.scancode = SDL_SCANCODE_A;

    // The same batch as pad input is always an echo.
    CHECK(isSteamInputEcho(keyDown, std::nullopt, true, noScancodes, noButtons));

    // Within the window after pad input it is an echo; half a second later
    // it is a real key.
    keyDown.common.timestamp = activity + 200'000'000;
    CHECK(isSteamInputEcho(keyDown, activity, false, noScancodes, noButtons));
    keyDown.common.timestamp = activity + 500'000'000;
    CHECK_FALSE(isSteamInputEcho(keyDown, activity, false, noScancodes, noButtons));

    // The window ends at 0.3 s.
    keyDown.common.timestamp = activity + kSteamEchoWindowNs;
    CHECK(isSteamInputEcho(keyDown, activity, false, noScancodes, noButtons));
    keyDown.common.timestamp = activity + kSteamEchoWindowNs + 1;
    CHECK_FALSE(isSteamInputEcho(keyDown, activity, false, noScancodes, noButtons));

    // Text input, motion and the wheel follow the same timing.
    CHECK(isSteamInputEcho(sdlEvent(SDL_EVENT_TEXT_INPUT), std::nullopt, true,
        noScancodes, noButtons));
    CHECK(isSteamInputEcho(sdlEvent(SDL_EVENT_MOUSE_MOTION), std::nullopt, true,
        noScancodes, noButtons));
    CHECK(isSteamInputEcho(sdlEvent(SDL_EVENT_MOUSE_WHEEL), std::nullopt, true,
        noScancodes, noButtons));

    // Events that are not keyboard or mouse input are never an echo.
    CHECK_FALSE(isSteamInputEcho(sdlEvent(SDL_EVENT_QUIT), std::nullopt, true,
        noScancodes, noButtons));
    CHECK_FALSE(isSteamInputEcho(sdlEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN), std::nullopt, true,
        noScancodes, noButtons));
}

TEST_CASE("A dropped down drops its up, a delivered down keeps it")
{
    const std::unordered_set<int> noScancodes;
    const std::unordered_set<int> noButtons;
    const std::unordered_set<int> droppedScancodes{ SDL_SCANCODE_A };
    const std::unordered_set<int> droppedButtons{ SDL_BUTTON_LEFT };

    // The echo key-down above was dropped in its batch; its up follows it,
    // even long after the window has closed.
    SDL_Event keyUp = sdlEvent(SDL_EVENT_KEY_UP);
    keyUp.key.scancode = SDL_SCANCODE_A;
    keyUp.common.timestamp = seconds(60);
    CHECK(isSteamInputEcho(keyUp, seconds(5), false, droppedScancodes, noButtons));

    // An up whose down was delivered is never dropped, not even in the same
    // batch as pad input or inside the window.
    keyUp.key.scancode = SDL_SCANCODE_B;
    keyUp.common.timestamp = seconds(5) + 100'000'000;
    CHECK_FALSE(isSteamInputEcho(keyUp, seconds(5), false, droppedScancodes, noButtons));
    CHECK_FALSE(isSteamInputEcho(keyUp, std::nullopt, true, droppedScancodes, noButtons));
    CHECK_FALSE(isSteamInputEcho(keyUp, std::nullopt, false, noScancodes, noButtons));

    // The same holds for a mouse button.
    SDL_Event buttonUp = sdlEvent(SDL_EVENT_MOUSE_BUTTON_UP);
    buttonUp.button.button = SDL_BUTTON_LEFT;
    buttonUp.common.timestamp = seconds(60);
    CHECK(isSteamInputEcho(buttonUp, seconds(5), false, noScancodes, droppedButtons));

    buttonUp.button.button = SDL_BUTTON_RIGHT;
    buttonUp.common.timestamp = seconds(5) + 100'000'000;
    CHECK_FALSE(isSteamInputEcho(buttonUp, seconds(5), false, noScancodes, droppedButtons));
    CHECK_FALSE(isSteamInputEcho(buttonUp, std::nullopt, true, noScancodes, droppedButtons));

    // Without any pad activity nothing is dropped, whatever the event.
    SDL_Event keyDown = sdlEvent(SDL_EVENT_KEY_DOWN);
    keyDown.key.scancode = SDL_SCANCODE_A;
    CHECK_FALSE(isSteamInputEcho(keyDown, std::nullopt, false, noScancodes, noButtons));
}
