// Added: the weapon wheel's two weapon slots (left and right). Pure state in sith so the save
// game can store it; it knows nothing of pads or the wheel.
#ifndef SITH_SITHWEAPONSLOTS_H
#define SITH_SITHWEAPONSLOTS_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: one of the two assignable weapon slots.
typedef enum eSithWeaponSlot
{
    SITHWEAPONSLOT_LEFT = 0,
    SITHWEAPONSLOT_RIGHT,
    SITHWEAPONSLOT_NUM,
} SithWeaponSlot;

// Added: true for the twelve weapons the weapon wheel holds: fists through satchel.
bool sithWeaponSlots_IsValidWeapon(SithWeaponId weaponId);

// Added: the weapon in a slot, or SITHWEAPON_NO_WEAPON when the slot is free or out of range.
SithWeaponId sithWeaponSlots_Get(SithWeaponSlot slot);

// Added: puts a valid wheel weapon on a slot. The same weapon already on the other slot moves
// here and frees the other; the same weapon already on this slot frees this slot; another weapon
// replaces it. An invalid slot or weapon changes nothing.
void sithWeaponSlots_Assign(SithWeaponSlot slot, SithWeaponId weaponId);

// Added: restores both slots from a save: an invalid weapon becomes free, and the same weapon
// twice keeps the left slot and frees the right.
void sithWeaponSlots_Restore(SithWeaponId left, SithWeaponId right);

// Added: clears both slots; a new game calls this where it resets the inventory.
void sithWeaponSlots_Reset(void);

J3D_EXTERN_C_END
#endif // SITH_SITHWEAPONSLOTS_H
