// Added: the Babylon platform's weapon wheel input reader. It reads the live input state of the
// last pumped platform events, so the wheel runs on rendered frames without waiting for a tick.
// The button is held when any joystick control bound to WEAPONTOGGLE (a button, a D-pad
// direction or a trigger/axis) is active on any connected pad; the left stick comes from the pad
// whose bound control is held, else the first connected pad. Q comes from the keyboard, the
// Health key from any keyboard key bound to HEALTH, and the set button from the right mouse
// button. The mouse motion and wheel notches are the change in the state's total travel since
// the previous read, so motion survives the per-tick beginFrame and is reported once; wheel
// fractions stay for the next read. Focus is the game's own activation state, the one
// JonesBabylon.c hands to JonesMain_OnAppActivate.
#include <Jones3D/Display/JonesWeaponWheel.h>

#include <Jones3D/Main/JonesMainSys.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylonEvents.h>

#include <Jones3D/Platform/Babylon/JonesKeyboardControl.h>
#include <Jones3D/Platform/Babylon/JonesPadControl.h>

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
    double g_lastMouseTravelX;
    double g_lastMouseTravelY;
    bool   g_hasMouseTravel;
    double g_lastWheelTravelY;
    double g_wheelRemainder;
    bool   g_hasWheelTravel;
}

extern "C" void JonesWeaponWheelInput_Reset(void)
{
    g_hasMouseTravel = false;
    g_hasWheelTravel = false;
    g_wheelRemainder = 0.0;
}

extern "C" void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->msecNow        = stdPlatform_GetTimeMsec();
    pOut->bButtonHeld    = false;
    pOut->bKeyHeld       = false;
    pOut->bHealthKeyHeld = false;
    pOut->bSetButtonHeld = false;
    pOut->pageSteps      = 0;
    pOut->stickX         = 0.0f;
    pOut->stickY         = 0.0f;
    pOut->mouseDeltaX    = 0.0;
    pOut->mouseDeltaY    = 0.0;
    pOut->bFocused       = JonesMain_IsAppActive();

    stdBabylonEvents_Pump();
    const babylon::input::InputState& rInput = stdBabylonEvents_InputState();

    pOut->bKeyHeld       = rInput.keyDown(babylon::platform::Key::Q);
    pOut->bHealthKeyHeld = JonesKeyboardControl_IsHeld(rInput, SITHCONTROL_HEALTH);
    pOut->bSetButtonHeld = rInput.mouseButtonDown(babylon::platform::MouseButton::Right);

    // Added: the mouse motion since the previous read. The state keeps its total travel across
    // beginFrame; a reset drops the unread motion, so its first read reports none.
    const double travelX = rInput.mouseTravelX();
    const double travelY = rInput.mouseTravelY();
    if ( g_hasMouseTravel )
    {
        pOut->mouseDeltaX = travelX - g_lastMouseTravelX;
        pOut->mouseDeltaY = -(travelY - g_lastMouseTravelY); // event Y is down, the wheel's Y is up
    }
    g_lastMouseTravelX = travelX;
    g_lastMouseTravelY = travelY;
    g_hasMouseTravel   = true;

    // Added: the whole wheel notches since the previous read; fractions stay for the next read
    // and a reset drops the unread motion. The state keeps its wheel total across beginFrame.
    const double wheelTravelY = rInput.wheelTravelY();
    if ( g_hasWheelTravel && std::isfinite(wheelTravelY) )
    {
        g_wheelRemainder += wheelTravelY - g_lastWheelTravelY;
    }
    g_lastWheelTravelY = wheelTravelY;
    g_hasWheelTravel   = true;
    const double wholeSteps = g_wheelRemainder < 0.0
        ? std::ceil(g_wheelRemainder) : std::floor(g_wheelRemainder);
    if ( std::isfinite(wholeSteps) )
    {
        pOut->pageSteps = static_cast<int>(wholeSteps);
        g_wheelRemainder -= wholeSteps;
    }
    else
    {
        g_wheelRemainder = 0.0;
    }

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
