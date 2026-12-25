#include "sithQuickSelect.h"

#include <sith/Gameplay/sithInventory.h>
#include <sith/World/sithWeapon.h>

// Added: read-only answers for the HUD quick-select buttons and display. The press paths and these
// getters share the health-item chain and the weapon-selection decision, so the display follows
// the press except that the display ignores the temporary disabled bit.

static bool sithQuickSelect_IsPlayerThing(const SithThing* pThing)
{
    return pThing
        && pThing->type == SITH_THING_PLAYER
        && pThing->thingInfo.actorInfo.pPlayer;
}

static int sithQuickSelect_GetHealthItemFrom(SithThing* pThing, bool bIgnoreDisabled)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return 0;
    }

    // Herbs small
    if ( sithInventory_GetInventory(pThing, 39) != 0.0f
        && (bIgnoreDisabled
            ? sithInventory_IsInventoryAvailableOrDisabled(pThing, 39u)
            : sithInventory_IsInventoryAvailable(pThing, 39u)) )
    {
        return 39;
    }

    // Health pack small
    if ( sithInventory_GetInventory(pThing, 49) != 0.0f
        && (bIgnoreDisabled
            ? sithInventory_IsInventoryAvailableOrDisabled(pThing, 49u)
            : sithInventory_IsInventoryAvailable(pThing, 49u)) )
    {
        return 49;
    }

    // Herbs big
    if ( sithInventory_GetInventory(pThing, 38) != 0.0f
        && (bIgnoreDisabled
            ? sithInventory_IsInventoryAvailableOrDisabled(pThing, 38u)
            : sithInventory_IsInventoryAvailable(pThing, 38u)) )
    {
        return 38;
    }

    // Health pack big
    if ( sithInventory_GetInventory(pThing, 48) != 0.0f
        && (bIgnoreDisabled
            ? sithInventory_IsInventoryAvailableOrDisabled(pThing, 48u)
            : sithInventory_IsInventoryAvailable(pThing, 48u)) )
    {
        return 48;
    }

    return 0;
}

int J3DAPI sithQuickSelect_GetHealthItem(SithThing* pThing)
{
    return sithQuickSelect_GetHealthItemFrom(pThing, false);
}

int J3DAPI sithQuickSelect_GetCarriedHealthItem(SithThing* pThing)
{
    return sithQuickSelect_GetHealthItemFrom(pThing, true);
}

SithWeaponId J3DAPI sithQuickSelect_GetNextWeapon(SithThing* pThing)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return SITHWEAPON_NO_WEAPON;
    }

    return sithWeapon_QueryWeaponSelect(pThing, 1);
}

SithWeaponId J3DAPI sithQuickSelect_GetPreviousWeapon(SithThing* pThing)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return SITHWEAPON_NO_WEAPON;
    }

    return sithWeapon_QueryWeaponSelect(pThing, 0);
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    if ( !pThing || pThing->type != SITH_THING_PLAYER )
    {
        return SITHWEAPON_NO_WEAPON;
    }

    const SithActorWeaponInfo* pWeaponInfo = &pThing->thingInfo.actorInfo.weaponInfo;
    if ( pWeaponInfo->selectedWeaponID != SITHWEAPON_NOWEAPONSELECTED )
    {
        return (SithWeaponId)pWeaponInfo->selectedWeaponID;
    }

    return (SithWeaponId)pWeaponInfo->curWeaponID;
}

bool J3DAPI sithQuickSelect_IsLighterInHand(const SithThing* pThing)
{
    return sithQuickSelect_GetWeaponInHand(pThing) == SITHWEAPON_ZIPPO;
}

bool J3DAPI sithQuickSelect_HasLighter(SithThing* pThing)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return false;
    }

    return sithInventory_GetInventory(pThing, SITHWEAPON_ZIPPO) != 0.0f
        && sithInventory_IsInventoryAvailable(pThing, SITHWEAPON_ZIPPO);
}

bool J3DAPI sithQuickSelect_CarriesLighter(SithThing* pThing)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return false;
    }

    return sithInventory_GetInventory(pThing, SITHWEAPON_ZIPPO) != 0.0f
        && sithInventory_IsInventoryAvailableOrDisabled(pThing, SITHWEAPON_ZIPPO);
}

bool J3DAPI sithQuickSelect_AreWeaponsDisabled(const SithThing* pThing)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return false;
    }

    return sithInventory_IsInventoryDisabled(pThing, SITHWEAPON_FISTS) != 0;
}
