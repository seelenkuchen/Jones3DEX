// Added: the HUD quick-select getters. Every case asks the getter first, checks that it changed
// nothing, then runs the real press on the same state and compares the result; the health cases
// drive the real health key path through its test seam and record the COG message it sends.
#include <unity_fixture.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <rdroid/Main/rdroid.h>

#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWeapon.h>

#include <std/General/std.h>

TEST_GROUP(sithQuickSelect);

#define PLAYER     (&sithQuickSelectTest_playerThing)
#define PLAYERDATA (&sithQuickSelectTest_player)

static tHostServices sithQuickSelectTest_hostServices;
static SithThing sithQuickSelectTest_playerThing;
static SithPlayer sithQuickSelectTest_player;
static SithCog sithQuickSelectTest_dummyCog;
static SithThing sithQuickSelectTest_savedThing;
static SithPlayer sithQuickSelectTest_savedPlayer;
static SithInventoryType sithQuickSelectTest_savedTypes[SITHINVENTORY_MAXTYPES];
static SithWeaponId sithQuickSelectTest_savedLastWeapon;
static int sithQuickSelectTest_numMessages;
static int sithQuickSelectTest_lastSenderIdx;
static SithCogMsgType sithQuickSelectTest_lastMessageType;

static int J3DAPI sithQuickSelectTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithQuickSelectTest_Assert(const char* pCondition, const char* pFile, int line)
{
    (void)pCondition;
    (void)pFile;
    (void)line;
    abort();
}

static void* J3DAPI sithQuickSelectTest_Malloc(size_t size)
{
    return malloc(size ? size : 1u);
}

static void J3DAPI sithQuickSelectTest_Free(void* pMemory)
{
    free(pMemory);
}

// The seam in sithPlayerControls.c renames its sithCog_SendMessage calls to this stub, so the
// health key path reports the inventory id it sent to the item COG.
void J3DAPI sithQuickSelectTest_SendMessage(SithCog* pCog, SithCogMsgType messageType,
    SithCogSymbolRefType senderType, int senderIdx, SithCogSymbolRefType srcType, int srcIdx,
    int linkId)
{
    (void)pCog;
    (void)senderType;
    (void)srcType;
    (void)srcIdx;
    (void)linkId;

    ++sithQuickSelectTest_numMessages;
    sithQuickSelectTest_lastSenderIdx  = senderIdx;
    sithQuickSelectTest_lastMessageType = messageType;
}

static void sithQuickSelectTest_ResetState(void)
{
    memset(PLAYER, 0, sizeof(*PLAYER));
    memset(PLAYERDATA, 0, sizeof(*PLAYERDATA));
    memset(&sithQuickSelectTest_dummyCog, 0, sizeof(sithQuickSelectTest_dummyCog));

    sithInventory_ResetGlobals();
    sithWeapon_ResetGlobals();
    sithControl_ResetGlobals();
    sithPlayerControls_Reset();
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);

    PLAYER->type = SITH_THING_PLAYER;
    PLAYER->thingInfo.actorInfo.pPlayer = PLAYERDATA;
    sithWeapon_InitalizeActorWeapon(PLAYER);
    PLAYERDATA->curWeaponID = SITHWEAPON_NO_WEAPON;
    sithPlayer_g_pLocalPlayerThing = PLAYER;

    sithControl_RegisterKeyFunction(SITHCONTROL_MAP);
    sithControl_RegisterKeyFunction(SITHCONTROL_INCREASE);
    sithControl_RegisterKeyFunction(SITHCONTROL_DECREASE);
    sithControl_RegisterKeyFunction(SITHCONTROL_HEALTH);

    sithQuickSelectTest_numMessages      = 0;
    sithQuickSelectTest_lastSenderIdx    = -1;
    sithQuickSelectTest_lastMessageType  = (SithCogMsgType)0;
}

static void sithQuickSelectTest_SetWeaponWithFlags(SithWeaponId weaponID,
    SithInventoryTypeFlag typeFlags, float amount, int bAvailable)
{
    sithInventory_g_aTypes[weaponID].flags = (SithInventoryTypeFlag)(typeFlags | SITHINVENTORY_TYPE_REGISTERED);
    PLAYERDATA->aItems[weaponID].amount = amount;
    PLAYERDATA->aItems[weaponID].status = bAvailable
        ? SITHINVENTORY_ITEM_AVAILABLE
        : (SithInventoryItemStatus)0;
}

static void sithQuickSelectTest_SetWeapon(SithWeaponId weaponID, int bAvailable)
{
    sithQuickSelectTest_SetWeaponWithFlags(weaponID,
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_PLAYERWEAPON),
        1.0f, bAvailable);
}

static void sithQuickSelectTest_SetCurrentWeapon(SithWeaponId weaponID)
{
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = weaponID;
    PLAYERDATA->curWeaponID = weaponID;
}

static void sithQuickSelectTest_SetCommonWeapons(void)
{
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
}

static void sithQuickSelectTest_SetHealthItem(int typeId, float amount, SithInventoryItemStatus status)
{
    sithInventory_g_aTypes[typeId].flags =
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_REGISTERED | SITHINVENTORY_TYPE_ITEM);
    sithInventory_g_aTypes[typeId].pCog = &sithQuickSelectTest_dummyCog;
    PLAYERDATA->aItems[typeId].amount = amount;
    PLAYERDATA->aItems[typeId].status = status;
}

static void sithQuickSelectTest_SetAllHealthItems(void)
{
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(38, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(48, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(SITHHEALTHCHOICE_POISONKIT, 1.0f,
        SITHINVENTORY_ITEM_AVAILABLE);
}

static void sithQuickSelectTest_SetPoisoned(int bPoisoned)
{
    if ( bPoisoned )
    {
        PLAYER->thingInfo.actorInfo.flags = (SithActorFlag)(
            PLAYER->thingInfo.actorInfo.flags | SITH_AF_POISONED);
    }
    else
    {
        PLAYER->thingInfo.actorInfo.flags = (SithActorFlag)(
            PLAYER->thingInfo.actorInfo.flags & ~SITH_AF_POISONED);
    }
}

static void sithQuickSelectTest_Snapshot(void)
{
    memcpy(&sithQuickSelectTest_savedThing, PLAYER, sizeof(*PLAYER));
    memcpy(&sithQuickSelectTest_savedPlayer, PLAYERDATA, sizeof(*PLAYERDATA));
    memcpy(sithQuickSelectTest_savedTypes, sithInventory_g_aTypes, sizeof(sithQuickSelectTest_savedTypes));
    sithQuickSelectTest_savedLastWeapon = sithWeapon_GetLastWeapon();
}

static void sithQuickSelectTest_AssertSnapshotUnchanged(void)
{
    TEST_ASSERT_EQUAL_INT(0, memcmp(&sithQuickSelectTest_savedThing, PLAYER, sizeof(*PLAYER)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(&sithQuickSelectTest_savedPlayer, PLAYERDATA, sizeof(*PLAYERDATA)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(sithQuickSelectTest_savedTypes, sithInventory_g_aTypes,
        sizeof(sithQuickSelectTest_savedTypes)));
    TEST_ASSERT_EQUAL_INT((int)sithQuickSelectTest_savedLastWeapon,
        (int)sithWeapon_GetLastWeapon());
}

static void sithQuickSelectTest_CheckInventoryBits(size_t typeId,
    SithInventoryItemStatus status, int expectedAvailable, int expectedDisabled,
    int expectedAvailableOrDisabled)
{
    PLAYERDATA->aItems[typeId].status = status;
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(expectedAvailable,
        sithInventory_IsInventoryAvailable(PLAYER, typeId));
    TEST_ASSERT_EQUAL_INT(expectedDisabled,
        sithInventory_IsInventoryDisabled(PLAYER, typeId));
    TEST_ASSERT_EQUAL_INT(expectedAvailableOrDisabled,
        sithInventory_IsInventoryAvailableOrDisabled(PLAYER, typeId));
    sithQuickSelectTest_AssertSnapshotUnchanged();
}

static SithWeaponId sithQuickSelectTest_AskWeapon(int bNext)
{
    return bNext
        ? sithQuickSelect_GetNextWeapon(PLAYER)
        : sithQuickSelect_GetPreviousWeapon(PLAYER);
}

// Asks the getter, checks it changed nothing, then presses the real weapon key and derives what
// the press left in hand: selectedWeaponID is the weapon drawn, SITHWEAPON_NO_WEAPON when put
// away, or still SITHWEAPON_NOWEAPONSELECTED when nothing changed (current weapon id remains).
static void sithQuickSelectTest_CheckWeaponPress(int bNext, SithWeaponId expected)
{
    sithQuickSelectTest_Snapshot();
    const SithWeaponId getterResult = sithQuickSelectTest_AskWeapon(bNext);
    sithQuickSelectTest_AssertSnapshotUnchanged();
    TEST_ASSERT_EQUAL_INT((int)expected, (int)getterResult);

    if ( bNext )
    {
        sithWeapon_SelectNextWeapon(PLAYER);
    }
    else
    {
        sithWeapon_SelectPreviousWeapon(PLAYER);
    }

    const int selectedID = PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID;
    SithWeaponId actual;
    if ( selectedID == SITHWEAPON_NOWEAPONSELECTED )
    {
        actual = (SithWeaponId)PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID;
    }
    else if ( selectedID == SITHWEAPON_NO_WEAPON )
    {
        actual = SITHWEAPON_NO_WEAPON;
    }
    else
    {
        actual = (SithWeaponId)selectedID;
    }

    TEST_ASSERT_EQUAL_INT((int)getterResult, (int)actual);
    TEST_ASSERT_EQUAL_INT((int)expected, (int)actual);
}

// Finishes the weapon change in progress the way the update loop does, then checks the state the
// real code leaves behind matches the effective values the getters answered with.
static void sithQuickSelectTest_FinishWeaponChange(SithWeaponId expectedWeapon, SithWeaponId expectedLast)
{
    sithTime_g_secGameTime = 10.0f;
    sithWeapon_UpdateActorWeapon(PLAYER);
    sithWeapon_UpdateActorWeapon(PLAYER);

    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
    TEST_ASSERT_EQUAL_INT((int)expectedWeapon,
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT((int)expectedLast, (int)sithWeapon_GetLastWeapon());
}

// Asks the getters during a change in progress, checks they changed nothing, finishes the change,
// then presses the real key on the finished state and compares.
static void sithQuickSelectTest_CheckChangeInProgress(int bNext, SithWeaponId expected,
    SithWeaponId expectedWeapon, SithWeaponId expectedLast)
{
    sithQuickSelectTest_Snapshot();
    const SithWeaponId getterResult = sithQuickSelectTest_AskWeapon(bNext);
    TEST_ASSERT_EQUAL_INT((int)expected, (int)getterResult);
    TEST_ASSERT_EQUAL_INT((int)expectedWeapon, (int)sithQuickSelect_GetWeaponInHand(PLAYER));
    TEST_ASSERT_EQUAL_INT(expectedWeapon == SITHWEAPON_ZIPPO,
        sithQuickSelect_IsLighterInHand(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    sithQuickSelectTest_FinishWeaponChange(expectedWeapon, expectedLast);

    if ( bNext )
    {
        sithWeapon_SelectNextWeapon(PLAYER);
    }
    else
    {
        sithWeapon_SelectPreviousWeapon(PLAYER);
    }

    const int selectedID = PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID;
    SithWeaponId actual;
    if ( selectedID == SITHWEAPON_NOWEAPONSELECTED )
    {
        actual = (SithWeaponId)PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID;
    }
    else if ( selectedID == SITHWEAPON_NO_WEAPON )
    {
        actual = SITHWEAPON_NO_WEAPON;
    }
    else
    {
        actual = (SithWeaponId)selectedID;
    }

    TEST_ASSERT_EQUAL_INT((int)getterResult, (int)actual);
    TEST_ASSERT_EQUAL_INT((int)expected, (int)actual);
}

static void sithQuickSelectTest_CheckHealthKeyPath(int expected)
{
    sithQuickSelectTest_Snapshot();
    const int getterResult = sithQuickSelect_GetHealthItem(PLAYER);
    sithQuickSelectTest_AssertSnapshotUnchanged();
    TEST_ASSERT_EQUAL_INT(expected, getterResult);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelectTest_numMessages);

    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_HEALTH, 1, 1.0f);
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_lastSenderIdx = -1;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);

    TEST_ASSERT_EQUAL_INT(expected ? 1 : 0, sithQuickSelectTest_numMessages);
    if ( expected )
    {
        TEST_ASSERT_EQUAL_INT(SITHCOG_MSG_USER0, sithQuickSelectTest_lastMessageType);
        TEST_ASSERT_EQUAL_INT(expected, sithQuickSelectTest_lastSenderIdx);
    }
}

TEST_SETUP(sithQuickSelect)
{
    memset(&sithQuickSelectTest_hostServices, 0, sizeof(sithQuickSelectTest_hostServices));
    sithQuickSelectTest_hostServices.pAssert       = sithQuickSelectTest_Assert;
    sithQuickSelectTest_hostServices.pStatusPrint  = sithQuickSelectTest_Print;
    sithQuickSelectTest_hostServices.pMessagePrint = sithQuickSelectTest_Print;
    sithQuickSelectTest_hostServices.pWarningPrint = sithQuickSelectTest_Print;
    sithQuickSelectTest_hostServices.pErrorPrint   = sithQuickSelectTest_Print;
    sithQuickSelectTest_hostServices.pDebugPrint   = sithQuickSelectTest_Print;
    sithQuickSelectTest_hostServices.pMalloc       = sithQuickSelectTest_Malloc;
    sithQuickSelectTest_hostServices.pFree         = sithQuickSelectTest_Free;
    sith_g_pHS   = &sithQuickSelectTest_hostServices;
    std_g_pHS    = &sithQuickSelectTest_hostServices;
    rdroid_g_pHS = &sithQuickSelectTest_hostServices;

    sithQuickSelectTest_ResetState();
}

TEST_TEAR_DOWN(sithQuickSelect)
{
    sithPlayer_g_pLocalPlayerThing = NULL;
    sith_g_pHS   = NULL;
    std_g_pHS    = NULL;
    rdroid_g_pHS = NULL;
}

TEST(sithQuickSelect, GettersHandleNullAndNonPlayer)
{
    SithThing actor;
    memset(&actor, 0, sizeof(actor));
    actor.type = SITH_THING_ACTOR;
    actor.thingInfo.actorInfo.pPlayer = PLAYERDATA;
    actor.thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_ZIPPO;

    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(NULL));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(NULL));
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(NULL, 39));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetNextWeapon(NULL));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetPreviousWeapon(NULL));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetWeaponInHand(NULL));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetDrawWeapon(NULL));
    TEST_ASSERT_FALSE(sithQuickSelect_IsLighterInHand(NULL));
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(NULL));
    TEST_ASSERT_FALSE(sithQuickSelect_CarriesLighter(NULL));
    TEST_ASSERT_FALSE(sithQuickSelect_AreWeaponsDisabled(NULL));

    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(&actor));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(&actor));
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(&actor, 39));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetNextWeapon(&actor));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetPreviousWeapon(&actor));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetWeaponInHand(&actor));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetDrawWeapon(&actor));
    TEST_ASSERT_FALSE(sithQuickSelect_IsLighterInHand(&actor));
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(&actor));
    TEST_ASSERT_FALSE(sithQuickSelect_CarriesLighter(&actor));
    TEST_ASSERT_FALSE(sithQuickSelect_AreWeaponsDisabled(&actor));
}

TEST(sithQuickSelect, EmptyHandsFollowTheRealWeaponPress)
{
    // Three owned weapons: PISTOL (3), MAUSER (5), SHOTGUN (9).
    // Last weapon owned and adjacent at the start of the list.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_MAUSER);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_SHOTGUN);

    // Last weapon not owned.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_TOKAREV);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_MAUSER);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_TOKAREV);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_PISTOL);

    // Last weapon owned at the end of the list.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_SHOTGUN);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_PISTOL);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_SHOTGUN);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_MAUSER);

    // No last weapon either.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_NO_WEAPON);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_PISTOL);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_NO_WEAPON);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_SHOTGUN);
}

TEST(sithQuickSelect, WeaponInHandWalksTheListWithTheRealPress)
{
    // Middle of the list, both directions.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_MAUSER);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_SHOTGUN);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_MAUSER);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_PISTOL);

    // First of the list: next moves on, previous puts the weapon away.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_MAUSER);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_NO_WEAPON);

    // Last of the list: next puts the weapon away, previous moves back.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_SHOTGUN);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_NO_WEAPON);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_SHOTGUN);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_MAUSER);
}

TEST(sithQuickSelect, UnavailableWeaponIsSkippedInBothDirections)
{
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    sithInventory_g_aTypes[SITHWEAPON_MAUSER].flags =
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_REGISTERED | SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_PLAYERWEAPON);
    PLAYERDATA->aItems[SITHWEAPON_MAUSER].status = (SithInventoryItemStatus)0; // owned but unavailable
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_SHOTGUN);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_SHOTGUN, 1);
    PLAYERDATA->aItems[SITHWEAPON_MAUSER].status = (SithInventoryItemStatus)0;
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_SHOTGUN);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_PISTOL);
}

TEST(sithQuickSelect, CurrentWeaponRefreshAndOwnershipMatchThePress)
{
    // Available flag set but nothing owned: the press rejects it and leaves the refreshed
    // current weapon from the inventory in hand.
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_MAUSER,
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_PLAYERWEAPON),
        0.0f, 1);
    PLAYERDATA->curWeaponID = SITHWEAPON_PISTOL; // the actor's curWeaponID is stale NO_WEAPON
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_PISTOL);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_MAUSER,
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_PLAYERWEAPON),
        0.0f, 1);
    PLAYERDATA->curWeaponID = SITHWEAPON_PISTOL;
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_PISTOL);

    // The target the key finds is already the inventory's current weapon: nothing changes, and
    // the current weapon refreshes to that inventory value.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    PLAYERDATA->curWeaponID = SITHWEAPON_MAUSER;
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_MAUSER);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    PLAYERDATA->curWeaponID = SITHWEAPON_MAUSER;
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_MAUSER);
}

TEST(sithQuickSelect, OnlyOneWeaponOwnedMatchesThePress)
{
    // In hand: next puts it away, previous finds nothing and leaves it in hand.
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_NO_WEAPON);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_PISTOL);

    // Empty hands with that one weapon as last: both searches skip it and change nothing.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_NO_WEAPON);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_NO_WEAPON);
}

TEST(sithQuickSelect, NothingOwnedMatchesThePress)
{
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_NO_WEAPON);

    sithQuickSelectTest_ResetState();
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_NO_WEAPON);

    // A stale current weapon whose item has no weapon type flag: the deselect branch would do
    // nothing, so the current id stays.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_PISTOL);
}

TEST(sithQuickSelect, DeselectDoesNothingWithoutTheWeaponTypeFlag)
{
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_SHOTGUN,
        SITHINVENTORY_TYPE_PLAYERWEAPON, 1.0f, 1); // no SITHINVENTORY_TYPE_WEAPON
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_SHOTGUN);
    sithWeapon_SetLastWeapon(SITHWEAPON_SHOTGUN);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_SHOTGUN);
}

TEST(sithQuickSelect, LighterInHandMatchesThePress)
{
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_ZIPPO,
        SITHINVENTORY_TYPE_WEAPON, 1.0f, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_ZIPPO);
    sithWeapon_SetLastWeapon(SITHWEAPON_ZIPPO);
    sithQuickSelectTest_CheckWeaponPress(1, SITHWEAPON_NO_WEAPON);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetWeapon(SITHWEAPON_PISTOL, 1);
    sithQuickSelectTest_SetWeapon(SITHWEAPON_MAUSER, 1);
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_ZIPPO,
        SITHINVENTORY_TYPE_WEAPON, 1.0f, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_ZIPPO);
    sithWeapon_SetLastWeapon(SITHWEAPON_ZIPPO);
    sithQuickSelectTest_CheckWeaponPress(0, SITHWEAPON_MAUSER);
}

TEST(sithQuickSelect, WeaponChangeWeaponToWeaponAnswersAsIfFinished)
{
    // PISTOL to MAUSER: the old last weapon (SHOTGUN) is replaced by the deselected pistol.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithWeapon_SetLastWeapon(SITHWEAPON_SHOTGUN);
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_SelectWeapon(PLAYER, SITHWEAPON_MAUSER));
    sithQuickSelectTest_CheckChangeInProgress(1, SITHWEAPON_SHOTGUN,
        SITHWEAPON_MAUSER, SITHWEAPON_PISTOL);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    sithWeapon_SetLastWeapon(SITHWEAPON_SHOTGUN);
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_SelectWeapon(PLAYER, SITHWEAPON_MAUSER));
    sithQuickSelectTest_CheckChangeInProgress(0, SITHWEAPON_PISTOL,
        SITHWEAPON_MAUSER, SITHWEAPON_PISTOL);
}

TEST(sithQuickSelect, WeaponChangeWeaponToEmptyHandsAnswersAsIfFinished)
{
    // SHOTGUN put away: the last weapon becomes the deselected shotgun, not the old pistol.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_SHOTGUN);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithWeapon_DeselectWeapon(PLAYER);
    sithQuickSelectTest_CheckChangeInProgress(1, SITHWEAPON_PISTOL,
        SITHWEAPON_NO_WEAPON, SITHWEAPON_SHOTGUN);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_SHOTGUN);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithWeapon_DeselectWeapon(PLAYER);
    sithQuickSelectTest_CheckChangeInProgress(0, SITHWEAPON_MAUSER,
        SITHWEAPON_NO_WEAPON, SITHWEAPON_SHOTGUN);
}

TEST(sithQuickSelect, WeaponChangeLighterToWeaponAnswersAsIfFinished)
{
    // ZIPPO to PISTOL: the lighter is not a player weapon, so the old last weapon stays.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_ZIPPO,
        SITHINVENTORY_TYPE_WEAPON, 1.0f, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_ZIPPO);
    sithWeapon_SetLastWeapon(SITHWEAPON_MAUSER);
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_SelectWeapon(PLAYER, SITHWEAPON_PISTOL));
    sithQuickSelectTest_CheckChangeInProgress(1, SITHWEAPON_MAUSER,
        SITHWEAPON_PISTOL, SITHWEAPON_MAUSER);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_ZIPPO,
        SITHINVENTORY_TYPE_WEAPON, 1.0f, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_ZIPPO);
    sithWeapon_SetLastWeapon(SITHWEAPON_MAUSER);
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_SelectWeapon(PLAYER, SITHWEAPON_PISTOL));
    sithQuickSelectTest_CheckChangeInProgress(0, SITHWEAPON_NO_WEAPON,
        SITHWEAPON_PISTOL, SITHWEAPON_MAUSER);
}

TEST(sithQuickSelect, WeaponChangeEmptyHandsToWeaponAnswersAsIfFinished)
{
    // Empty hands to MAUSER: no player weapon was deselected, so the old last stays.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_SelectWeapon(PLAYER, SITHWEAPON_MAUSER));
    sithQuickSelectTest_CheckChangeInProgress(1, SITHWEAPON_SHOTGUN,
        SITHWEAPON_MAUSER, SITHWEAPON_PISTOL);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetCommonWeapons();
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_SelectWeapon(PLAYER, SITHWEAPON_MAUSER));
    sithQuickSelectTest_CheckChangeInProgress(0, SITHWEAPON_PISTOL,
        SITHWEAPON_MAUSER, SITHWEAPON_PISTOL);
}

TEST(sithQuickSelect, LighterGettersReportHandAndAvailability)
{
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_ZIPPO,
        SITHINVENTORY_TYPE_WEAPON, 1.0f, 1);
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_ZIPPO);

    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_ZIPPO, sithQuickSelect_GetWeaponInHand(PLAYER));
    TEST_ASSERT_TRUE(sithQuickSelect_IsLighterInHand(PLAYER));
    TEST_ASSERT_TRUE(sithQuickSelect_HasLighter(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_PISTOL);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithQuickSelect_GetWeaponInHand(PLAYER));
    TEST_ASSERT_FALSE(sithQuickSelect_IsLighterInHand(PLAYER));
    TEST_ASSERT_TRUE(sithQuickSelect_HasLighter(PLAYER));

    // Selecting the lighter is reported as the weapon in hand before the change completes.
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_ZIPPO;
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_ZIPPO, sithQuickSelect_GetWeaponInHand(PLAYER));
    TEST_ASSERT_TRUE(sithQuickSelect_IsLighterInHand(PLAYER));
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_NOWEAPONSELECTED;

    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_ZIPPO);
    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].status = (SithInventoryItemStatus)0;
    TEST_ASSERT_TRUE(sithQuickSelect_IsLighterInHand(PLAYER));
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(PLAYER));

    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].status = SITHINVENTORY_ITEM_AVAILABLE;
    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].amount = 0.0f;
    TEST_ASSERT_TRUE(sithQuickSelect_IsLighterInHand(PLAYER));
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(PLAYER));

    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].amount = 1.0f;
    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(PLAYER));
}

TEST(sithQuickSelect, HealthItemFollowsPriorityAndKeyPath)
{
    // Each of the four alone.
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(39);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(49);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(38, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(38);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(48, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(48);

    // The kit alone is never in the automatic order.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(SITHHEALTHCHOICE_POISONKIT, 1.0f,
        SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(0);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // All four: small herbs win.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(38, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(48, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(39);

    // An unavailable first choice falls through to the next.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f, (SithInventoryItemStatus)0);
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(49);

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED));
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckHealthKeyPath(49);

    // None available: 0 and no health message.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_CheckHealthKeyPath(0);
}

TEST(sithQuickSelect, HealthChoiceActiveUsesChosenItemAndFallsBack)
{
    // All five owned and available: each chosen id wins while active, for both getters and
    // the real press path; the kit wins while poisoned.
    for ( int i = 0; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        const int chosen = sithHealthChoice_aItems[i];
        sithQuickSelectTest_ResetState();
        sithQuickSelectTest_SetAllHealthItems();
        sithHealthChoice_Restore(chosen);
        sithQuickSelectTest_SetPoisoned(chosen == SITHHEALTHCHOICE_POISONKIT);
        TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetHealthItem(PLAYER));
        TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));

        sithHealthChoice_SetActive(true);
        sithQuickSelectTest_CheckHealthKeyPath(chosen);
        TEST_ASSERT_EQUAL_INT(chosen, sithQuickSelect_GetCarriedHealthItem(PLAYER));
    }

    // Active with automatic still follows today's order and never picks the carried kit.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetAllHealthItems();
    sithQuickSelectTest_SetPoisoned(1);
    sithHealthChoice_Restore(0);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(39);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Inactive with a choice set is today's result too, even with a poisoned kit carried.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetAllHealthItems();
    sithQuickSelectTest_SetPoisoned(1);
    sithHealthChoice_Restore(48);
    sithQuickSelectTest_CheckHealthKeyPath(39);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));
}

TEST(sithQuickSelect, HealthChoiceUsedUpOrUnavailableFallsBackAndCountsAgainLater)
{
    // Chosen item used up: today's order is used for both getters and the press.
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(38, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(48, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithHealthChoice_Restore(48);
    sithHealthChoice_SetActive(true);
    PLAYERDATA->aItems[48].amount = 0.0f;
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_CheckHealthKeyPath(39);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Owned again: the chosen item wins again.
    PLAYERDATA->aItems[48].amount = 1.0f;
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_CheckHealthKeyPath(48);
    TEST_ASSERT_EQUAL_INT(48, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Chosen item not available: falls back, then wins again once available.
    PLAYERDATA->aItems[48].status = (SithInventoryItemStatus)0;
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_CheckHealthKeyPath(39);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));
    PLAYERDATA->aItems[48].status = SITHINVENTORY_ITEM_AVAILABLE;
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_CheckHealthKeyPath(48);

    // Chosen item disabled: the press refuses it and falls back, the display ignores the
    // disabled bit and still shows it.
    PLAYERDATA->aItems[48].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(48, sithQuickSelect_GetCarriedHealthItem(PLAYER));
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_CheckHealthKeyPath(39);

    // Clearing the disabled bit: the press chooses it again.
    PLAYERDATA->aItems[48].status = SITHINVENTORY_ITEM_AVAILABLE;
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_CheckHealthKeyPath(48);

    // Only the chosen item is owned and usable: both win.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(38, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithHealthChoice_Restore(38);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(38);
    TEST_ASSERT_EQUAL_INT(38, sithQuickSelect_GetCarriedHealthItem(PLAYER));
}

TEST(sithQuickSelect, HealthChoicePoisonKitRules)
{
    // Rule 2: inactive choice with only the kit carried answers 0.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(SITHHEALTHCHOICE_POISONKIT, 1.0f,
        SITHINVENTORY_ITEM_AVAILABLE);
    sithHealthChoice_Restore(SITHHEALTHCHOICE_POISONKIT);
    sithHealthChoice_SetActive(false);
    sithQuickSelectTest_CheckHealthKeyPath(0);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Rule 2: a chosen missing item falls back to the automatic order, never the carried kit.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(SITHHEALTHCHOICE_POISONKIT, 1.0f,
        SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetPoisoned(1);
    sithHealthChoice_Restore(48);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(39);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Rule 2: with only the kit carried and a chosen missing item, the fallback is 0.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(SITHHEALTHCHOICE_POISONKIT, 1.0f,
        SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetPoisoned(1);
    sithHealthChoice_Restore(39);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(0);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Rule 3: chosen kit carried and poisoned uses the kit, with other items carried too.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetAllHealthItems();
    sithQuickSelectTest_SetPoisoned(1);
    sithHealthChoice_Restore(SITHHEALTHCHOICE_POISONKIT);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(SITHHEALTHCHOICE_POISONKIT);
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Rule 4: chosen kit carried but not poisoned: the press does nothing and does not fall
    // through to any other carried healing item; the display still shows the kit.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetAllHealthItems();
    sithQuickSelectTest_SetPoisoned(0);
    sithHealthChoice_Restore(SITHHEALTHCHOICE_POISONKIT);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(0);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Rule 5: chosen kit with none carried falls back to the automatic order.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_SetPoisoned(1);
    sithHealthChoice_Restore(SITHHEALTHCHOICE_POISONKIT);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(39);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Rule 5: chosen kit with none carried and no other healing item answers 0.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetPoisoned(1);
    sithHealthChoice_Restore(SITHHEALTHCHOICE_POISONKIT);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_CheckHealthKeyPath(0);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Rule 6: the display shows the carried chosen kit whether or not Indy is poisoned, even
    // with other healing items carried and the kit temporarily disabled.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetAllHealthItems();
    sithQuickSelectTest_SetHealthItem(SITHHEALTHCHOICE_POISONKIT, 1.0f,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE
            | SITHINVENTORY_ITEM_DISABLED));
    sithHealthChoice_Restore(SITHHEALTHCHOICE_POISONKIT);
    sithHealthChoice_SetActive(true);
    sithQuickSelectTest_SetPoisoned(0);
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetCarriedHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(PLAYER));
    sithQuickSelectTest_SetPoisoned(1);
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetCarriedHealthItem(PLAYER));
}

TEST(sithQuickSelect, InventoryGettersReportDisabledAndAvailableBits)
{
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_CheckInventoryBits(39, SITHINVENTORY_ITEM_AVAILABLE, 1, 0, 1);
    sithQuickSelectTest_CheckInventoryBits(39,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED),
        0, 1, 1);
    sithQuickSelectTest_CheckInventoryBits(39, (SithInventoryItemStatus)0, 0, 0, 0);
    sithQuickSelectTest_CheckInventoryBits(39, SITHINVENTORY_ITEM_DISABLED, 0, 1, 0);

    // Unregistered type reports none of the bits.
    sithInventory_g_aTypes[39].flags = (SithInventoryTypeFlag)SITHINVENTORY_TYPE_ITEM;
    sithQuickSelectTest_CheckInventoryBits(39,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED),
        0, 0, 0);
}

TEST(sithQuickSelect, CarriedHealthItemIgnoresDisabledButPressRefusesIt)
{
    // Owned and available: both use it.
    sithQuickSelectTest_SetHealthItem(39, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    // Owned and disabled: the display keeps it, the press refuses it.
    PLAYERDATA->aItems[39].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED));
    sithQuickSelectTest_CheckHealthKeyPath(0);

    // Owned but not available: neither uses it, with or without the disabled bit.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f, (SithInventoryItemStatus)0);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(PLAYER));
    PLAYERDATA->aItems[39].status = SITHINVENTORY_ITEM_DISABLED;
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Not owned: neither uses it.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 0.0f,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // Priority order: a disabled first choice falls through for the press, not for the display.
    sithQuickSelectTest_ResetState();
    sithQuickSelectTest_SetHealthItem(39, 1.0f,
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED));
    sithQuickSelectTest_SetHealthItem(49, 1.0f, SITHINVENTORY_ITEM_AVAILABLE);
    TEST_ASSERT_EQUAL_INT(49, sithQuickSelect_GetHealthItem(PLAYER));
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelect_GetCarriedHealthItem(PLAYER));

    // And the display falls through when the first choice is not available.
    PLAYERDATA->aItems[39].status = (SithInventoryItemStatus)0;
    TEST_ASSERT_EQUAL_INT(49, sithQuickSelect_GetCarriedHealthItem(PLAYER));
}

TEST(sithQuickSelect, CarriesLighterIgnoresDisabledButHasLighterRefusesIt)
{
    sithQuickSelectTest_SetWeaponWithFlags(SITHWEAPON_ZIPPO,
        SITHINVENTORY_TYPE_WEAPON, 1.0f, 1);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_TRUE(sithQuickSelect_HasLighter(PLAYER));
    TEST_ASSERT_TRUE(sithQuickSelect_CarriesLighter(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(PLAYER));
    TEST_ASSERT_TRUE(sithQuickSelect_CarriesLighter(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    // Owned but not available.
    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].status = (SithInventoryItemStatus)0;
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(PLAYER));
    TEST_ASSERT_FALSE(sithQuickSelect_CarriesLighter(PLAYER));

    // Disabled without available.
    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].status = SITHINVENTORY_ITEM_DISABLED;
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(PLAYER));
    TEST_ASSERT_FALSE(sithQuickSelect_CarriesLighter(PLAYER));

    // Not owned.
    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].amount = 0.0f;
    PLAYERDATA->aItems[SITHWEAPON_ZIPPO].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    TEST_ASSERT_FALSE(sithQuickSelect_HasLighter(PLAYER));
    TEST_ASSERT_FALSE(sithQuickSelect_CarriesLighter(PLAYER));
}

TEST(sithQuickSelect, WeaponsDisabledFollowsFistsDisabledBit)
{
    sithQuickSelectTest_SetWeapon(SITHWEAPON_FISTS, 1);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_FALSE(sithQuickSelect_AreWeaponsDisabled(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    // Owned but not available, without the disabled bit.
    PLAYERDATA->aItems[SITHWEAPON_FISTS].status = (SithInventoryItemStatus)0;
    TEST_ASSERT_FALSE(sithQuickSelect_AreWeaponsDisabled(PLAYER));

    // Owned and disabled.
    PLAYERDATA->aItems[SITHWEAPON_FISTS].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    TEST_ASSERT_TRUE(sithQuickSelect_AreWeaponsDisabled(PLAYER));

    // The bit itself decides, even with nothing owned.
    PLAYERDATA->aItems[SITHWEAPON_FISTS].amount = 0.0f;
    PLAYERDATA->aItems[SITHWEAPON_FISTS].status = SITHINVENTORY_ITEM_DISABLED;
    TEST_ASSERT_TRUE(sithQuickSelect_AreWeaponsDisabled(PLAYER));

    // Not owned and not disabled.
    PLAYERDATA->aItems[SITHWEAPON_FISTS].status = (SithInventoryItemStatus)0;
    TEST_ASSERT_FALSE(sithQuickSelect_AreWeaponsDisabled(PLAYER));
}

TEST(sithQuickSelect, CanUseHealthItemNowChecksIdCarriedAvailableAndPoison)
{
    sithQuickSelectTest_SetAllHealthItems();
    sithQuickSelectTest_SetPoisoned(0);

    // Valid ids carried and available: the four health items can be used now.
    for ( int i = 0; i < SITHHEALTHCHOICE_NUMAUTOITEMS; ++i )
    {
        const int itemId = sithHealthChoice_aItems[i];
        sithQuickSelectTest_Snapshot();
        TEST_ASSERT_TRUE(sithQuickSelect_CanUseHealthItemNow(PLAYER, itemId));
        sithQuickSelectTest_AssertSnapshotUnchanged();
    }

    // Invalid ids are never usable.
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(PLAYER, 0));
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(PLAYER, 40));
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(PLAYER, -1));

    // Not owned.
    PLAYERDATA->aItems[39].amount = 0.0f;
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(PLAYER, 39));
    PLAYERDATA->aItems[39].amount = 1.0f;
    TEST_ASSERT_TRUE(sithQuickSelect_CanUseHealthItemNow(PLAYER, 39));

    // Available bit off.
    PLAYERDATA->aItems[39].status = (SithInventoryItemStatus)0;
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(PLAYER, 39));

    // Temporarily disabled is not usable now even though it is carried.
    PLAYERDATA->aItems[39].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    TEST_ASSERT_TRUE(sithQuickSelect_CarriesHealthItem(PLAYER, 39));
    TEST_ASSERT_FALSE(sithQuickSelect_CanUseHealthItemNow(PLAYER, 39));
    PLAYERDATA->aItems[39].status = SITHINVENTORY_ITEM_AVAILABLE;
    TEST_ASSERT_TRUE(sithQuickSelect_CanUseHealthItemNow(PLAYER, 39));

    // The poison kit is usable only while poisoned.
    TEST_ASSERT_TRUE(sithQuickSelect_CarriesHealthItem(PLAYER, SITHHEALTHCHOICE_POISONKIT));
    TEST_ASSERT_FALSE(
        sithQuickSelect_CanUseHealthItemNow(PLAYER, SITHHEALTHCHOICE_POISONKIT));
    sithQuickSelectTest_SetPoisoned(1);
    TEST_ASSERT_TRUE(
        sithQuickSelect_CanUseHealthItemNow(PLAYER, SITHHEALTHCHOICE_POISONKIT));
    PLAYERDATA->aItems[SITHHEALTHCHOICE_POISONKIT].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    TEST_ASSERT_FALSE(
        sithQuickSelect_CanUseHealthItemNow(PLAYER, SITHHEALTHCHOICE_POISONKIT));
    PLAYERDATA->aItems[SITHHEALTHCHOICE_POISONKIT].status = SITHINVENTORY_ITEM_AVAILABLE;
    PLAYERDATA->aItems[SITHHEALTHCHOICE_POISONKIT].amount = 0.0f;
    TEST_ASSERT_FALSE(
        sithQuickSelect_CanUseHealthItemNow(PLAYER, SITHHEALTHCHOICE_POISONKIT));
}

TEST(sithQuickSelect, UseRequestSendsItsItemOnceAndWinsOverTheHealthKey)
{
    sithQuickSelectTest_SetAllHealthItems();
    sithHealthChoice_SetActive(true);

    // A request alone sends its item in the tick even without the health key.
    sithHealthChoice_RequestUse(49);
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_lastSenderIdx = -1;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, sithQuickSelectTest_numMessages);
    TEST_ASSERT_EQUAL_INT(SITHCOG_MSG_USER0, sithQuickSelectTest_lastMessageType);
    TEST_ASSERT_EQUAL_INT(49, sithQuickSelectTest_lastSenderIdx);

    // The request was consumed: another tick sends nothing.
    sithQuickSelectTest_numMessages = 0;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelectTest_numMessages);

    // Request and the health key in one tick: the request wins and the key does not also
    // heal, even while the key stays held for the next tick.
    sithHealthChoice_RequestUse(48);
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_HEALTH, 1, 1.0f);
    sithQuickSelectTest_numMessages = 0;
    sithQuickSelectTest_lastSenderIdx = -1;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, sithQuickSelectTest_numMessages);
    TEST_ASSERT_EQUAL_INT(SITHCOG_MSG_USER0, sithQuickSelectTest_lastMessageType);
    TEST_ASSERT_EQUAL_INT(48, sithQuickSelectTest_lastSenderIdx);

    sithQuickSelectTest_numMessages = 0;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelectTest_numMessages);

    // With no request the health key still uses the normal choice.
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_HEALTH, 1, 1.0f);
    sithQuickSelectTest_numMessages = 0;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, sithQuickSelectTest_numMessages);
    TEST_ASSERT_EQUAL_INT(39, sithQuickSelectTest_lastSenderIdx);
}

TEST(sithQuickSelect, DrawWeaponIsInHandWhenWheelWeaponElseLastOrMachete)
{
    sithQuickSelectTest_ResetState();

    // Empty hands: the last player weapon is what the draw key would select.
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithQuickSelect_GetDrawWeapon(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    // A wheel weapon in hand wins over the last weapon and over the water.
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_MAUSER);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER, sithQuickSelect_GetDrawWeapon(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();
    PLAYER->flags |= SITH_TF_SUBMERGED;
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER, sithQuickSelect_GetDrawWeapon(PLAYER));
    PLAYER->flags &= ~SITH_TF_SUBMERGED;

    // A change in progress answers with the weapon being drawn.
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID   = SITHWEAPON_MAUSER;
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_SHOTGUN;
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, sithQuickSelect_GetDrawWeapon(PLAYER));
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_NOWEAPONSELECTED;

    // The lighter is not a wheel weapon: the draw key would select the last weapon.
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_ZIPPO);
    sithWeapon_SetLastWeapon(SITHWEAPON_MAUSER);
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER, sithQuickSelect_GetDrawWeapon(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();

    // Under water the draw key selects the machete, even with empty hands and another last.
    sithQuickSelectTest_SetCurrentWeapon(SITHWEAPON_NO_WEAPON);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    PLAYER->flags |= SITH_TF_SUBMERGED;
    sithQuickSelectTest_Snapshot();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MACHETE, sithQuickSelect_GetDrawWeapon(PLAYER));
    sithQuickSelectTest_AssertSnapshotUnchanged();
    PLAYER->flags &= ~SITH_TF_SUBMERGED;

    // An unset last weapon answers with no weapon.
    sithWeapon_SetLastWeapon(SITHWEAPON_NO_WEAPON);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithQuickSelect_GetDrawWeapon(PLAYER));
}

TEST(sithQuickSelect, UnusableUseRequestIsDroppedAtTheTick)
{
    sithQuickSelectTest_SetAllHealthItems();
    sithHealthChoice_SetActive(true);

    // The requested item was used up before the tick.
    sithHealthChoice_RequestUse(49);
    PLAYERDATA->aItems[49].amount = 0.0f;
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithQuickSelectTest_numMessages = 0;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelectTest_numMessages);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // It does not fire later once the item is back.
    PLAYERDATA->aItems[49].amount = 1.0f;
    sithQuickSelectTest_numMessages = 0;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelectTest_numMessages);

    // Poison kit not poisoned and disabled items are dropped too.
    sithHealthChoice_RequestUse(SITHHEALTHCHOICE_POISONKIT);
    sithQuickSelectTest_SetPoisoned(0);
    sithQuickSelectTest_numMessages = 0;
    sithPlayerControls_Reset();
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelectTest_numMessages);

    sithHealthChoice_RequestUse(39);
    PLAYERDATA->aItems[39].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_AVAILABLE | SITHINVENTORY_ITEM_DISABLED);
    sithQuickSelectTest_numMessages = 0;
    sithPlayerControls_Reset();
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(0, sithQuickSelectTest_numMessages);
}

TEST_GROUP_RUNNER(sithQuickSelect)
{
    RUN_TEST_CASE(sithQuickSelect, GettersHandleNullAndNonPlayer);
    RUN_TEST_CASE(sithQuickSelect, EmptyHandsFollowTheRealWeaponPress);
    RUN_TEST_CASE(sithQuickSelect, WeaponInHandWalksTheListWithTheRealPress);
    RUN_TEST_CASE(sithQuickSelect, UnavailableWeaponIsSkippedInBothDirections);
    RUN_TEST_CASE(sithQuickSelect, CurrentWeaponRefreshAndOwnershipMatchThePress);
    RUN_TEST_CASE(sithQuickSelect, OnlyOneWeaponOwnedMatchesThePress);
    RUN_TEST_CASE(sithQuickSelect, NothingOwnedMatchesThePress);
    RUN_TEST_CASE(sithQuickSelect, DeselectDoesNothingWithoutTheWeaponTypeFlag);
    RUN_TEST_CASE(sithQuickSelect, LighterInHandMatchesThePress);
    RUN_TEST_CASE(sithQuickSelect, WeaponChangeWeaponToWeaponAnswersAsIfFinished);
    RUN_TEST_CASE(sithQuickSelect, WeaponChangeWeaponToEmptyHandsAnswersAsIfFinished);
    RUN_TEST_CASE(sithQuickSelect, WeaponChangeLighterToWeaponAnswersAsIfFinished);
    RUN_TEST_CASE(sithQuickSelect, WeaponChangeEmptyHandsToWeaponAnswersAsIfFinished);
    RUN_TEST_CASE(sithQuickSelect, LighterGettersReportHandAndAvailability);
    RUN_TEST_CASE(sithQuickSelect, HealthItemFollowsPriorityAndKeyPath);
    RUN_TEST_CASE(sithQuickSelect, HealthChoiceActiveUsesChosenItemAndFallsBack);
    RUN_TEST_CASE(sithQuickSelect, HealthChoiceUsedUpOrUnavailableFallsBackAndCountsAgainLater);
    RUN_TEST_CASE(sithQuickSelect, HealthChoicePoisonKitRules);
    RUN_TEST_CASE(sithQuickSelect, InventoryGettersReportDisabledAndAvailableBits);
    RUN_TEST_CASE(sithQuickSelect, CarriedHealthItemIgnoresDisabledButPressRefusesIt);
    RUN_TEST_CASE(sithQuickSelect, CarriesLighterIgnoresDisabledButHasLighterRefusesIt);
    RUN_TEST_CASE(sithQuickSelect, WeaponsDisabledFollowsFistsDisabledBit);
    RUN_TEST_CASE(sithQuickSelect,
        CanUseHealthItemNowChecksIdCarriedAvailableAndPoison);
    RUN_TEST_CASE(sithQuickSelect, UseRequestSendsItsItemOnceAndWinsOverTheHealthKey);
    RUN_TEST_CASE(sithQuickSelect, DrawWeaponIsInHandWhenWheelWeaponElseLastOrMachete);
    RUN_TEST_CASE(sithQuickSelect, UnusableUseRequestIsDroppedAtTheTick);
}
