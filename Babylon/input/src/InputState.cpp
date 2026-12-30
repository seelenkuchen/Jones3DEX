// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/input/InputState.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <variant>

namespace babylon::input
{
namespace
{

    // std::visit helper: combines lambdas into one overload set, one per
    // event kind of platform::Event.
    template <typename... Functions>
    struct Overloaded : Functions...
    {
        using Functions::operator()...;
    };

    template <typename... Functions>
    Overloaded(Functions...) -> Overloaded<Functions...>;

    // A stick past this magnitude counts as the player using the pad, the
    // same dead zone the ui uses for focus. A mouse move smaller than this,
    // in either axis, is noise from a resting mouse and keeps the last
    // device as it was.
    constexpr float kDeviceAxisThreshold = 0.5f;
    constexpr float kDeviceMouseMotion = 1.0f;

    // Once a pad has been used, a mouse move has to clear this larger
    // threshold to take the prompts back, and no keyboard or mouse input
    // switches the device until the pad has been quiet this long.
    constexpr float kDeviceMouseMotionAfterGamepad = kDeviceMouseMotion * 3.0f;
    constexpr std::chrono::nanoseconds kDeviceSwitchQuietTime{250'000'000};

    bool quietAfterGamepad(bool hasGamepadTime, std::chrono::nanoseconds lastGamepadTime,
        std::chrono::nanoseconds now)
    {
        return !hasGamepadTime || now - lastGamepadTime >= kDeviceSwitchQuietTime;
    }

}

    void InputState::beginFrame()
    {
        for ( ButtonState& state : m_keys )
        {
            state.pressed = false;
            state.released = false;
        }
        for ( ButtonState& state : m_mouseButtons )
        {
            state.pressed = false;
            state.released = false;
        }
        m_mouseDeltaX = 0.0f;
        m_mouseDeltaY = 0.0f;
        m_wheelX = 0.0f;
        m_wheelY = 0.0f;
    }

    void InputState::apply(const platform::Event& event, std::chrono::nanoseconds now)
    {
        std::visit(Overloaded {
            [this, now](const platform::KeyChanged& changed)
            {
                if ( quietAfterGamepad(m_hasGamepadTime, m_lastGamepadTime, now) )
                {
                    useKeyboardMouse();
                }
                // Unknown carries no state, and repeats never change it.
                const std::size_t index = static_cast<std::size_t>(changed.key);
                if ( changed.repeat || changed.key == platform::Key::Unknown
                    || index >= m_keys.size() )
                {
                    return;
                }
                applyPress(m_keys[index], changed.down);
            },
            [this, now](const platform::MouseButtonChanged& changed)
            {
                if ( quietAfterGamepad(m_hasGamepadTime, m_lastGamepadTime, now) )
                {
                    useKeyboardMouse();
                }
                const std::size_t index = static_cast<std::size_t>(changed.button);
                if ( index >= m_mouseButtons.size() )
                {
                    return;
                }
                applyPress(m_mouseButtons[index], changed.down);
            },
            [this, now](const platform::MouseMoved& moved)
            {
                const float threshold = m_lastDevice.device == DeviceClass::Gamepad
                    ? kDeviceMouseMotionAfterGamepad
                    : kDeviceMouseMotion;
                if ( (std::abs(moved.dx) >= threshold || std::abs(moved.dy) >= threshold)
                    && quietAfterGamepad(m_hasGamepadTime, m_lastGamepadTime, now) )
                {
                    useKeyboardMouse();
                }
                m_mouseX = moved.x;
                m_mouseY = moved.y;
                m_mouseDeltaX += moved.dx;
                m_mouseDeltaY += moved.dy;
                m_mouseTravelX += moved.dx;
                m_mouseTravelY += moved.dy;
            },
            [this](const platform::MouseWheelMoved& moved)
            {
                m_wheelX += moved.dx;
                m_wheelY += moved.dy;
                m_wheelTravelX += moved.dx;
                m_wheelTravelY += moved.dy;
            },
            [this](const platform::GamepadConnected& connected)
            {
                // Id 0 means "no gamepad"; a repeat connection is ignored.
                if ( connected.gamepad == 0 || indexOfGamepad(connected.gamepad) != kNoGamepad )
                {
                    return;
                }
                m_gamepads.push_back(connected.gamepad);
                m_gamepadStates.push_back(GamepadState{});
                m_gamepadTypes.push_back(connected.type);
            },
            [this](const platform::GamepadDisconnected& disconnected)
            {
                const std::size_t index = indexOfGamepad(disconnected.gamepad);
                if ( index == kNoGamepad )
                {
                    return;
                }
                m_gamepads.erase(m_gamepads.begin() + static_cast<std::ptrdiff_t>(index));
                m_gamepadStates.erase(m_gamepadStates.begin() + static_cast<std::ptrdiff_t>(index));
                m_gamepadTypes.erase(m_gamepadTypes.begin() + static_cast<std::ptrdiff_t>(index));
            },
            [this, now](const platform::GamepadButtonChanged& changed)
            {
                const std::size_t pad = indexOfGamepad(changed.gamepad);
                const std::size_t button = static_cast<std::size_t>(changed.button);
                if ( pad == kNoGamepad || button >= GamepadState::kButtonCount )
                {
                    return;
                }
                m_gamepadStates[pad].buttons[button] = changed.down;
                useGamepad(pad, now);
            },
            [this, now](const platform::GamepadAxisMoved& moved)
            {
                const std::size_t pad = indexOfGamepad(moved.gamepad);
                const std::size_t axis = static_cast<std::size_t>(moved.axis);
                if ( pad == kNoGamepad || axis >= GamepadState::kAxisCount )
                {
                    return;
                }
                m_gamepadStates[pad].axes[axis] = moved.value;
                if ( std::abs(moved.value) >= kDeviceAxisThreshold )
                {
                    useGamepad(pad, now);
                }
            },
            // Losing the focus releases what is held, so nothing sticks
            // while another window has the keyboard.
            [this](const platform::WindowFocusChanged& changed)
            {
                if ( !changed.focused )
                {
                    releaseAll();
                }
            },
            // The remaining events carry no input.
            [](const platform::QuitRequested&) {},
            [](const platform::WindowCloseRequested&) {},
            [](const platform::WindowResized&) {},
            [](const platform::TextInput&) {},
        }, event);
    }

    bool InputState::keyDown(platform::Key key) const
    {
        const std::size_t index = static_cast<std::size_t>(key);
        return index < m_keys.size() && m_keys[index].down;
    }

    bool InputState::keyPressed(platform::Key key) const
    {
        const std::size_t index = static_cast<std::size_t>(key);
        return index < m_keys.size() && m_keys[index].pressed;
    }

    bool InputState::keyReleased(platform::Key key) const
    {
        const std::size_t index = static_cast<std::size_t>(key);
        return index < m_keys.size() && m_keys[index].released;
    }

    bool InputState::mouseButtonDown(platform::MouseButton button) const
    {
        const std::size_t index = static_cast<std::size_t>(button);
        return index < m_mouseButtons.size() && m_mouseButtons[index].down;
    }

    bool InputState::mouseButtonPressed(platform::MouseButton button) const
    {
        const std::size_t index = static_cast<std::size_t>(button);
        return index < m_mouseButtons.size() && m_mouseButtons[index].pressed;
    }

    bool InputState::mouseButtonReleased(platform::MouseButton button) const
    {
        const std::size_t index = static_cast<std::size_t>(button);
        return index < m_mouseButtons.size() && m_mouseButtons[index].released;
    }

    float InputState::mouseX() const
    {
        return m_mouseX;
    }

    float InputState::mouseY() const
    {
        return m_mouseY;
    }

    float InputState::mouseDeltaX() const
    {
        return m_mouseDeltaX;
    }

    float InputState::mouseDeltaY() const
    {
        return m_mouseDeltaY;
    }

    double InputState::mouseTravelX() const
    {
        return m_mouseTravelX;
    }

    double InputState::mouseTravelY() const
    {
        return m_mouseTravelY;
    }

    double InputState::wheelTravelX() const
    {
        return m_wheelTravelX;
    }

    double InputState::wheelTravelY() const
    {
        return m_wheelTravelY;
    }

    float InputState::wheelX() const
    {
        return m_wheelX;
    }

    float InputState::wheelY() const
    {
        return m_wheelY;
    }

    const std::vector<platform::GamepadId>& InputState::gamepads() const
    {
        return m_gamepads;
    }

    bool InputState::gamepadButtonDown(platform::GamepadId gamepad,
        platform::GamepadButton button) const
    {
        const std::size_t pad = indexOfGamepad(gamepad);
        const std::size_t index = static_cast<std::size_t>(button);
        if ( pad == kNoGamepad || index >= GamepadState::kButtonCount )
        {
            return false;
        }
        return m_gamepadStates[pad].buttons[index];
    }

    float InputState::gamepadAxis(platform::GamepadId gamepad, platform::GamepadAxis axis) const
    {
        const std::size_t pad = indexOfGamepad(gamepad);
        const std::size_t index = static_cast<std::size_t>(axis);
        if ( pad == kNoGamepad || index >= GamepadState::kAxisCount )
        {
            return 0.0f;
        }
        return m_gamepadStates[pad].axes[index];
    }

    LastDevice InputState::lastDevice() const
    {
        return m_lastDevice;
    }

    void InputState::useKeyboardMouse()
    {
        m_lastDevice.device = DeviceClass::KeyboardMouse;
    }

    void InputState::useGamepad(std::size_t index, std::chrono::nanoseconds now)
    {
        if ( index >= m_gamepadTypes.size() )
        {
            return;
        }
        m_lastGamepadTime = now;
        m_hasGamepadTime = true;
        m_lastDevice.device = DeviceClass::Gamepad;
        m_lastDevice.gamepadType = m_gamepadTypes[index];
    }

    void InputState::applyPress(ButtonState& state, bool down)
    {
        if ( down )
        {
            if ( !state.down )
            {
                state.down = true;
                state.pressed = true;
            }
        }
        else if ( state.down )
        {
            state.down = false;
            state.released = true;
        }
    }

    void InputState::releaseAll()
    {
        for ( ButtonState& state : m_keys )
        {
            if ( state.down )
            {
                state.down = false;
                state.released = true;
            }
        }
        for ( ButtonState& state : m_mouseButtons )
        {
            if ( state.down )
            {
                state.down = false;
                state.released = true;
            }
        }
    }

    std::size_t InputState::indexOfGamepad(platform::GamepadId gamepad) const
    {
        const auto found = std::find(m_gamepads.begin(), m_gamepads.end(), gamepad);
        if ( found == m_gamepads.end() )
        {
            return kNoGamepad;
        }
        return static_cast<std::size_t>(found - m_gamepads.begin());
    }

}
