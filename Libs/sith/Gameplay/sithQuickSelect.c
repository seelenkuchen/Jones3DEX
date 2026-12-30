#include "sithQuickSelect.h"

#include <sith/Gameplay/sithHealthChoice.h>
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

// Added: the poison kit only acts while Indy carries the poisoned flag.
static bool sithQuickSelect_IsPoisoned(const SithThing* pThing)
{
    return (pThing->thingInfo.actorInfo.flags & SITH_AF_POISONED) != 0;
}

// Added: the twelve weapons of the weapon wheel sit in one contiguous id range.
static bool sithQuickSelect_IsWheelWeapon(SithWeaponId weaponID)
{
    return weaponID >= SITHWEAPON_FISTS && weaponID <= SITHWEAPON_SATCHEL;
}

bool J3DAPI sithQuickSelect_CarriesHealthItem(SithThing* pThing, int itemId)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing)
        || !sithHealthChoice_IsValidItem(itemId) )
    {
        return false;
    }

    return sithInventory_GetInventory(pThing, (size_t)itemId) != 0.0f
        && sithInventory_IsInventoryAvailableOrDisabled(pThing, (size_t)itemId);
}

static bool sithQuickSelect_CanUseHealthItem(SithThing* pThing, int itemId,
    bool bIgnoreDisabled)
{
    if ( bIgnoreDisabled )
    {
        return sithQuickSelect_CarriesHealthItem(pThing, itemId);
    }

    return sithInventory_GetInventory(pThing, (size_t)itemId) != 0.0f
        && sithInventory_IsInventoryAvailable(pThing, (size_t)itemId);
}

static int sithQuickSelect_GetHealthItemFrom(SithThing* pThing, bool bIgnoreDisabled)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return 0;
    }

    if ( sithHealthChoice_IsActive() )
    {
        const int chosen = sithHealthChoice_Get();
        if ( chosen == SITHHEALTHCHOICE_POISONKIT )
        {
            // Added: the chosen kit is shown whenever carried; the press uses it only while
            // poisoned and otherwise refuses it without falling through.
            const bool bCarried = sithQuickSelect_CarriesHealthItem(pThing, chosen);
            if ( bIgnoreDisabled )
            {
                if ( bCarried )
                {
                    return chosen;
                }
            }
            else if ( bCarried && sithQuickSelect_IsPoisoned(pThing)
                && sithQuickSelect_CanUseHealthItem(pThing, chosen, false) )
            {
                return chosen;
            }
            else if ( bCarried && !sithQuickSelect_IsPoisoned(pThing) )
            {
                return 0;
            }
        }
        else if ( chosen != 0
            && sithQuickSelect_CanUseHealthItem(pThing, chosen, bIgnoreDisabled) )
        {
            return chosen;
        }
    }

    // Altered: the automatic order never includes the poison kit.
    for ( size_t i = 0u; i < SITHHEALTHCHOICE_NUMAUTOITEMS; ++i )
    {
        const int itemId = sithHealthChoice_aItems[i];
        if ( sithQuickSelect_CanUseHealthItem(pThing, itemId, bIgnoreDisabled) )
        {
            return itemId;
        }
    }

    return 0;
}

// Added: whether the item can be used now: valid, carried, available and the kit only when poisoned.
bool J3DAPI sithQuickSelect_CanUseHealthItemNow(SithThing* pThing, int itemId)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing)
        || !sithHealthChoice_IsValidItem(itemId) )
    {
        return false;
    }

    if ( itemId == SITHHEALTHCHOICE_POISONKIT && !sithQuickSelect_IsPoisoned(pThing) )
    {
        return false;
    }

    return sithQuickSelect_CanUseHealthItem(pThing, itemId, false);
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

// Added: the weapon a tap of the draw/holster key draws, the SITHCONTROL_WEAPONTOGGLE rule:
// the wheel weapon in hand, else the machete under water, else the last player weapon.
SithWeaponId J3DAPI sithQuickSelect_GetDrawWeapon(const SithThing* pThing)
{
    if ( !sithQuickSelect_IsPlayerThing(pThing) )
    {
        return SITHWEAPON_NO_WEAPON;
    }

    const SithWeaponId inHand = sithQuickSelect_GetWeaponInHand(pThing);
    if ( sithQuickSelect_IsWheelWeapon(inHand) )
    {
        return inHand;
    }

    if ( (pThing->flags & SITH_TF_SUBMERGED) != 0 )
    {
        return SITHWEAPON_MACHETE;
    }

    return sithWeapon_GetLastWeapon();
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
