// Added: the Null platform's new inventory row input reader. There is no window, pointer, keyboard
// or pad here, so every device reads released with the pointer centred on a focused 640x480
// canvas; the real time still comes from the platform clock.
#include <Jones3D/Display/JonesItemRowDeviceInput.h>

#include <std/General/stdPlatform.h>

void JonesItemRowDeviceInput_Read(JonesItemRowDeviceInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->msecNow             = stdPlatform_GetTimeMsec();
    pOut->bFocused            = true;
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
}

void JonesItemRowDeviceInput_Reset(void)
{
}

void JonesItemRowDeviceInput_SetPointerFree(bool bFree)
{
    (void)bFree;
}
