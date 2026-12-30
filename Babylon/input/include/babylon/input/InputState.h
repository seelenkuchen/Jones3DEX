// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/platform/Event.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace babylon::input
{

    // The device class that produced the most recent input. Keyboard
    // includes the mouse: both share one prompt set.
    enum class DeviceClass : std::uint8_t
    {
        KeyboardMouse,
        Gamepad
    };

    // The last device the player used, as the last input event reported it.
    // A gamepad keeps the family of the pad that produced the event; a
    // keyboard or mouse event leaves that family as it was. Unknown is the
    // initial state and the family of a pad a backend could not identify.
    struct LastDevice
    {
        DeviceClass device = DeviceClass::KeyboardMouse;
        platform::GamepadType gamepadType = platform::GamepadType::Unknown;

        bool operator==(const LastDevice&) const = default;
    };

    // The input a game reads during one frame. Feed every platform event
    // through apply(), and call beginFrame() once at the start of each
    // frame, before applying that frame's events.
    //
    // Deterministic: the same events in the same order give the same state.
    // Not thread-safe.
    class InputState
    {
    public:
        // Clears what is per frame: pressed and released flags, mouse
        // motion and wheel sums. Positions, held keys and buttons, and
        // gamepad state carry over.
        void beginFrame();

        // Applies one event. Events that aren't input (window, quit) are
        // ignored, except WindowFocusChanged with focused == false, which
        // releases every held key and mouse button (each counts as released
        // this frame) so nothing sticks while another window has focus.
        // Key repeats don't change the state, and events for gamepads that
        // aren't connected are ignored.
        //
        // now is the caller's monotonic time and must not go backwards. It
        // debounces the last used device: after gamepad input, a key or mouse
        // button selects the keyboard and mouse only once a quarter second
        // has passed without gamepad input, and mouse motion must clear a
        // larger threshold than usual. A gamepad button or a stick past the
        // dead zone always selects the pad at once. Callers that only read
        // device state can omit now; it then counts as zero, so the last
        // device stays as it was after any gamepad input.
        void apply(const platform::Event& event,
            std::chrono::nanoseconds now = std::chrono::nanoseconds::zero());

        bool keyDown(platform::Key key) const;
        bool keyPressed(platform::Key key) const;     // went down during this frame
        bool keyReleased(platform::Key key) const;    // went up during this frame

        bool mouseButtonDown(platform::MouseButton button) const;
        bool mouseButtonPressed(platform::MouseButton button) const;
        bool mouseButtonReleased(platform::MouseButton button) const;

        float mouseX() const;       // last reported position, 0 before any motion
        float mouseY() const;
        float mouseDeltaX() const;  // sum of relative motion this frame
        float mouseDeltaY() const;
        // Sum of all relative motion since the state was created, never
        // cleared by beginFrame() or focus loss. Y is positive down, like
        // the individual events.
        double mouseTravelX() const;
        double mouseTravelY() const;
        // Sum of all horizontal wheel motion since the state was created,
        // never cleared by beginFrame() or focus loss. X is positive to the
        // right, like the individual events.
        double wheelTravelX() const;
        // Sum of all vertical wheel motion since the state was created, never
        // cleared by beginFrame() or focus loss. Y is positive away from the
        // user, like the individual events.
        double wheelTravelY() const;
        float wheelX() const;       // sum of wheel motion this frame
        float wheelY() const;

        // Connected gamepads in the order they connected.
        const std::vector<platform::GamepadId>& gamepads() const;
        bool gamepadButtonDown(platform::GamepadId gamepad, platform::GamepadButton button) const;
        float gamepadAxis(platform::GamepadId gamepad, platform::GamepadAxis axis) const;   // 0 for unknown pads

        // The device class of the most recent input, with the family of the
        // pad that produced it when that was a gamepad. Keys, mouse buttons
        // and a significant mouse move select the keyboard and mouse; a
        // gamepad button or a stick past the dead zone selects that pad.
        // Connecting a pad changes nothing until the player uses it. The
        // switch to the pad is immediate; the switch away from it waits for
        // the quiet time described at apply().
        LastDevice lastDevice() const;

    private:
        // One key or mouse button: the current state plus the transitions
        // of this frame. A key pressed and released within one frame ends up
        // pressed and released but not down.
        struct ButtonState
        {
            bool down = false;
            bool pressed = false;
            bool released = false;
        };

        // One connected gamepad's current state, indexed by the enums.
        // Buttons have no per-frame flags; disconnecting forgets the state.
        struct GamepadState
        {
            static constexpr std::size_t kButtonCount =
                static_cast<std::size_t>(platform::GamepadButton::DpadRight) + 1;
            static constexpr std::size_t kAxisCount =
                static_cast<std::size_t>(platform::GamepadAxis::RightTrigger) + 1;

            std::array<bool, kButtonCount> buttons = {};
            std::array<float, kAxisCount> axes = {};
        };

        // indexOfGamepad()'s answer for a pad that is not connected.
        static constexpr std::size_t kNoGamepad =
            std::numeric_limits<std::size_t>::max();

        // Applies one press or release edge. Only real transitions change
        // the state: a duplicate down or up leaves the flags as they are.
        static void applyPress(ButtonState& state, bool down);

        // Releases every held key and mouse button, counting each as
        // released this frame. Called when the focus is lost.
        void releaseAll();

        // Position of the pad in m_gamepads, or kNoGamepad.
        std::size_t indexOfGamepad(platform::GamepadId gamepad) const;

        // Records the device class of the most recent input. A gamepad
        // selects its own family and records now as its last input time;
        // the keyboard and mouse leave the family as it was.
        void useKeyboardMouse();
        void useGamepad(std::size_t index, std::chrono::nanoseconds now);

        // Indexed by the enums; entry 0 of m_keys is Key::Unknown, which
        // is never set. Keys and buttons outside their tables are ignored.
        std::array<ButtonState, static_cast<std::size_t>(platform::Key::Count)> m_keys = {};
        std::array<ButtonState, static_cast<std::size_t>(platform::MouseButton::X2) + 1>
            m_mouseButtons = {};

        float m_mouseX = 0.0f;
        float m_mouseY = 0.0f;
        float m_mouseDeltaX = 0.0f;
        float m_mouseDeltaY = 0.0f;
        double m_mouseTravelX = 0.0;
        double m_mouseTravelY = 0.0;
        double m_wheelTravelX = 0.0;
        double m_wheelTravelY = 0.0;
        float m_wheelX = 0.0f;
        float m_wheelY = 0.0f;

        // m_gamepadStates and m_gamepadTypes mirror m_gamepads entry for entry.
        std::vector<platform::GamepadId> m_gamepads;
        std::vector<GamepadState> m_gamepadStates;
        std::vector<platform::GamepadType> m_gamepadTypes;

        LastDevice m_lastDevice;

        // When the gamepad last produced input, and whether it ever has.
        // The quiet time after this point keeps a resting or passing mouse
        // from stealing the prompts back.
        std::chrono::nanoseconds m_lastGamepadTime = std::chrono::nanoseconds::zero();
        bool m_hasGamepadTime = false;
    };

}
