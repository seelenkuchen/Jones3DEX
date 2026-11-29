// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the SDL platform backend: the decision helpers that keep
// Steam's keyboard and mouse echo of a Steam Controller out of the event
// queue. They are pure, so the tests can drive them with hand-made SDL_Event
// values and no device. This header is not installed and not part of the
// module's public interface.

#pragma once

#include <SDL3/SDL_events.h>

#include <cstdint>
#include <optional>
#include <unordered_set>

namespace babylon::platform::sdl
{

    // How long after the latest Steam Controller activity keyboard and mouse
    // input is still taken for Steam's emulation of the pad. SDL timestamps
    // are nanoseconds.
    inline constexpr std::uint64_t kSteamEchoWindowNs = 300'000'000;

    // A stick counts as moved past |value| > 8000 of 32767 and a trigger past
    // value > 4000; a value inside either range is rest, not playing.
    inline constexpr Sint16 kSteamStickDeadzone = 8000;
    inline constexpr Sint16 kSteamTriggerDeadzone = 4000;

    // True when the gamepad event shows the player using the pad: a button
    // down or up, a touchpad down, motion or up, or an axis move past its
    // deadzone that differs from previousAxisValue. The comparison keeps a
    // resting or held axis from counting again and again. Sensor, battery and
    // connection events never count. previousAxisValue is that axis's last raw
    // value and is ignored for every other event.
    bool isSteamPadActivity(const SDL_Event& event, Sint16 previousAxisValue);

    // True when the keyboard or mouse event is Steam's echo of pad input: it
    // is in the same poll batch as pad activity, or it arrives within
    // kSteamEchoWindowNs of latestActivity, while a Steam pad is connected.
    // A key or mouse button up is dropped only when its down was dropped (its
    // code is in droppedScancodes or droppedButtons); an up whose down was
    // delivered is never dropped, so no key sticks. Motion, wheel and text
    // input have no down to match and follow the timing alone.
    bool isSteamInputEcho(const SDL_Event& event,
        std::optional<std::uint64_t> latestActivityNs, bool sameBatchAsActivity,
        const std::unordered_set<int>& droppedScancodes,
        const std::unordered_set<int>& droppedButtons);

}
