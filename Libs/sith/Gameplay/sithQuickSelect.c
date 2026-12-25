#include "sithQuickSelect.h"

#include <sith/Gameplay/sithInventory.h>
#include <sith/World/sithWeapon.h>

// Added: read-only answers for the HUD quick-select display. The press paths and these getters
// share the health-item chain and the weapon-selection decision, so the display cannot disagree
// with a real press.

static bool sithQuickSelect_IsPlayerThing(const SithThing* pThing)
{
    return pThing
        && pThing->type == SITH_THING_PLAYER
        && pThing->thingInfo.actorInfo.pPlayer;
}

int J3DAPI sithQuickSelect_GetHealthItem(SithThing* pThing)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return 0;
    }

    // Herbs small
    if ( sithInventory_GetInventory(pThing, 39) != 0.0f
        && sithInventory_IsInventoryAvailable(pThing, 39u) )
    {
        return 39;
    }

    // Health pack small
    if ( sithInventory_GetInventory(pThing, 49) != 0.0f
        && sithInventory_IsInventoryAvailable(pThing, 49u) )
    {
        return 49;
    }

    // Herbs big
    if ( sithInventory_GetInventory(pThing, 38) != 0.0f
        && sithInventory_IsInventoryAvailable(pThing, 38u) )
    {
        return 38;
    }

    // Health pack big
    if ( sithInventory_GetInventory(pThing, 48) != 0.0f
        && sithInventory_IsInventoryAvailable(pThing, 48u) )
    {
        return 48;
    }

    return 0;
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
