// Added: the weapon wheel's two weapon slots; see sithWeaponSlots.h. It holds no game state and
// validates every weapon id, so a damaged save can never leave an invalid weapon in a slot.
#include "sithWeaponSlots.h"

static SithWeaponId sithWeaponSlots_aSlots[SITHWEAPONSLOT_NUM] =
{
    SITHWEAPON_NO_WEAPON,
    SITHWEAPON_NO_WEAPON,
};

static bool sithWeaponSlots_IsValidSlot(SithWeaponSlot slot)
{
    return (int)slot >= (int)SITHWEAPONSLOT_LEFT && (int)slot < (int)SITHWEAPONSLOT_NUM;
}

bool sithWeaponSlots_IsValidWeapon(SithWeaponId weaponId)
{
    return (int)weaponId >= (int)SITHWEAPON_FISTS
        && (int)weaponId <= (int)SITHWEAPON_SATCHEL;
}

SithWeaponId sithWeaponSlots_Get(SithWeaponSlot slot)
{
    if ( !sithWeaponSlots_IsValidSlot(slot) )
    {
        return SITHWEAPON_NO_WEAPON;
    }

    return sithWeaponSlots_aSlots[slot];
}

void sithWeaponSlots_Assign(SithWeaponSlot slot, SithWeaponId weaponId)
{
    if ( !sithWeaponSlots_IsValidSlot(slot) || !sithWeaponSlots_IsValidWeapon(weaponId) )
    {
        return;
    }

    const SithWeaponSlot other = slot == SITHWEAPONSLOT_LEFT
        ? SITHWEAPONSLOT_RIGHT : SITHWEAPONSLOT_LEFT;

    if ( sithWeaponSlots_aSlots[slot] == weaponId )
    {
        sithWeaponSlots_aSlots[slot] = SITHWEAPON_NO_WEAPON;
        return;
    }

    if ( sithWeaponSlots_aSlots[other] == weaponId )
    {
        sithWeaponSlots_aSlots[other] = SITHWEAPON_NO_WEAPON;
    }

    sithWeaponSlots_aSlots[slot] = weaponId;
}

void sithWeaponSlots_Restore(SithWeaponId left, SithWeaponId right)
{
    sithWeaponSlots_aSlots[SITHWEAPONSLOT_LEFT] = sithWeaponSlots_IsValidWeapon(left)
        ? left : SITHWEAPON_NO_WEAPON;
    sithWeaponSlots_aSlots[SITHWEAPONSLOT_RIGHT] = sithWeaponSlots_IsValidWeapon(right)
        ? right : SITHWEAPON_NO_WEAPON;

    if ( sithWeaponSlots_aSlots[SITHWEAPONSLOT_RIGHT] != SITHWEAPON_NO_WEAPON
        && sithWeaponSlots_aSlots[SITHWEAPONSLOT_RIGHT]
            == sithWeaponSlots_aSlots[SITHWEAPONSLOT_LEFT] )
    {
        sithWeaponSlots_aSlots[SITHWEAPONSLOT_RIGHT] = SITHWEAPON_NO_WEAPON;
    }
}

void sithWeaponSlots_Reset(void)
{
    sithWeaponSlots_aSlots[SITHWEAPONSLOT_LEFT]  = SITHWEAPON_NO_WEAPON;
    sithWeaponSlots_aSlots[SITHWEAPONSLOT_RIGHT] = SITHWEAPON_NO_WEAPON;
}
