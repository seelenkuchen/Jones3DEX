// Added: shared pad-control queries for the weapon wheel and assigned-slots input readers; see
// JonesPadControl.h.
#include <Jones3D/Platform/Babylon/JonesPadControl.h>

#include <std/General/stdControl.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
    // The DirectInput/XInput dead zones stdControlDevicesBabylon.cpp registers for sticks.
    constexpr float kLeftStickDeadzone  = 7849.0f / 32767.0f;
    constexpr float kRightStickDeadzone = 8689.0f / 32767.0f;

    float ApplyDeadzone(float value, float deadzone)
    {
        const float magnitude = std::fabs(value);
        if ( magnitude < deadzone )
        {
            return 0.0f;
        }

        const float sign = value < 0.0f ? -1.0f : 1.0f;
        return sign * (magnitude - deadzone) / (1.0f - deadzone);
    }

    bool AxisValueHeld(float value, size_t axisIndex, size_t polarity)
    {
        float scaled = value;
        if ( axisIndex == STDCONTROL_JOYSTICK_AXIS_Z || axisIndex == STDCONTROL_JOYSTICK_AXIS_RZ )
        {
            scaled = std::clamp(value, 0.0f, 1.0f);
        }
        else
        {
            const float deadzone = (axisIndex == STDCONTROL_JOYSTICK_AXIS_X
                || axisIndex == STDCONTROL_JOYSTICK_AXIS_Y)
                ? kLeftStickDeadzone : kRightStickDeadzone;
            scaled = ApplyDeadzone(std::clamp(value, -1.0f, 1.0f), deadzone);
        }

        if ( polarity == STDCONTROL_AID_POSITIVE_AXIS )
        {
            return scaled > 0.25f;
        }
        if ( polarity == STDCONTROL_AID_NEGATIVE_AXIS )
        {
            return scaled < -0.25f;
        }
        return std::fabs(scaled) > 0.25f;
    }

    // The Babylon axis of an engine joystick axis index.
    bool GamepadAxisFromEngineAxis(size_t axisIndex, babylon::platform::GamepadAxis* pAxis)
    {
        using babylon::platform::GamepadAxis;
        switch ( axisIndex )
        {
            case STDCONTROL_JOYSTICK_AXIS_X:  *pAxis = GamepadAxis::LeftX;        return true;
            case STDCONTROL_JOYSTICK_AXIS_Y:  *pAxis = GamepadAxis::LeftY;        return true;
            case STDCONTROL_JOYSTICK_AXIS_Z:  *pAxis = GamepadAxis::LeftTrigger;  return true;
            case STDCONTROL_JOYSTICK_AXIS_RX: *pAxis = GamepadAxis::RightX;       return true;
            case STDCONTROL_JOYSTICK_AXIS_RY: *pAxis = GamepadAxis::RightY;       return true;
            case STDCONTROL_JOYSTICK_AXIS_RZ: *pAxis = GamepadAxis::RightTrigger; return true;
            default:                          return false;
        }
    }
}

bool JonesPadControl_IsHeld(const babylon::input::InputState& rInput,
    babylon::platform::GamepadId gamepad, std::size_t joyNum, SithControlFunction keyId)
{
    using babylon::platform::GamepadButton;

    static const babylon::platform::GamepadButton aButtons[] =
    {
        GamepadButton::South,
        GamepadButton::East,
        GamepadButton::West,
        GamepadButton::North,
        GamepadButton::LeftShoulder,
        GamepadButton::RightShoulder,
        GamepadButton::Back,
        GamepadButton::Start,
        GamepadButton::LeftStick,
        GamepadButton::RightStick,
        GamepadButton::Guide,
    };
    for ( size_t i = 0; i < sizeof(aButtons) / sizeof(aButtons[0]); ++i )
    {
        if ( rInput.gamepadButtonDown(gamepad, aButtons[i])
            && sithControl_IsJoystickControlBound(keyId,
                STDCONTROL_JOYSTICK_GETBUTTON(joyNum, i)) )
        {
            return true;
        }
    }

    static const babylon::platform::GamepadButton aDpad[] =
    {
        GamepadButton::DpadLeft,
        GamepadButton::DpadUp,
        GamepadButton::DpadRight,
        GamepadButton::DpadDown,
    };
    for ( size_t dir = 0; dir < sizeof(aDpad) / sizeof(aDpad[0]); ++dir )
    {
        if ( rInput.gamepadButtonDown(gamepad, aDpad[dir])
            && sithControl_IsJoystickControlBound(keyId,
                STDCONTROL_JOYSTICK_GETPOV(joyNum, 0, dir)) )
        {
            return true;
        }
    }

    for ( size_t axisIndex = 0; axisIndex < STDCONTROL_JOYSTICK_NUMAXES; ++axisIndex )
    {
        babylon::platform::GamepadAxis axis;
        if ( !GamepadAxisFromEngineAxis(axisIndex, &axis) )
        {
            continue;
        }

        const float value = rInput.gamepadAxis(gamepad, axis);
        const size_t base = STDCONTROL_GET_JOYSTICK_AXIS(joyNum, axisIndex);
        static const size_t aPolarities[] =
        {
            0u,
            STDCONTROL_AID_POSITIVE_AXIS,
            STDCONTROL_AID_NEGATIVE_AXIS,
        };
        for ( size_t polarity : aPolarities )
        {
            if ( sithControl_IsJoystickControlBound(keyId, base | polarity)
                && AxisValueHeld(value, axisIndex, polarity) )
            {
                return true;
            }
        }
    }

    return false;
}
