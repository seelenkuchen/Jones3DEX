// Added: the Babylon platform's weapon slots input reader. It reads the live InputState of the
// last pumped platform events, like the weapon wheel's reader, and reports whether any joystick
// control bound to previous weapon, next weapon, health or lighter toggle is held on any
// connected pad.
#include <Jones3D/Display/JonesWeaponSlotsGame.h>

#include <Jones3D/Main/JonesMainSys.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylonEvents.h>

#include <Jones3D/Platform/Babylon/JonesPadControl.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>

#include <std/General/stdControl.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

extern "C" void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->bLeftHeld    = false;
    pOut->bRightHeld   = false;
    pOut->bHealthHeld  = false;
    pOut->bLighterHeld = false;
    pOut->bFocused     = JonesMain_IsAppActive();

    stdBabylonEvents_Pump();
    const babylon::input::InputState& rInput = stdBabylonEvents_InputState();
    const std::vector<babylon::platform::GamepadId>& rPads = rInput.gamepads();
    const size_t numPads = std::min(rPads.size(),
        static_cast<size_t>(STDCONTROL_MAX_JOYSTICK_DEVICES));

    for ( size_t joyNum = 0; joyNum < numPads; ++joyNum )
    {
        if ( JonesPadControl_IsHeld(rInput, rPads[joyNum], joyNum,
                SITHCONTROL_PREVWEAPON) )
        {
            pOut->bLeftHeld = true;
        }
        if ( JonesPadControl_IsHeld(rInput, rPads[joyNum], joyNum,
                SITHCONTROL_NEXTWEAPON) )
        {
            pOut->bRightHeld = true;
        }
        if ( JonesPadControl_IsHeld(rInput, rPads[joyNum], joyNum,
                SITHCONTROL_HEALTH) )
        {
            pOut->bHealthHeld = true;
        }
        if ( JonesPadControl_IsHeld(rInput, rPads[joyNum], joyNum,
                SITHCONTROL_LIGHTERTOGGLE) )
        {
            pOut->bLighterHeld = true;
        }
    }
}
