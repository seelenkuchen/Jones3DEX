// Added: the new inventory item row's game connection; see JonesItemRowGame.h. It reads the
// player's inventory through the sith inventory helpers and the HUD menu items through small
// read-only getters; it changes no simulation state.
#include "JonesItemRowGame.h"

#include <Jones3D/Display/JonesHud.h>

#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>

#include <std/General/std.h>
#include <std/General/stdUtil.h>

#include <string.h>

static int JonesItemRowGame_lastUsedMenuId = -1;

// Added: the weapon test of JonesHud_MenuActivateItem.
static bool JonesItemRowGame_IsWeaponMenuItem(int menuId)
{
    return menuId <= JONESHUD_MENU_WEAP_BAZOOKA
        || menuId == JONESHUD_MENU_INVITEM_WEAP_MIRROR
        || menuId == JONESHUD_MENU_INVITEM_ZIPPO
        || (menuId >= JONESHUD_MENU_INVITEM_IMP1 && menuId <= JONESHUD_MENU_INVITEM_IMP5);
}

static void JonesItemRowGame_AppendCarried(JonesItemRowItem* aItems, size_t maxCount,
    size_t* pCount, SithThing* pPlayer, int menuId)
{
    if ( *pCount >= maxCount )
    {
        return;
    }

    const JonesHudMenuItem* pMenuItem = JonesHud_GetMenuItem((size_t)menuId);
    if ( !pMenuItem || pMenuItem->inventoryID < 0
        || pMenuItem->inventoryID >= SITHINVENTORY_MAXTYPES )
    {
        return;
    }

    const int inventoryId = pMenuItem->inventoryID;
    const float amount = sithInventory_GetInventory(pPlayer, (size_t)inventoryId);
    // Added: the same amount test as JonesHud_ResetMenuItems: the whole-number amount is nonzero.
    if ( (int32_t)amount < 1 )
    {
        return;
    }

    const int32_t amountInt = (int32_t)amount;
    int count = 0;
    if ( menuId == JONESHUD_MENU_INVITEM_PATCHKIT )
    {
        count = amountInt;
    }
    else if ( (unsigned int)amountInt > 1u )
    {
        count = amountInt;
    }

    JonesItemRowItem* pItem = &aItems[(*pCount)++];
    pItem->menuId       = menuId;
    pItem->inventoryId  = inventoryId;
    pItem->pNameKey     = JonesHud_GetMenuItemNameKey(menuId);
    pItem->count        = count;
    pItem->bBlocked     = sithInventory_IsInventoryDisabled(pPlayer, (size_t)inventoryId) != 0
        || sithInventory_IsInventoryAvailable(pPlayer, (size_t)inventoryId) == 0;
    pItem->bIsWeaponItem = JonesItemRowGame_IsWeaponMenuItem(menuId);
}

void JonesItemRowGame_Reset(void)
{
    JonesItemRowGame_lastUsedMenuId = -1;
}

size_t JonesItemRowGame_CollectCarried(JonesItemRowItem* aOut, size_t maxCount)
{
    if ( !aOut || maxCount == 0 )
    {
        return 0;
    }

    SithThing* pPlayer = sithPlayer_g_pLocalPlayerThing;
    if ( !pPlayer || !pPlayer->thingInfo.actorInfo.pPlayer )
    {
        return 0;
    }

    size_t count = 0;

    // Added: lighter, chalk and the five Infernal Machine parts come first.
    static const int aFirst[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_CHALK,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
        JONESHUD_MENU_INVITEM_IMP3,
        JONESHUD_MENU_INVITEM_IMP4,
        JONESHUD_MENU_INVITEM_IMP5,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aFirst); ++i )
    {
        JonesItemRowGame_AppendCarried(aOut, maxCount, &count, pPlayer, aFirst[i]);
    }

    // Added: then the rest of the original items column in menu id order.
    for ( int menuId = JONESHUD_MENU_INVITEM_POTSHARD;
        menuId <= JONESHUD_MENU_INVITEM_BONUSMAP; ++menuId )
    {
        JonesItemRowGame_AppendCarried(aOut, maxCount, &count, pPlayer, menuId);
    }

    return count;
}

void JonesItemRowGame_Fill(JonesItemRow* pRow, JonesItemRowHeader* pHeader)
{
    if ( pRow )
    {
        JonesItemRow_Clear(pRow);
    }
    if ( pHeader )
    {
        memset(pHeader, 0, sizeof(*pHeader));
    }

    SithThing* pPlayer = sithPlayer_g_pLocalPlayerThing;
    if ( !pPlayer || !pPlayer->thingInfo.actorInfo.pPlayer )
    {
        return;
    }

    if ( pRow )
    {
        const size_t count = JonesItemRowGame_CollectCarried(pRow->aItems,
            JONESITEMROW_MAX_ITEMS);
        pRow->numItems = (int)count;
        if ( count > 0 )
        {
            int selected = 0;
            if ( JonesItemRowGame_lastUsedMenuId >= 0 )
            {
                for ( size_t i = 0; i < count; ++i )
                {
                    if ( pRow->aItems[i].menuId == JonesItemRowGame_lastUsedMenuId )
                    {
                        selected = (int)i;
                        break;
                    }
                }
            }
            pRow->selectedIndex = selected;
        }
        else
        {
            pRow->selectedIndex = -1;
        }
    }

    if ( pHeader )
    {
        pHeader->numFoundTreasures = JonesHud_GetNumFoundTreasures();

        const JonesHudMenuItem* pChest = JonesHud_GetMenuItem(JONESHUD_MENU_TREASURE_CHEST);
        if ( pChest && pChest->inventoryID >= 0
            && pChest->inventoryID < SITHINVENTORY_MAXTYPES )
        {
            pHeader->money = (int)sithInventory_GetInventory(pPlayer,
                (size_t)pChest->inventoryID);
        }

        pHeader->health    = pPlayer->thingInfo.actorInfo.health;
        pHeader->maxHealth = pPlayer->thingInfo.actorInfo.maxHealth;
    }
}

JonesItemRowResult JonesItemRowGame_Update(JonesItemRow* pRow,
    const JonesItemRowInput* pInput, JonesItemRowOutput* pOutput)
{
    const JonesItemRowResult result = JonesItemRow_Update(pRow, pInput, pOutput);
    if ( result == JONESITEMROW_RESULT_USE && pRow
        && pRow->selectedIndex >= 0 && pRow->selectedIndex < pRow->numItems )
    {
        JonesItemRowGame_lastUsedMenuId = pRow->aItems[pRow->selectedIndex].menuId;
    }
    return result;
}
