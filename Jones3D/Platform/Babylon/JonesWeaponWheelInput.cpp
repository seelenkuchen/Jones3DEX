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

#include <Jones3D/Platform/Babylon/JonesPadControl.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>

#include <std/General/stdControl.h>
#include <std/General/stdPlatform.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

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

    constexpr size_t kNoPad = static_cast<size_t>(-1);
    size_t heldPad = kNoPad;
    for ( size_t joyNum = 0; joyNum < numPads; ++joyNum )
    {
        if ( JonesPadControl_IsHeld(rInput, rPads[joyNum], joyNum,
                SITHCONTROL_WEAPONTOGGLE) )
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
