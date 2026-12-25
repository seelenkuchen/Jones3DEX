// Added: the Null platform's weapon slots input reader. There is no pad on this platform, so
// both assigned-slot buttons are released and the window counts as focused.
#include <Jones3D/Display/JonesWeaponSlotsGame.h>

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->bLeftHeld  = false;
    pOut->bRightHeld = false;
    pOut->bFocused   = true;
}
