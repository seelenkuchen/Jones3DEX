// Added: the Babylon platform's new inventory row input reader; see JonesItemRowDeviceInput.h. It
// reads the live InputState of the pumped platform events once per rendered frame, like the
// weapon wheel's reader. Mouse wheel notches use the state's total travel so they survive the
// per-tick beginFrame; the pointer position is converted from window pixels to the 480-high HUD
// canvas. Left/right mouse presses are reported once on the press edge. The pointer is freed
// through the shared mouse-capture decision while the row is open.
#include <Jones3D/Display/JonesItemRowDeviceInput.h>

#include <Jones3D/Main/JonesMainSys.h>
#include <Jones3D/Platform/Babylon/JonesKeyboardControl.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/Babylon/stdBabylonMouseCapture.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdPlatform.h>

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Window.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace
{
    bool   g_hasWheelTravel;
    double g_lastWheelTravelX;
    double g_lastWheelTravelY;
    double g_wheelRemainder;
    bool   g_leftWasDown;
    bool   g_rightWasDown;
    bool   g_hasFocusState;
    bool   g_wasFocused;
    bool   g_pointerFree;
}

extern "C" void JonesItemRowDeviceInput_Read(JonesItemRowDeviceInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->msecNow             = stdPlatform_GetTimeMsec();
    pOut->bFocused            = JonesMain_IsAppActive();
    pOut->canvasWidth         = 640.0f;
    pOut->canvasHeight        = 480.0f;
    pOut->wheelSteps          = 0;
    pOut->bMouseLeftPressed   = false;
    pOut->bMouseRightPressed  = false;
    pOut->pointerX            = 0.0f;
    pOut->pointerY            = 0.0f;
    pOut->bKeyLeft            = false;
    pOut->bKeyRight           = false;
    pOut->bKeyUse             = false;
    pOut->bKeyEscape          = false;
    pOut->stickX              = 0.0f;
    pOut->stickY              = 0.0f;
    pOut->bDpadLeft           = false;
    pOut->bDpadRight          = false;
    pOut->bDpadUp             = false;
    pOut->bDpadDown           = false;
    pOut->bPadA               = false;
    pOut->bPadB               = false;

    stdBabylonEvents_Pump();
    const babylon::input::InputState& rInput = stdBabylonEvents_InputState();

    // The canvas is 480 high; its width follows the window's aspect ratio, like the HUD overlay.
    float viewportWidth  = 640.0f;
    float viewportHeight = 480.0f;
    StdBabylonContext* pContext = stdBabylon_GetContext();
    bool bHaveViewport = false;
    if ( pContext && pContext->pWindow )
    {
        const babylon::platform::Size size = pContext->pWindow->size();
        if ( size.width > 0 && size.height > 0 )
        {
            viewportWidth  = static_cast<float>(size.width);
            viewportHeight = static_cast<float>(size.height);
            bHaveViewport  = true;
        }
    }
    if ( !bHaveViewport )
    {
        uint32_t width  = 0;
        uint32_t height = 0;
        stdDisplay_GetBackBufferSize(&width, &height);
        if ( width > 0 && height > 0 )
        {
            viewportWidth  = static_cast<float>(width);
            viewportHeight = static_cast<float>(height);
        }
    }

    const float canvasHeight = 480.0f;
    pOut->canvasHeight = canvasHeight;
    pOut->canvasWidth  = canvasHeight * viewportWidth / viewportHeight;
    const float pointerScale = canvasHeight / viewportHeight;
    pOut->pointerX = rInput.mouseX() * pointerScale;
    pOut->pointerY = rInput.mouseY() * pointerScale;

    const bool bLeftDown  = rInput.mouseButtonDown(babylon::platform::MouseButton::Left);
    const bool bRightDown = rInput.mouseButtonDown(babylon::platform::MouseButton::Right);
    if ( !g_hasFocusState || pOut->bFocused != g_wasFocused )
    {
        g_hasFocusState = true;
        g_wasFocused    = pOut->bFocused;
        if ( pOut->bFocused )
        {
            // Added: buttons held when the focus returns wait for a release before a new press.
            g_leftWasDown  = bLeftDown;
            g_rightWasDown = bRightDown;
        }
    }
    pOut->bMouseLeftPressed  = bLeftDown && !g_leftWasDown;
    pOut->bMouseRightPressed = bRightDown && !g_rightWasDown;
    g_leftWasDown  = bLeftDown;
    g_rightWasDown = bRightDown;

    // Whole wheel notches since the previous read; a positive step is a wheel scroll down or
    // right (next item). Event dy is positive away from the user and dx positive to the right.
    // Fractions stay for the next read. A reset drops the unread travel.
    const double wheelTravelX = rInput.wheelTravelX();
    const double wheelTravelY = rInput.wheelTravelY();
    if ( g_hasWheelTravel && std::isfinite(wheelTravelX) && std::isfinite(wheelTravelY) )
    {
        g_wheelRemainder += (wheelTravelX - g_lastWheelTravelX)
            - (wheelTravelY - g_lastWheelTravelY);
    }
    g_lastWheelTravelX = wheelTravelX;
    g_lastWheelTravelY = wheelTravelY;
    g_hasWheelTravel   = true;
    const double wholeSteps = g_wheelRemainder < 0.0
        ? std::ceil(g_wheelRemainder) : std::floor(g_wheelRemainder);
    if ( std::isfinite(wholeSteps) )
    {
        pOut->wheelSteps = static_cast<int>(wholeSteps);
        g_wheelRemainder -= wholeSteps;
    }
    else
    {
        g_wheelRemainder = 0.0;
    }

    pOut->bKeyLeft   = rInput.keyDown(babylon::platform::Key::Left)
        || rInput.keyDown(babylon::platform::Key::A);
    pOut->bKeyRight  = rInput.keyDown(babylon::platform::Key::Right)
        || rInput.keyDown(babylon::platform::Key::D);
    pOut->bKeyEscape = rInput.keyDown(babylon::platform::Key::Escape);
    pOut->bKeyUse    = rInput.keyDown(babylon::platform::Key::Enter)
        || rInput.keyDown(babylon::platform::Key::KeypadEnter)
        || JonesKeyboardControl_IsHeld(rInput, SITHCONTROL_ACTIVATE);

    const std::vector<babylon::platform::GamepadId>& rPads = rInput.gamepads();
    for ( const babylon::platform::GamepadId gamepad : rPads )
    {
        const float stickX = rInput.gamepadAxis(gamepad,
            babylon::platform::GamepadAxis::LeftX);
        if ( std::fabs(stickX) > std::fabs(pOut->stickX) )
        {
            pOut->stickX = std::clamp(stickX, -1.0f, 1.0f);
        }
        const float stickY = rInput.gamepadAxis(gamepad,
            babylon::platform::GamepadAxis::LeftY);
        if ( std::fabs(stickY) > std::fabs(pOut->stickY) )
        {
            pOut->stickY = std::clamp(stickY, -1.0f, 1.0f);
        }

        pOut->bDpadLeft  = pOut->bDpadLeft
            || rInput.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadLeft);
        pOut->bDpadRight = pOut->bDpadRight
            || rInput.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadRight);
        pOut->bDpadUp    = pOut->bDpadUp
            || rInput.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadUp);
        pOut->bDpadDown  = pOut->bDpadDown
            || rInput.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::DpadDown);
        pOut->bPadA = pOut->bPadA
            || rInput.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::South);
        pOut->bPadB = pOut->bPadB
            || rInput.gamepadButtonDown(gamepad, babylon::platform::GamepadButton::East);
    }
}

extern "C" void JonesItemRowDeviceInput_Reset(void)
{
    g_hasWheelTravel = false;
    g_wheelRemainder = 0.0;

    // Added: the mouse buttons' current state is the start state, so a button held at opening
    // does not report a press until it was released and pressed again.
    if ( stdBabylon_GetContext() )
    {
        stdBabylonEvents_Pump();
        const babylon::input::InputState& rInput = stdBabylonEvents_InputState();
        g_leftWasDown   = rInput.mouseButtonDown(babylon::platform::MouseButton::Left);
        g_rightWasDown  = rInput.mouseButtonDown(babylon::platform::MouseButton::Right);
        g_hasFocusState = true;
        g_wasFocused    = JonesMain_IsAppActive();
    }
    else
    {
        g_leftWasDown   = false;
        g_rightWasDown  = false;
        g_hasFocusState = false;
        g_wasFocused    = false;
    }

    JonesItemRowDeviceInput_SetPointerFree(false);
}

extern "C" void JonesItemRowDeviceInput_SetPointerFree(bool bFree)
{
    if ( bFree == g_pointerFree )
    {
        return;
    }

    g_pointerFree = bFree;
    if ( bFree )
    {
        stdBabylonMouseCapture_EnterModal();
    }
    else
    {
        stdBabylonMouseCapture_LeaveModal();
    }
}
