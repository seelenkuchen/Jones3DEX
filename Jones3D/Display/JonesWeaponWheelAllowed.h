// Added: the local player and base allowed state shared by the weapon wheel and the assigned
// weapon slots. It reads only existing game globals and changes nothing.
#ifndef JONES3D_DISPLAY_JONESWEAPONWHEELALLOWED_H
#define JONES3D_DISPLAY_JONESWEAPONWHEELALLOWED_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: the local player thing while it is live (player type, player info, not dying or
// destroyed), or NULL.
SithThing* JonesWeaponWheelAllowed_LivePlayer(void);

// Added: true when the player may use the weapon wheel and assigned slots: a live player, no
// cutscene, menu, pause, hidden health HUD, console or disabled controls, and not in a vehicle.
bool JonesWeaponWheelAllowed_IsBaseAllowed(const SithThing* pThing);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELALLOWED_H
