// Added: a weapon select press waiting while weapons cannot be used (such as in the air). Shared
// by the weapon wheel and the assigned weapon slots: one wait at a time, and a newer pick
// replaces the waiting one.
#ifndef JONES3D_DISPLAY_JONESWEAPONPENDINGKEY_H
#define JONES3D_DISPLAY_JONESWEAPONPENDINGKEY_H
#include <j3dcore/j3d.h>
#include <sith/Devices/sithControl.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: drops any waiting press.
void JonesWeaponPendingKey_Clear(void);

// Added: queues keyId now when weapons are usable, otherwise waits up to one second of game time
// for them to become usable. A newer pick replaces any waiting one. An invalid key id is ignored.
void JonesWeaponPendingKey_Submit(SithControlFunction keyId, bool bWeaponsUsable);

// Added: clears a waiting press when not allowed or not focused or its deadline passed, and
// queues it once weapons are usable.
void JonesWeaponPendingKey_Update(bool bAllowed, bool bFocused, bool bWeaponsUsable);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONPENDINGKEY_H
