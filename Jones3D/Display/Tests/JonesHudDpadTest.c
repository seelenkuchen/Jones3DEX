// Added: the state and fade tests of the D-pad display. The quick-select getters, the HUD
// visibility query and the config are local stubs so every field, hidden reason and call count
// can be observed without a game world.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesHudDpad.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <sith/Gameplay/sithWeaponSlots.h>

#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>

#include <std/General/stdConfig.h>

#include <stdio.h>
#include <string.h>

SithThing* sithPlayer_g_pLocalPlayerThing;
int sithPlayerControls_g_bCutsceneMode;
uint32_t sithTime_g_msecGameTime;
int jonesCog_g_bShowHealthHUD;

static SithThing JonesHudDpadTest_playerThing;
static SithPlayer JonesHudDpadTest_player;

bool JonesWeaponWheelGame_IsActive(void)
{
    return false;
}

bool JonesWeaponWheelGame_IsPadActive(void)
{
    return false;
}

SithWeaponId sithWeaponSlots_Get(SithWeaponSlot slot)
{
    (void)slot;
    return SITHWEAPON_NO_WEAPON;
}

bool sithWeaponSlots_IsValidWeapon(SithWeaponId weaponId)
{
    (void)weaponId;
    return false;
}

int sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    (void)typeId;
    return 0;
}

int sithInventory_IsInventoryAvailableOrDisabled(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    (void)typeId;
    return 0;
}

static int JonesHudDpadTest_hasLighter;
static int JonesHudDpadTest_carriesLighter;
static int JonesHudDpadTest_lighterInHand;
static int JonesHudDpadTest_healthItem;
static int JonesHudDpadTest_carriedHealthItem;
static int JonesHudDpadTest_weaponsDisabled;
static float JonesHudDpadTest_healthCount;
static float JonesHudDpadTest_healthRestAlpha;
static SithWeaponId JonesHudDpadTest_weaponInHand;
static SithWeaponId JonesHudDpadTest_previousWeapon;
static SithWeaponId JonesHudDpadTest_nextWeapon;
static int JonesHudDpadTest_overlaySuppressed;

static int JonesHudDpadTest_numHealthCalls;
static int JonesHudDpadTest_numInventoryCalls;
static int JonesHudDpadTest_numLighterCalls;
static int JonesHudDpadTest_numWeaponCalls;
static int JonesHudDpadTest_numOverlayCalls;
static int JonesHudDpadTest_numConfigGets;
static int JonesHudDpadTest_numConfigSets;
static int JonesHudDpadTest_configStarted;

int J3DAPI sithQuickSelect_GetHealthItem(SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadTest_numHealthCalls;
    return JonesHudDpadTest_healthItem;
}

int J3DAPI sithQuickSelect_GetCarriedHealthItem(SithThing* pThing)
{
    (void)pThing;
    return JonesHudDpadTest_carriedHealthItem;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    ++JonesHudDpadTest_numInventoryCalls;
    return (int)typeId == JonesHudDpadTest_carriedHealthItem
        ? JonesHudDpadTest_healthCount : 0.0f;
}

bool J3DAPI sithQuickSelect_HasLighter(SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadTest_numLighterCalls;
    return JonesHudDpadTest_hasLighter != 0;
}

bool J3DAPI sithQuickSelect_CarriesLighter(SithThing* pThing)
{
    (void)pThing;
    return JonesHudDpadTest_carriesLighter != 0;
}

bool J3DAPI sithQuickSelect_AreWeaponsDisabled(const SithThing* pThing)
{
    (void)pThing;
    return JonesHudDpadTest_weaponsDisabled != 0;
}

bool J3DAPI sithQuickSelect_IsLighterInHand(const SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadTest_numLighterCalls;
    return JonesHudDpadTest_lighterInHand != 0;
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadTest_numWeaponCalls;
    return JonesHudDpadTest_weaponInHand;
}

SithWeaponId J3DAPI sithQuickSelect_GetPreviousWeapon(SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadTest_numWeaponCalls;
    return JonesHudDpadTest_previousWeapon;
}

SithWeaponId J3DAPI sithQuickSelect_GetNextWeapon(SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadTest_numWeaponCalls;
    return JonesHudDpadTest_nextWeapon;
}

bool JonesHud_IsOverlaySuppressed(void)
{
    ++JonesHudDpadTest_numOverlayCalls;
    return JonesHudDpadTest_overlaySuppressed != 0;
}

float JonesHud_GetHealthIndicatorRestAlpha(void)
{
    return JonesHudDpadTest_healthRestAlpha;
}

bool stdConfig_HasStarted(void)
{
    return JonesHudDpadTest_configStarted != 0;
}

bool J3DAPI stdConfig_GetString(const char* pKey, char* pDstStr, size_t size,
    const char* pDefaultValue)
{
    (void)pKey;
    ++JonesHudDpadTest_numConfigGets;
    if ( size )
    {
        const char* pCopy = pDefaultValue ? pDefaultValue : "";
        size_t len = strlen(pCopy);
        if ( len >= size )
        {
            len = size - 1;
        }
        memcpy(pDstStr, pCopy, len);
        pDstStr[len] = '\0';
    }
    return true;
}

bool J3DAPI stdConfig_SetString(const char* pKey, const char* pStr)
{
    (void)pKey;
    (void)pStr;
    ++JonesHudDpadTest_numConfigSets;
    return true;
}

static void JonesHudDpadTest_ResetPlayer(void)
{
    memset(&JonesHudDpadTest_playerThing, 0, sizeof(JonesHudDpadTest_playerThing));
    memset(&JonesHudDpadTest_player, 0, sizeof(JonesHudDpadTest_player));
    JonesHudDpadTest_playerThing.type = SITH_THING_PLAYER;
    JonesHudDpadTest_playerThing.thingInfo.actorInfo.pPlayer = &JonesHudDpadTest_player;
    sithPlayer_g_pLocalPlayerThing = &JonesHudDpadTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
}

static void JonesHudDpadTest_ResetCalls(void)
{
    JonesHudDpadTest_numHealthCalls    = 0;
    JonesHudDpadTest_numInventoryCalls = 0;
    JonesHudDpadTest_numLighterCalls   = 0;
    JonesHudDpadTest_numWeaponCalls    = 0;
    JonesHudDpadTest_numOverlayCalls   = 0;
    JonesHudDpadTest_numConfigGets     = 0;
    JonesHudDpadTest_numConfigSets     = 0;
}

static void JonesHudDpadTest_SetMode(JonesHudDpadMode mode)
{
    JonesHudDpadTest_configStarted = 0;
    JonesHudDpad_SetMode(mode);
    JonesHudDpad_Reset();
    JonesHudDpadTest_ResetCalls();
}

TEST_GROUP(JonesHudDpad);

TEST_SETUP(JonesHudDpad)
{
    JonesHudDpadTest_ResetPlayer();
    JonesHudDpadTest_hasLighter       = 0;
    JonesHudDpadTest_carriesLighter   = 0;
    JonesHudDpadTest_lighterInHand    = 0;
    JonesHudDpadTest_healthItem       = 0;
    JonesHudDpadTest_carriedHealthItem = 0;
    JonesHudDpadTest_weaponsDisabled  = 0;
    JonesHudDpadTest_healthCount      = 0.0f;
    JonesHudDpadTest_healthRestAlpha  = 0.65f;
    JonesHudDpadTest_weaponInHand     = SITHWEAPON_NO_WEAPON;
    JonesHudDpadTest_previousWeapon   = SITHWEAPON_NO_WEAPON;
    JonesHudDpadTest_nextWeapon       = SITHWEAPON_NO_WEAPON;
    JonesHudDpadTest_overlaySuppressed = 0;
    JonesHudDpadTest_configStarted    = 0;
    jonesCog_g_bShowHealthHUD         = 1;
    sithTime_g_msecGameTime           = 1000;
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
}

TEST_TEAR_DOWN(JonesHudDpad)
{
    sithPlayer_g_pLocalPlayerThing = NULL;
}

static void JonesHudDpadTest_AssertSlotEquals(const char* pSlotName,
    const JonesHudDpadSlot* pExpected, const JonesHudDpadSlot* pActual)
{
    char aMessage[64];

    snprintf(aMessage, sizeof(aMessage), "%s.assignedInventoryId", pSlotName);
    TEST_ASSERT_EQUAL_INT_MESSAGE(pExpected->assignedInventoryId,
        pActual->assignedInventoryId, aMessage);
    snprintf(aMessage, sizeof(aMessage), "%s.inventoryId", pSlotName);
    TEST_ASSERT_EQUAL_INT_MESSAGE(pExpected->inventoryId, pActual->inventoryId, aMessage);
    snprintf(aMessage, sizeof(aMessage), "%s.count", pSlotName);
    TEST_ASSERT_EQUAL_INT_MESSAGE(pExpected->count, pActual->count, aMessage);
    snprintf(aMessage, sizeof(aMessage), "%s.bAvailable", pSlotName);
    TEST_ASSERT_EQUAL_INT_MESSAGE((int)pExpected->bAvailable,
        (int)pActual->bAvailable, aMessage);
    snprintf(aMessage, sizeof(aMessage), "%s.bInHand", pSlotName);
    TEST_ASSERT_EQUAL_INT_MESSAGE((int)pExpected->bInHand, (int)pActual->bInHand, aMessage);
}

static void JonesHudDpadTest_AssertStateEquals(const JonesHudDpadState* pExpected,
    const JonesHudDpadState* pActual)
{
    JonesHudDpadTest_AssertSlotEquals("lighter", &pExpected->lighter, &pActual->lighter);
    JonesHudDpadTest_AssertSlotEquals("health", &pExpected->health, &pActual->health);
    JonesHudDpadTest_AssertSlotEquals("previousWeapon", &pExpected->previousWeapon,
        &pActual->previousWeapon);
    JonesHudDpadTest_AssertSlotEquals("nextWeapon", &pExpected->nextWeapon,
        &pActual->nextWeapon);
    JonesHudDpadTest_AssertSlotEquals("weaponInHand", &pExpected->weaponInHand,
        &pActual->weaponInHand);
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesHudDpad, SnapshotReportsEverySlot)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_hasLighter       = 1;
    JonesHudDpadTest_carriesLighter   = 1;
    JonesHudDpadTest_lighterInHand    = 1;
    JonesHudDpadTest_healthItem       = 39;
    JonesHudDpadTest_carriedHealthItem = 39;
    JonesHudDpadTest_healthCount      = 4.0f;
    JonesHudDpadTest_weaponInHand   = SITHWEAPON_MAUSER;
    JonesHudDpadTest_previousWeapon = SITHWEAPON_PISTOL;
    JonesHudDpadTest_nextWeapon     = SITHWEAPON_SHOTGUN;

    JonesHudDpad_Update();

    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_NOT_NULL(pState);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_ZIPPO, pState->lighter.inventoryId);
    TEST_ASSERT_TRUE(pState->lighter.bAvailable);
    TEST_ASSERT_TRUE(pState->lighter.bInHand);
    TEST_ASSERT_EQUAL_INT(0, pState->lighter.count);

    TEST_ASSERT_EQUAL_INT(39, pState->health.inventoryId);
    TEST_ASSERT_EQUAL_INT(4, pState->health.count);
    TEST_ASSERT_TRUE(pState->health.bAvailable);
    TEST_ASSERT_FALSE(pState->health.bInHand);

    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_TRUE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable);

    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER, pState->weaponInHand.inventoryId);
    TEST_ASSERT_TRUE(pState->weaponInHand.bAvailable);
    TEST_ASSERT_EQUAL_INT(1, JonesHudDpadTest_numInventoryCalls);
}

TEST(JonesHudDpad, SnapshotMarksEmptyAndUnchangedSlots)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);

    // Nothing owned or in hand: every slot is empty.
    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(0, pState->lighter.inventoryId);
    TEST_ASSERT_FALSE(pState->lighter.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, pState->health.inventoryId);
    TEST_ASSERT_EQUAL_INT(0, pState->health.count);
    TEST_ASSERT_FALSE(pState->health.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, pState->previousWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, pState->nextWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->nextWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, pState->weaponInHand.inventoryId);
    TEST_ASSERT_FALSE(pState->weaponInHand.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numInventoryCalls);

    // Next changes nothing: the slot keeps the weapon in hand and is marked unavailable.
    JonesHudDpadTest_weaponInHand   = SITHWEAPON_PISTOL;
    JonesHudDpadTest_previousWeapon = SITHWEAPON_PISTOL;
    JonesHudDpadTest_nextWeapon     = SITHWEAPON_PISTOL;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->nextWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->nextWeapon.bAvailable);

    // A next/previous that would put the weapon away is the empty slot.
    JonesHudDpadTest_previousWeapon = SITHWEAPON_NO_WEAPON;
    JonesHudDpadTest_nextWeapon     = SITHWEAPON_NO_WEAPON;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(0, pState->previousWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, pState->nextWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->nextWeapon.bAvailable);

    // Health count below one reports zero, and the lighter unavailable is not owned.
    JonesHudDpadTest_healthItem        = 49;
    JonesHudDpadTest_carriedHealthItem = 49;
    JonesHudDpadTest_healthCount       = 0.5f;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(49, pState->health.inventoryId);
    TEST_ASSERT_EQUAL_INT(0, pState->health.count);
    TEST_ASSERT_TRUE(pState->health.bAvailable);
}

TEST(JonesHudDpad, FadeHoldsThenFadesOutAndFadesInOnChange)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000;

    // The first snapshot shows the cross once.
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 1060;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 1120;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    sithTime_g_msecGameTime = 4000; // 3000 ms after the trigger
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 4250;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 4500;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    // The rest level stays long after the hold.
    sithTime_g_msecGameTime = 50000;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    // A changed snapshot fades from the rest level to full over 120 ms.
    JonesHudDpadTest_healthItem        = 39;
    JonesHudDpadTest_carriedHealthItem = 39;
    JonesHudDpadTest_healthCount       = 1.0f;
    sithTime_g_msecGameTime = 100000;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 100060;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 100120;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, PressDuringFadeOutFadesBackInAndHolds)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000;
    JonesHudDpad_Update(); // first snapshot triggers at 1000

    // Halfway through the dim toward the rest level.
    sithTime_g_msecGameTime = 4250;
    JonesHudDpad_NotifyPress();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());

    sithTime_g_msecGameTime = 4310;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.9125f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 4370;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    // The hold restarts from the press: 3000 ms later, then 500 ms of dimming.
    sithTime_g_msecGameTime = 7250;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 7500;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 7750;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, FirstSnapshotAfterResetShowsOnce)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 5000;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    // A level or save start resets the history: the same snapshot shows again.
    JonesHudDpad_Reset();
    sithTime_g_msecGameTime = 6000;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 6120;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, HiddenStaysHiddenAndUnhidingNeedsAChange)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    // Hidden in Always mode is opacity zero.
    JonesHudDpadTest_overlaySuppressed = 1;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());

    // Unhiding with the same snapshot shows again in Always mode.
    JonesHudDpadTest_overlaySuppressed = 0;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    // In Fade mode, unhiding with no changed value does not restart the hold.
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 3000;
    JonesHudDpadTest_overlaySuppressed = 1;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());

    sithTime_g_msecGameTime = 5000;
    JonesHudDpadTest_overlaySuppressed = 0;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    // A value that changed while hidden shows the cross when it is unhidden.
    JonesHudDpadTest_overlaySuppressed = 1;
    JonesHudDpadTest_healthItem        = 39;
    JonesHudDpadTest_carriedHealthItem = 39;
    JonesHudDpadTest_healthCount       = 2.0f;
    sithTime_g_msecGameTime = 6000;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 6120;
    JonesHudDpadTest_overlaySuppressed = 0;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 6240;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

static void JonesHudDpadTest_AssertHidden(JonesHudDpadMode mode)
{
    JonesHudDpadTest_SetMode(mode);
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, EveryHiddenReasonDrawsNothing)
{
    // No live local player.
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_ResetPlayer();
    JonesHudDpadTest_playerThing.type = SITH_THING_ACTOR;
    JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_ResetPlayer();

    JonesHudDpadTest_playerThing.flags |= SITH_TF_DYING;
    JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_ResetPlayer();

    JonesHudDpadTest_playerThing.flags |= SITH_TF_DESTROYED;
    JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_ResetPlayer();

    // Cutscene.
    sithPlayerControls_g_bCutsceneMode = 1;
    JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_ALWAYS);
    sithPlayerControls_g_bCutsceneMode = 0;

    // Menus and the item popup.
    JonesHudDpadTest_overlaySuppressed = 1;
    JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_FADE);
    JonesHudDpadTest_overlaySuppressed = 0;

    // In a jeep, raft or minecar.
    const uint32_t aVehicles[] = { SITH_PF_JEEP, SITH_PF_RAFT, SITH_PF_MINECAR };
    for ( size_t i = 0; i < sizeof(aVehicles) / sizeof(aVehicles[0]); ++i )
    {
        JonesHudDpadTest_playerThing.moveInfo.physics.flags = aVehicles[i];
        JonesHudDpadTest_AssertHidden(JONESHUD_DPADMODE_ALWAYS);
        JonesHudDpadTest_ResetPlayer();
    }
}

TEST(JonesHudDpad, HiddenWhileGameHudIsOff)
{
    // Always mode hides with the game's own HUD and returns when it turns back on.
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    jonesCog_g_bShowHealthHUD = 0;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());

    jonesCog_g_bShowHealthHUD = 1;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    // Fade mode hides too, and comes back while its hold is still running.
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 1120;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    jonesCog_g_bShowHealthHUD = 0;
    sithTime_g_msecGameTime = 2000;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());

    jonesCog_g_bShowHealthHUD = 1;
    sithTime_g_msecGameTime = 2000;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    // Hidden again after the hold expired: a press reported while hidden does nothing.
    jonesCog_g_bShowHealthHUD = 0;
    sithTime_g_msecGameTime = 4500;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());

    JonesHudDpad_NotifyPress();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());

    jonesCog_g_bShowHealthHUD = 1;
    sithTime_g_msecGameTime = 4500;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, AlwaysIsOneWheneverVisible)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    sithTime_g_msecGameTime = 1000;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    sithTime_g_msecGameTime = 100000;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, OffDoesNoWork)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_OFF);
    JonesHudDpadTest_hasLighter       = 1;
    JonesHudDpadTest_carriesLighter   = 1;
    JonesHudDpadTest_lighterInHand    = 1;
    JonesHudDpadTest_healthItem       = 39;
    JonesHudDpadTest_carriedHealthItem = 39;
    JonesHudDpadTest_healthCount      = 3.0f;
    JonesHudDpadTest_weaponInHand    = SITHWEAPON_PISTOL;
    JonesHudDpadTest_previousWeapon  = SITHWEAPON_MAUSER;
    JonesHudDpadTest_nextWeapon      = SITHWEAPON_SHOTGUN;
    JonesHudDpadTest_configStarted   = 1;
    sithTime_g_msecGameTime = 5000;

    JonesHudDpad_Update();
    JonesHudDpad_NotifyPress();

    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numHealthCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numInventoryCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numLighterCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numWeaponCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numOverlayCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numConfigGets);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numConfigSets);

    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(0, pState->lighter.inventoryId);
    TEST_ASSERT_EQUAL_INT(0, pState->health.inventoryId);
    TEST_ASSERT_EQUAL_INT(0, pState->weaponInHand.inventoryId);
}

TEST(JonesHudDpad, DisabledWeaponsAndLighterKeepSnapshotAndFadeSteady)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime            = 1000u;
    JonesHudDpadTest_carriesLighter    = 1;
    JonesHudDpadTest_lighterInHand     = 1;
    JonesHudDpadTest_carriedHealthItem = 39;
    JonesHudDpadTest_healthCount       = 3.0f;
    JonesHudDpadTest_weaponInHand      = SITHWEAPON_MAUSER;
    JonesHudDpadTest_previousWeapon    = SITHWEAPON_PISTOL;
    JonesHudDpadTest_nextWeapon        = SITHWEAPON_SHOTGUN;

    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 5000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    const JonesHudDpadState before = *JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_ZIPPO, before.lighter.inventoryId);
    TEST_ASSERT_TRUE(before.lighter.bAvailable);
    TEST_ASSERT_EQUAL_INT(39, before.health.inventoryId);
    TEST_ASSERT_EQUAL_INT(3, before.health.count);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, before.previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, before.nextWeapon.inventoryId);

    // The game disables the weapons and lighter for a climb. The press getters refuse them and
    // the live previous/next would change; the display stays what Indy has.
    JonesHudDpadTest_weaponsDisabled = 1;
    JonesHudDpadTest_hasLighter      = 0;
    JonesHudDpadTest_healthItem      = 0;
    JonesHudDpadTest_previousWeapon  = SITHWEAPON_TOKAREV;
    JonesHudDpadTest_nextWeapon      = SITHWEAPON_WHIP;

    JonesHudDpad_Update();
    JonesHudDpadTest_AssertStateEquals(&before, JonesHudDpad_GetState());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 5060u;
    JonesHudDpad_Update();
    JonesHudDpadTest_AssertStateEquals(&before, JonesHudDpad_GetState());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    // A changed weapon in hand still counts as a change while disabled.
    JonesHudDpadTest_weaponInHand = SITHWEAPON_SHOTGUN;
    sithTime_g_msecGameTime = 6000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 6060u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, DisabledUnownedItemsAreEmpty)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_weaponsDisabled = 1;
    JonesHudDpadTest_hasLighter      = 0;
    JonesHudDpadTest_carriesLighter  = 0;
    JonesHudDpadTest_healthItem      = 0;
    JonesHudDpadTest_carriedHealthItem = 0;

    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(0, pState->lighter.inventoryId);
    TEST_ASSERT_FALSE(pState->lighter.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, pState->health.inventoryId);
    TEST_ASSERT_EQUAL_INT(0, pState->health.count);
    TEST_ASSERT_FALSE(pState->health.bAvailable);
}

TEST(JonesHudDpad, PreviousAndNextHoldWhileDisabledAndRefreshAfter)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_weaponInHand   = SITHWEAPON_MAUSER;
    JonesHudDpadTest_previousWeapon = SITHWEAPON_PISTOL;
    JonesHudDpadTest_nextWeapon     = SITHWEAPON_SHOTGUN;

    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);

    JonesHudDpadTest_weaponsDisabled = 1;
    JonesHudDpadTest_previousWeapon  = SITHWEAPON_TOKAREV;
    JonesHudDpadTest_nextWeapon      = SITHWEAPON_WHIP;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);

    JonesHudDpadTest_weaponsDisabled = 0;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_TOKAREV, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, pState->nextWeapon.inventoryId);

    // With no last snapshot the arms use the live query even while disabled.
    JonesHudDpad_Reset();
    JonesHudDpadTest_weaponsDisabled = 1;
    JonesHudDpadTest_previousWeapon  = SITHWEAPON_PISTOL;
    JonesHudDpadTest_nextWeapon      = SITHWEAPON_SHOTGUN;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
}

TEST(JonesHudDpad, FadeRestCanBeZeroAndFollowsTheHealthIndicator)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000u;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 4500u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    JonesHudDpadTest_healthRestAlpha = 0.3f;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.3f, JonesHudDpad_GetOpacity());

    // A rest level of zero vanishes as before.
    JonesHudDpadTest_healthRestAlpha = 0.0f;
    JonesHudDpad_Reset();
    sithTime_g_msecGameTime = 1000u;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 4250u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 4500u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 50000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, PressWhileRestingFadesFromRestToFull)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000u;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 5000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    JonesHudDpad_NotifyPress();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 5060u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 5120u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpad, ControlsDisabledOrdinaryMovesStayVisible)
{
    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpadTest_playerThing.thingInfo.actorInfo.bControlsDisabled = 1;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
    JonesHudDpadTest_ResetPlayer();

    JonesHudDpadTest_playerThing.thingInfo.actorInfo.flags |= SITH_AF_CONTROLSDISABLED;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
    JonesHudDpadTest_ResetPlayer();

    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    sithTime_g_msecGameTime = 1000u;
    JonesHudDpadTest_playerThing.thingInfo.actorInfo.bControlsDisabled = 1;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 1120u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
    JonesHudDpadTest_ResetPlayer();

    sithTime_g_msecGameTime = 2000u;
    JonesHudDpadTest_playerThing.thingInfo.actorInfo.flags |= SITH_AF_CONTROLSDISABLED;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 2120u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

#else

TEST(JonesHudDpad, NonQolBuildLocksEveryModeOff)
{
    JonesHudDpadTest_hasLighter        = 1;
    JonesHudDpadTest_carriesLighter    = 1;
    JonesHudDpadTest_lighterInHand     = 1;
    JonesHudDpadTest_healthItem        = 39;
    JonesHudDpadTest_carriedHealthItem = 39;
    JonesHudDpadTest_healthCount       = 3.0f;
    JonesHudDpadTest_weaponInHand      = SITHWEAPON_PISTOL;
    JonesHudDpadTest_previousWeapon    = SITHWEAPON_MAUSER;
    JonesHudDpadTest_nextWeapon        = SITHWEAPON_SHOTGUN;

    JonesHudDpadState expected;
    memset(&expected, 0, sizeof(expected));

    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_FADE);
    TEST_ASSERT_EQUAL_INT((int)JONESHUD_DPADMODE_OFF,
        (int)JonesHudDpad_GetMode());
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    JonesHudDpadTest_AssertStateEquals(&expected, JonesHudDpad_GetState());
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numHealthCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numInventoryCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numLighterCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numWeaponCalls);

    JonesHudDpadTest_SetMode(JONESHUD_DPADMODE_ALWAYS);
    TEST_ASSERT_EQUAL_INT((int)JONESHUD_DPADMODE_OFF,
        (int)JonesHudDpad_GetMode());
    JonesHudDpad_Update();
    JonesHudDpad_NotifyPress();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    JonesHudDpadTest_AssertStateEquals(&expected, JonesHudDpad_GetState());
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numHealthCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numInventoryCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numLighterCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadTest_numWeaponCalls);
}

#endif

TEST_GROUP_RUNNER(JonesHudDpad)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesHudDpad, SnapshotReportsEverySlot);
    RUN_TEST_CASE(JonesHudDpad, DisabledWeaponsAndLighterKeepSnapshotAndFadeSteady);
    RUN_TEST_CASE(JonesHudDpad, DisabledUnownedItemsAreEmpty);
    RUN_TEST_CASE(JonesHudDpad, PreviousAndNextHoldWhileDisabledAndRefreshAfter);
    RUN_TEST_CASE(JonesHudDpad, SnapshotMarksEmptyAndUnchangedSlots);
    RUN_TEST_CASE(JonesHudDpad, FadeHoldsThenFadesOutAndFadesInOnChange);
    RUN_TEST_CASE(JonesHudDpad, PressDuringFadeOutFadesBackInAndHolds);
    RUN_TEST_CASE(JonesHudDpad, FirstSnapshotAfterResetShowsOnce);
    RUN_TEST_CASE(JonesHudDpad, HiddenStaysHiddenAndUnhidingNeedsAChange);
    RUN_TEST_CASE(JonesHudDpad, EveryHiddenReasonDrawsNothing);
    RUN_TEST_CASE(JonesHudDpad, HiddenWhileGameHudIsOff);
    RUN_TEST_CASE(JonesHudDpad, AlwaysIsOneWheneverVisible);
    RUN_TEST_CASE(JonesHudDpad, OffDoesNoWork);
    RUN_TEST_CASE(JonesHudDpad, FadeRestCanBeZeroAndFollowsTheHealthIndicator);
    RUN_TEST_CASE(JonesHudDpad, PressWhileRestingFadesFromRestToFull);
    RUN_TEST_CASE(JonesHudDpad, ControlsDisabledOrdinaryMovesStayVisible);
#else
    RUN_TEST_CASE(JonesHudDpad, NonQolBuildLocksEveryModeOff);
#endif
}

static void JonesHudDpadTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesHudDpad);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHudDpadTest_RunAllTests);
}
