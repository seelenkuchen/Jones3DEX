// Added: the Null platform's weapon wheel input reader. There is no pad and no keyboard here,
// so the pad button and Q are released, both left stick axes stay centred and no mouse movement
// is reported. The real time still comes from the platform clock; with no window or focus event
// the game window counts as focused here.
#include <Jones3D/Display/JonesWeaponWheel.h>

#include <std/General/stdPlatform.h>

void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->msecNow      = stdPlatform_GetTimeMsec();
    pOut->bButtonHeld  = false;
    pOut->bKeyHeld     = false;
    pOut->stickX       = 0.0f;
    pOut->stickY       = 0.0f;
    pOut->mouseDeltaX  = 0.0;
    pOut->mouseDeltaY  = 0.0;
    pOut->bFocused     = true;
}

void JonesWeaponWheelInput_Reset(void)
{
}
