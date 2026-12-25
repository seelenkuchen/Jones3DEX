// Added: the Null platform's weapon wheel input reader. There is no pad on this platform, so
// the button is released and both left stick axes stay centred. The real time still comes from
// the platform clock; with no window or focus event the game window counts as focused here.
#include <Jones3D/Display/JonesWeaponWheel.h>

#include <std/General/stdPlatform.h>

void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->msecNow     = stdPlatform_GetTimeMsec();
    pOut->bButtonHeld = false;
    pOut->stickX      = 0.0f;
    pOut->stickY      = 0.0f;
    pOut->bFocused    = true;
}
