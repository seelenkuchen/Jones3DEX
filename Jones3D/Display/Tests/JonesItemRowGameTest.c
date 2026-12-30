// Added: the new inventory item row's game connection: collected order, excluded menu kinds,
// amount boundaries, counts, blocked bits, the weapon flag, header values, the remembered last
// used item and every reset, with stubbed HUD menu getters and sith inventory state.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesHudConstants.h>
#include <Jones3D/Display/JonesItemRowGame.h>

#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>

#include <std/General/stdUtil.h>

#include <string.h>

TEST_GROUP(JonesItemRowGame);

SithThing* sithPlayer_g_pLocalPlayerThing;

static SithThing JonesItemRowGameTest_thing;
static SithPlayer JonesItemRowGameTest_player;
static JonesHudMenuItem JonesItemRowGameTest_aMenuItems[JONESHUD_MAX_MENU_ITEMS];
static const char* JonesItemRowGameTest_aNameKeys[JONESHUD_MAX_MENU_ITEMS];
static float JonesItemRowGameTest_aAmount[SITHINVENTORY_MAXTYPES];
static bool  JonesItemRowGameTest_aAvailable[SITHINVENTORY_MAXTYPES];
static bool  JonesItemRowGameTest_aDisabled[SITHINVENTORY_MAXTYPES];
static int   JonesItemRowGameTest_numFoundTreasures;

const JonesHudMenuItem* J3DAPI JonesHud_GetMenuItem(size_t index)
{
    if ( index < JONESHUD_MAX_MENU_ITEMS )
    {
        return &JonesItemRowGameTest_aMenuItems[index];
    }
    return NULL;
}

const char* J3DAPI JonesHud_GetMenuItemNameKey(int menuId)
{
    if ( menuId < 0 || menuId >= JONESHUD_MAX_MENU_ITEMS )
    {
        return NULL;
    }
    return JonesItemRowGameTest_aNameKeys[menuId];
}

int J3DAPI JonesHud_GetNumFoundTreasures(void)
{
    return JonesItemRowGameTest_numFoundTreasures;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < SITHINVENTORY_MAXTYPES ? JonesItemRowGameTest_aAmount[typeId] : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < SITHINVENTORY_MAXTYPES
        && JonesItemRowGameTest_aAvailable[typeId]
        && !JonesItemRowGameTest_aDisabled[typeId];
}

int J3DAPI sithInventory_IsInventoryDisabled(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < SITHINVENTORY_MAXTYPES && JonesItemRowGameTest_aDisabled[typeId];
}

static void JonesItemRowGameTest_SetupPlayer(void)
{
    memset(&JonesItemRowGameTest_thing, 0, sizeof(JonesItemRowGameTest_thing));
    memset(&JonesItemRowGameTest_player, 0, sizeof(JonesItemRowGameTest_player));
    JonesItemRowGameTest_thing.thingInfo.actorInfo.pPlayer = &JonesItemRowGameTest_player;
    sithPlayer_g_pLocalPlayerThing = &JonesItemRowGameTest_thing;
}

static void JonesItemRowGameTest_SetMenu(int menuId, int inventoryId)
{
    JonesHudMenuItem* pItem = &JonesItemRowGameTest_aMenuItems[menuId];
    pItem->id          = menuId;
    pItem->inventoryID = inventoryId;
}

static void JonesItemRowGameTest_SetAmount(int inventoryId, float amount)
{
    JonesItemRowGameTest_aAmount[inventoryId] = amount;
}

static void JonesItemRowGameTest_SetBlocked(int inventoryId, bool bAvailable, bool bDisabled)
{
    JonesItemRowGameTest_aAvailable[inventoryId] = bAvailable;
    JonesItemRowGameTest_aDisabled[inventoryId]  = bDisabled;
}

static const JonesItemRowItem* JonesItemRowGameTest_Find(const JonesItemRow* pRow, int menuId)
{
    for ( int i = 0; i < pRow->numItems; ++i )
    {
        if ( pRow->aItems[i].menuId == menuId )
        {
            return &pRow->aItems[i];
        }
    }
    return NULL;
}

static int JonesItemRowGameTest_IndexOf(const JonesItemRow* pRow, int menuId)
{
    for ( int i = 0; i < pRow->numItems; ++i )
    {
        if ( pRow->aItems[i].menuId == menuId )
        {
            return i;
        }
    }
    return -1;
}

TEST_SETUP(JonesItemRowGame)
{
    JonesItemRowGame_Reset();
    memset(&JonesItemRowGameTest_aMenuItems, 0, sizeof(JonesItemRowGameTest_aMenuItems));
    for ( size_t i = 0; i < JONESHUD_MAX_MENU_ITEMS; ++i )
    {
        JonesItemRowGameTest_aMenuItems[i].id          = (int)i;
        JonesItemRowGameTest_aMenuItems[i].inventoryID = -1;
        JonesItemRowGameTest_aNameKeys[i]              = "JONES_STR_TEST";
    }
    memset(JonesItemRowGameTest_aAmount, 0, sizeof(JonesItemRowGameTest_aAmount));
    for ( size_t i = 0; i < SITHINVENTORY_MAXTYPES; ++i )
    {
        JonesItemRowGameTest_aAvailable[i] = true;
        JonesItemRowGameTest_aDisabled[i]  = false;
    }
    JonesItemRowGameTest_numFoundTreasures = 0;
    JonesItemRowGameTest_SetupPlayer();
}

TEST_TEAR_DOWN(JonesItemRowGame)
{
}

TEST(JonesItemRowGame, OrderIsLighterChalkPartsThenMenuIdOrder)
{
    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_CHALK,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
        JONESHUD_MENU_INVITEM_IMP3,
        JONESHUD_MENU_INVITEM_IMP4,
        JONESHUD_MENU_INVITEM_IMP5,
        JONESHUD_MENU_INVITEM_POTSHARD,
        JONESHUD_MENU_INVITEM_ELEVATOR_GEAR,
        JONESHUD_MENU_INVITEM_PATCHKIT,
        JONESHUD_MENU_INVITEM_WEAP_MIRROR,
        JONESHUD_MENU_INVITEM_BONUSMAP,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        const int menuId = aMenuIds[i];
        const int inventoryId = 100 + (int)i;
        JonesItemRowGameTest_SetMenu(menuId, inventoryId);
        JonesItemRowGameTest_SetAmount(inventoryId, 1.0f);
    }

    // Give the amounts in a different order so the row order comes from the menu order.
    JonesItemRowGameTest_SetAmount(100 + 11, 1.0f); // bonus map
    JonesItemRowGameTest_SetAmount(100 + 9, 1.0f);  // mirror
    JonesItemRowGameTest_SetAmount(100 + 4, 1.0f);  // imp3

    JonesItemRow row;
    JonesItemRowHeader header;
    JonesItemRowGame_Fill(&row, &header);

    TEST_ASSERT_EQUAL_INT((int)STD_ARRAYLEN(aMenuIds), row.numItems);
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        const int menuId = aMenuIds[i];
        TEST_ASSERT_EQUAL_INT(menuId, row.aItems[i].menuId);
        TEST_ASSERT_EQUAL_INT(100 + (int)i, row.aItems[i].inventoryId);
        TEST_ASSERT_EQUAL_STRING("JONES_STR_TEST", row.aItems[i].pNameKey);
        TEST_ASSERT_FALSE(row.aItems[i].bBlocked);
        const bool bExpectedWeapon = menuId == JONESHUD_MENU_INVITEM_ZIPPO
            || (menuId >= JONESHUD_MENU_INVITEM_IMP1 && menuId <= JONESHUD_MENU_INVITEM_IMP5)
            || menuId == JONESHUD_MENU_INVITEM_WEAP_MIRROR;
        TEST_ASSERT_EQUAL_INT(bExpectedWeapon, row.aItems[i].bIsWeaponItem);
        TEST_ASSERT_FALSE(row.aItems[i].bInHand);
    }
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
}

TEST(JonesItemRowGame, OnlyItemsColumnKindsAreShown)
{
    // Every weapon, ammunition, healing and treasure menu id has an item and an amount.
    for ( int menuId = JONESHUD_MENU_WEAP_GLOVES;
        menuId < JONESHUD_MENU_INVITEM_ZIPPO; ++menuId )
    {
        const int inventoryId = 20 + menuId;
        JonesItemRowGameTest_SetMenu(menuId, inventoryId);
        JonesItemRowGameTest_SetAmount(inventoryId, 5.0f);
    }
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesItemRowGameTest_SetAmount(47, 1.0f);
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_IMP1, 14);
    JonesItemRowGameTest_SetAmount(14, 1.0f);

    JonesItemRow row;
    JonesItemRowGame_Fill(&row, NULL);
    TEST_ASSERT_EQUAL_INT(2, row.numItems);
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_CHALK, row.aItems[0].menuId);
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_IMP1, row.aItems[1].menuId);
}

TEST(JonesItemRowGame, AmountZeroAndFractionsBelowOneAreLeftOut)
{
    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_CHALK,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
        JONESHUD_MENU_INVITEM_IMP3,
        JONESHUD_MENU_INVITEM_POTSHARD,
        JONESHUD_MENU_INVITEM_ELEVATOR_GEAR,
    };
    static const float aAmounts[] = {
        0.0f, 0.5f, 0.999f, 1.0f, 1.5f, 2.5f, -1.0f,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        const int inventoryId = 120 + (int)i;
        JonesItemRowGameTest_SetMenu(aMenuIds[i], inventoryId);
        JonesItemRowGameTest_SetAmount(inventoryId, aAmounts[i]);
    }

    JonesItemRow row;
    JonesItemRowGame_Fill(&row, NULL);
    TEST_ASSERT_EQUAL_INT(3, row.numItems);
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_IMP2, row.aItems[0].menuId);  // 1.0
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_IMP3, row.aItems[1].menuId);  // 1.5
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_POTSHARD, row.aItems[2].menuId); // 2.5
}

TEST(JonesItemRowGame, UnavailableMenuItemsAreSkipped)
{
    // A menu id without a model has inventoryID -1, like unknown menu entries.
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_ZIPPO, -1);
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesItemRowGameTest_SetAmount(47, 1.0f);

    JonesItemRow row;
    JonesItemRowGame_Fill(&row, NULL);
    TEST_ASSERT_EQUAL_INT(1, row.numItems);
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_CHALK, row.aItems[0].menuId);
}

TEST(JonesItemRowGame, BlockedCoversDisabledAndUnavailableBits)
{
    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_CHALK,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
    };
    //                free             disabled          unavailable      both
    static const bool aAvailable[] = { true, true, false, false };
    static const bool aDisabled[]  = { false, true, false, true };
    static const bool aBlocked[]   = { false, true, true, true };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        const int inventoryId = 130 + (int)i;
        JonesItemRowGameTest_SetMenu(aMenuIds[i], inventoryId);
        JonesItemRowGameTest_SetAmount(inventoryId, 1.0f);
        JonesItemRowGameTest_SetBlocked(inventoryId, aAvailable[i], aDisabled[i]);
    }

    JonesItemRow row;
    JonesItemRowGame_Fill(&row, NULL);
    TEST_ASSERT_EQUAL_INT(4, row.numItems);
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        const JonesItemRowItem* pItem = JonesItemRowGameTest_Find(&row, aMenuIds[i]);
        TEST_ASSERT_NOT_NULL(pItem);
        TEST_ASSERT_EQUAL_INT(aBlocked[i], pItem->bBlocked);
    }
}

TEST(JonesItemRowGame, CountsFollowTheMenuShowRule)
{
    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_CHALK,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_PATCHKIT,
        JONESHUD_MENU_INVITEM_IMP2,
        JONESHUD_MENU_INVITEM_IMP3,
        JONESHUD_MENU_INVITEM_IMP4,
        JONESHUD_MENU_INVITEM_IMP5,
    };
    static const float aAmounts[] = {
        1.0f, 1.9f, 2.0f, 1.0f, 4.9f, 3.0f, 1.5f, 2.5f,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        const int inventoryId = 140 + (int)i;
        JonesItemRowGameTest_SetMenu(aMenuIds[i], inventoryId);
        JonesItemRowGameTest_SetAmount(inventoryId, aAmounts[i]);
    }
    // The patchkit at 2.0 must show 2 as well; replace the 1.0 amount used above.
    JonesItemRowGameTest_SetAmount(140 + 3, 2.0f);

    JonesItemRow row;
    JonesItemRowGame_Fill(&row, NULL);
    static const int aExpectedCounts[] = {
        0, 0, 2, 2, 4, 3, 0, 2,
    };
    TEST_ASSERT_EQUAL_INT((int)STD_ARRAYLEN(aMenuIds), row.numItems);
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        const JonesItemRowItem* pItem = JonesItemRowGameTest_Find(&row, aMenuIds[i]);
        TEST_ASSERT_NOT_NULL(pItem);
        TEST_ASSERT_EQUAL_INT(aExpectedCounts[i], pItem->count);
    }

    // The patchkit shows its count even at one, unlike the others.
    JonesItemRowGameTest_SetAmount(140 + 3, 1.0f);
    JonesItemRowGame_Fill(&row, NULL);
    const JonesItemRowItem* pPatchkit =
        JonesItemRowGameTest_Find(&row, JONESHUD_MENU_INVITEM_PATCHKIT);
    TEST_ASSERT_NOT_NULL(pPatchkit);
    TEST_ASSERT_EQUAL_INT(1, pPatchkit->count);
}

TEST(JonesItemRowGame, HeaderCarriesMoneyAndTreasures)
{
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_TREASURE_CHEST, 190);
    JonesItemRowGameTest_SetAmount(190, 123.9f);
    JonesItemRowGameTest_numFoundTreasures = 7;

    JonesItemRowHeader header;
    memset(&header, 0x5A, sizeof(header));
    JonesItemRowGame_Fill(NULL, &header);
    TEST_ASSERT_EQUAL_INT(123, header.money);
    TEST_ASSERT_EQUAL_INT(7, header.numFoundTreasures);
}

TEST(JonesItemRowGame, NoPlayerGivesEmptyRowAndZeroHeader)
{
    JonesItemRow row;
    JonesItemRowHeader header;
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesItemRowGameTest_SetAmount(47, 1.0f);
    JonesItemRowGame_Fill(&row, &header); // with a player first, so the row has content
    TEST_ASSERT_EQUAL_INT(1, row.numItems);
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);

    JonesItemRowGameTest_numFoundTreasures = 9;
    sithPlayer_g_pLocalPlayerThing = NULL;
    memset(&header, 0x5A, sizeof(header));
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(0, row.numItems);
    TEST_ASSERT_EQUAL_INT(-1, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, header.money);
    TEST_ASSERT_EQUAL_INT(0, header.numFoundTreasures);

    // A player thing without the player record is equally empty.
    JonesItemRowGameTest_SetupPlayer();
    JonesItemRowGameTest_thing.thingInfo.actorInfo.pPlayer = NULL;
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(0, row.numItems);
    TEST_ASSERT_EQUAL_INT(0, header.numFoundTreasures);
}

TEST(JonesItemRowGame, StartSelectionIsTheLastUsedItemWhileItIsThere)
{
    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_CHALK,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        JonesItemRowGameTest_SetMenu(aMenuIds[i], 150 + (int)i);
        JonesItemRowGameTest_SetAmount(150 + (int)i, 1.0f);
    }

    JonesItemRow row;
    JonesItemRowHeader header;
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);

    JonesItemRowInput input;
    memset(&input, 0, sizeof(input));
    input.clickedIndex = 2;
    input.bUse         = true;
    JonesItemRowOutput output;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowGame_Update(&row, &input, &output));
    input.clickedIndex = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowGame_Update(&row, &input, &output));

    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(2, row.selectedIndex);
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_IMP2, row.aItems[row.selectedIndex].menuId);

    // Without the remembered item the row starts on the first one; the memory survives.
    JonesItemRowGameTest_SetAmount(152, 0.0f);
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(2, row.numItems);
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
    JonesItemRowGameTest_SetAmount(152, 1.0f);
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(2, row.selectedIndex);

    // A blocked use is refused and does not replace the remembered item.
    JonesItemRowGameTest_SetBlocked(151, true, true);
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_TRUE(row.aItems[1].bBlocked);
    input.clickedIndex = 1;
    input.bUse         = false;
    input.bClose       = false;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowGame_Update(&row, &input, &output));
    input.clickedIndex = -1;
    input.bUse         = true;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_REFUSED,
        JonesItemRowGame_Update(&row, &input, &output));
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(2, row.selectedIndex);
}

TEST(JonesItemRowGame, InHandFlagFollowsTheSharedRule)
{
    static const int aMenuIds[] = {
        JONESHUD_MENU_INVITEM_ZIPPO,
        JONESHUD_MENU_INVITEM_WEAP_MIRROR,
        JONESHUD_MENU_INVITEM_IMP1,
        JONESHUD_MENU_INVITEM_IMP2,
        JONESHUD_MENU_INVITEM_IMP3,
        JONESHUD_MENU_INVITEM_IMP4,
        JONESHUD_MENU_INVITEM_IMP5,
    };
    static const int aInventoryIds[] = {
        SITHWEAPON_ZIPPO,
        SITHWEAPON_MIRROR,
        SITHWEAPON_IMP1,
        SITHWEAPON_IMP2,
        SITHWEAPON_IMP3,
        SITHWEAPON_IMP4,
        SITHWEAPON_IMP5,
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
    {
        JonesItemRowGameTest_SetMenu(aMenuIds[i], aInventoryIds[i]);
        JonesItemRowGameTest_SetAmount(aInventoryIds[i], 1.0f);
    }
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesItemRowGameTest_SetAmount(47, 1.0f);

    for ( size_t held = 0; held < STD_ARRAYLEN(aMenuIds); ++held )
    {
        JonesItemRowGameTest_player.curWeaponID = aInventoryIds[held];
        JonesItemRow row;
        JonesItemRowGame_Fill(&row, NULL);
        for ( size_t i = 0; i < STD_ARRAYLEN(aMenuIds); ++i )
        {
            const JonesItemRowItem* pItem = JonesItemRowGameTest_Find(&row, aMenuIds[i]);
            TEST_ASSERT_NOT_NULL(pItem);
#ifdef J3D_QOL_IMPROVEMENTS
            TEST_ASSERT_EQUAL_INT(i == held, pItem->bInHand);
#else
            TEST_ASSERT_FALSE(pItem->bInHand);
#endif
        }
        const JonesItemRowItem* pChalk = JonesItemRowGameTest_Find(&row,
            JONESHUD_MENU_INVITEM_CHALK);
        TEST_ASSERT_NOT_NULL(pChalk);
        TEST_ASSERT_FALSE(pChalk->bInHand);
    }

    // Chalk in hand is not a hand-held item.
    JonesItemRowGameTest_player.curWeaponID = 47;
    JonesItemRow row;
    JonesItemRowGame_Fill(&row, NULL);
    const JonesItemRowItem* pChalk = JonesItemRowGameTest_Find(&row,
        JONESHUD_MENU_INVITEM_CHALK);
    TEST_ASSERT_NOT_NULL(pChalk);
    TEST_ASSERT_FALSE(pChalk->bInHand);
}

TEST(JonesItemRowGame, ResetForgetsTheLastUsedItem)
{
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesItemRowGameTest_SetMenu(JONESHUD_MENU_INVITEM_IMP1, 14);
    JonesItemRowGameTest_SetAmount(47, 1.0f);
    JonesItemRowGameTest_SetAmount(14, 1.0f);

    JonesItemRow row;
    JonesItemRowHeader header;
    JonesItemRowGame_Fill(&row, &header);
    JonesItemRowInput input;
    memset(&input, 0, sizeof(input));
    input.clickedIndex = 1;
    input.bUse         = true;
    JonesItemRowOutput output;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_MOVED,
        JonesItemRowGame_Update(&row, &input, &output));
    input.clickedIndex = -1;
    TEST_ASSERT_EQUAL_INT(JONESITEMROW_RESULT_USE,
        JonesItemRowGame_Update(&row, &input, &output));

    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(1, row.selectedIndex);

    // Every reset path forgets it: before and after a use, and repeated resets stay forgotten.
    JonesItemRowGame_Reset();
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
    JonesItemRowGame_Reset();
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);

    input.clickedIndex = 1;
    input.bUse         = true;
    JonesItemRowGame_Update(&row, &input, &output);
    input.clickedIndex = -1;
    JonesItemRowGame_Update(&row, &input, &output);
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(1, row.selectedIndex);
    JonesItemRowGame_Reset();
    JonesItemRowGame_Fill(&row, &header);
    TEST_ASSERT_EQUAL_INT(0, row.selectedIndex);
}

TEST_GROUP_RUNNER(JonesItemRowGame)
{
    RUN_TEST_CASE(JonesItemRowGame, OrderIsLighterChalkPartsThenMenuIdOrder);
    RUN_TEST_CASE(JonesItemRowGame, OnlyItemsColumnKindsAreShown);
    RUN_TEST_CASE(JonesItemRowGame, AmountZeroAndFractionsBelowOneAreLeftOut);
    RUN_TEST_CASE(JonesItemRowGame, UnavailableMenuItemsAreSkipped);
    RUN_TEST_CASE(JonesItemRowGame, BlockedCoversDisabledAndUnavailableBits);
    RUN_TEST_CASE(JonesItemRowGame, CountsFollowTheMenuShowRule);
    RUN_TEST_CASE(JonesItemRowGame, HeaderCarriesMoneyAndTreasures);
    RUN_TEST_CASE(JonesItemRowGame, NoPlayerGivesEmptyRowAndZeroHeader);
    RUN_TEST_CASE(JonesItemRowGame, StartSelectionIsTheLastUsedItemWhileItIsThere);
    RUN_TEST_CASE(JonesItemRowGame, InHandFlagFollowsTheSharedRule);
    RUN_TEST_CASE(JonesItemRowGame, ResetForgetsTheLastUsedItem);
}

static void JonesItemRowGameTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesItemRowGame);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesItemRowGameTest_RunAllTests);
}
