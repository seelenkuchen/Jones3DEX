// Added: the Null platform's weapon wheel input reader. There is no pad and no keyboard here,
// so the pad button, Q, the Health key and the right mouse button are released, both left stick
// axes stay centred, no mouse movement and no wheel notches are reported. The real time still
// comes from the platform clock; with no window or focus event the game window counts as
// focused here.
#include <Jones3D/Display/JonesWeaponWheel.h>

#include <std/General/stdPlatform.h>

void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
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
    pOut->bFocused       = true;
}

void JonesWeaponWheelInput_Reset(void)
{
}
