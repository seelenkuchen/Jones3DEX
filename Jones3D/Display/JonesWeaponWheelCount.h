// Added: the weapon wheel's stack-count rule for one place. It is the inventory menu's rule
// (JonesHud.c, the switch on JONESHUD_MENU_WEAP_GLOVES) with one addition: a weapon that was
// found but is at zero shows 0.
#ifndef JONES3D_DISPLAY_JONESWEAPONWHEELCOUNT_H
#define JONES3D_DISPLAY_JONESWEAPONWHEELCOUNT_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <stdbool.h>

J3D_EXTERN_C_START

#define JONESWEAPONWHEEL_COUNT_NONE (-1)

// Added: the count to show beside the weapon at a place, or JONESWEAPONWHEEL_COUNT_NONE.
// Fists and the machete never show one. The whip shows its amount only as the electric whip.
// Every other weapon shows its amount when above 1, and 0 when it was found but is empty.
int JonesWeaponWheelCount_Get(SithWeaponId weaponId, float amount, bool bFound, bool bElectricWhip);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELCOUNT_H
