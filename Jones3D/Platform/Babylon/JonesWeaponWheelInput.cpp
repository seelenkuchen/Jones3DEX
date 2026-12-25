// Added: the Babylon platform's weapon wheel input reader. It reads the live input state of the
// last pumped platform events, so the wheel runs on rendered frames without waiting for a tick.
// The button is held when any joystick control bound to WEAPONTOGGLE (a button, a D-pad
// direction or a trigger/axis) is active on any connected pad; the left stick comes from the pad
// whose bound control is held, else the first connected pad. Focus is the game's own activation
// state, the one JonesBabylon.c hands to JonesMain_OnAppActivate.
#include <Jones3D/Display/JonesWeaponWheel.h>

#include <Jones3D/Main/JonesMainSys.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylonEvents.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>

#include <std/General/stdControl.h>
#include <std/General/stdPlatform.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace
{
    // The DirectInput/XInput dead zones stdControlDevicesBabylon.cpp registers for sticks.
    constexpr float kLeftStickDeadzone  = 7849.0f / 32767.0f;
    constexpr float kRightStickDeadzone = 8689.0f / 32767.0f;

    constexpr size_t kNoPad = static_cast<size_t>(-1);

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

    bool PadButtonHeld(const babylon::input::InputState& rInput,
        babylon::platform::GamepadId gamepad, size_t joyNum)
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
                && sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE,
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
                && sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE,
                    STDCONTROL_JOYSTICK_GETPOV(joyNum, 0, dir)) )
            {
                return true;
            }
        }

        return false;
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
                ? kLeftStickDeadzone
                : kRightStickDeadzone;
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

    bool PadAxisHeld(const babylon::input::InputState& rInput,
        babylon::platform::GamepadId gamepad, size_t joyNum)
    {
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
                if ( sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE, base | polarity)
                    && AxisValueHeld(value, axisIndex, polarity) )
                {
                    return true;
                }
            }
        }

        return false;
    }
}

extern "C" void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->msecNow     = stdPlatform_GetTimeMsec();
    pOut->bButtonHeld = false;
    pOut->stickX      = 0.0f;
    pOut->stickY      = 0.0f;
    pOut->bFocused    = JonesMain_IsAppActive();

    stdBabylonEvents_Pump();
    const babylon::input::InputState& rInput = stdBabylonEvents_InputState();

    const std::vector<babylon::platform::GamepadId>& rPads = rInput.gamepads();
    const size_t numPads = std::min(rPads.size(),
        static_cast<size_t>(STDCONTROL_MAX_JOYSTICK_DEVICES));

    size_t heldPad = kNoPad;
    for ( size_t joyNum = 0; joyNum < numPads; ++joyNum )
    {
        if ( PadButtonHeld(rInput, rPads[joyNum], joyNum)
            || PadAxisHeld(rInput, rPads[joyNum], joyNum) )
        {
            pOut->bButtonHeld = true;
            if ( heldPad == kNoPad )
            {
                heldPad = joyNum;
            }
        }
    }

    if ( numPads > 0 )
    {
        // The pad that held the button is the one the player is using; otherwise the first pad
        // supplies the resting left stick position, which reads as centred anyway. The right
        // stick stays free for the camera.
        const size_t stickPad = heldPad != kNoPad ? heldPad : 0u;
        pOut->stickX = std::clamp(rInput.gamepadAxis(rPads[stickPad],
            babylon::platform::GamepadAxis::LeftX), -1.0f, 1.0f);
        pOut->stickY = -std::clamp(rInput.gamepadAxis(rPads[stickPad],
            babylon::platform::GamepadAxis::LeftY), -1.0f, 1.0f);
    }
}
