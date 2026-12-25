// Added: the D-pad display while the weapon wheel's pad feature is active: the left and right
// arms show the assigned slots instead of previous/next, empty/not-owned, dimmed when owned but
// undrawable, not dimmed in hand, and an assignment change counts as a changed value.
#include <unity_fixture.h>

#include <stdio.h>
#include <string.h>

#include <Jones3D/Display/JonesHudDpad.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Gameplay/sithWeaponSlots.h>

#include <std/General/stdConfig.h>
#include <std/General/stdUtil.h>

TEST_GROUP(JonesHudDpadSlots);

SithThing* sithPlayer_g_pLocalPlayerThing;
int sithPlayerControls_g_bCutsceneMode;
int jonesCog_g_bShowHealthHUD = 1;
uint32_t sithTime_g_msecGameTime;

static SithThing JonesHudDpadSlotsTest_playerThing;
static SithPlayer JonesHudDpadSlotsTest_player;

static bool JonesHudDpadSlotsTest_bActive;
static bool JonesHudDpadSlotsTest_aOwned[128];
static bool JonesHudDpadSlotsTest_aAvailable[128];
static bool JonesHudDpadSlotsTest_aDisabled[128];
static int JonesHudDpadSlotsTest_carriedHealthItem;
static bool JonesHudDpadSlotsTest_carriesLighter;
static float JonesHudDpadSlotsTest_healthRestAlpha;
static SithWeaponId JonesHudDpadSlotsTest_weaponInHand;
static SithWeaponId JonesHudDpadSlotsTest_previous;
static SithWeaponId JonesHudDpadSlotsTest_next;
static int JonesHudDpadSlotsTest_numPreviousCalls;
static int JonesHudDpadSlotsTest_numNextCalls;

bool JonesWeaponWheelGame_IsActive(void)
{
    return JonesHudDpadSlotsTest_bActive;
}

bool JonesWeaponWheelGame_IsPadActive(void)
{
    return JonesHudDpadSlotsTest_bActive;
}

bool JonesHud_IsOverlaySuppressed(void)
{
    return false;
}

float JonesHud_GetHealthIndicatorRestAlpha(void)
{
    return JonesHudDpadSlotsTest_healthRestAlpha;
}

bool stdConfig_HasStarted(void)
{
    return false;
}

bool J3DAPI stdConfig_GetString(const char* pKey, char* pDst, size_t size, const char* pDefault)
{
    (void)pKey;
    if ( pDst && size )
    {
        pDst[0] = '\0';
    }
    (void)pDefault;
    return false;
}

bool J3DAPI stdConfig_SetString(const char* pKey, const char* pValue)
{
    (void)pKey;
    (void)pValue;
    return false;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesHudDpadSlotsTest_aOwned)
            && JonesHudDpadSlotsTest_aOwned[typeId]
        ? 1.0f : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesHudDpadSlotsTest_aAvailable)
        && JonesHudDpadSlotsTest_aAvailable[typeId]
        && !JonesHudDpadSlotsTest_aDisabled[typeId];
}

int J3DAPI sithInventory_IsInventoryAvailableOrDisabled(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesHudDpadSlotsTest_aAvailable)
        && JonesHudDpadSlotsTest_aAvailable[typeId];
}

int J3DAPI sithQuickSelect_GetHealthItem(SithThing* pThing)
{
    (void)pThing;
    return 0;
}

int J3DAPI sithQuickSelect_GetCarriedHealthItem(SithThing* pThing)
{
    (void)pThing;
    return JonesHudDpadSlotsTest_carriedHealthItem;
}

bool J3DAPI sithQuickSelect_IsLighterInHand(const SithThing* pThing)
{
    (void)pThing;
    return false;
}

bool J3DAPI sithQuickSelect_HasLighter(SithThing* pThing)
{
    (void)pThing;
    return false;
}

bool J3DAPI sithQuickSelect_CarriesLighter(SithThing* pThing)
{
    (void)pThing;
    return JonesHudDpadSlotsTest_carriesLighter;
}

bool J3DAPI sithQuickSelect_AreWeaponsDisabled(const SithThing* pThing)
{
    (void)pThing;
    return JonesHudDpadSlotsTest_aDisabled[SITHWEAPON_FISTS];
}

SithWeaponId J3DAPI sithQuickSelect_GetNextWeapon(SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadSlotsTest_numNextCalls;
    return JonesHudDpadSlotsTest_next;
}

SithWeaponId J3DAPI sithQuickSelect_GetPreviousWeapon(SithThing* pThing)
{
    (void)pThing;
    ++JonesHudDpadSlotsTest_numPreviousCalls;
    return JonesHudDpadSlotsTest_previous;
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    (void)pThing;
    return JonesHudDpadSlotsTest_weaponInHand;
}

TEST_SETUP(JonesHudDpadSlots)
{
    memset(&JonesHudDpadSlotsTest_playerThing, 0,
        sizeof(JonesHudDpadSlotsTest_playerThing));
    memset(&JonesHudDpadSlotsTest_player, 0, sizeof(JonesHudDpadSlotsTest_player));
    JonesHudDpadSlotsTest_playerThing.type = SITH_THING_PLAYER;
    JonesHudDpadSlotsTest_playerThing.thingInfo.actorInfo.pPlayer =
        &JonesHudDpadSlotsTest_player;
    sithPlayer_g_pLocalPlayerThing     = &JonesHudDpadSlotsTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
    jonesCog_g_bShowHealthHUD          = 1;
    sithTime_g_msecGameTime            = 1000u;

    JonesHudDpadSlotsTest_bActive           = false;
    JonesHudDpadSlotsTest_carriedHealthItem = 0;
    JonesHudDpadSlotsTest_carriesLighter    = false;
    JonesHudDpadSlotsTest_healthRestAlpha   = 0.65f;
    JonesHudDpadSlotsTest_weaponInHand      = SITHWEAPON_NO_WEAPON;
    JonesHudDpadSlotsTest_previous     = SITHWEAPON_NO_WEAPON;
    JonesHudDpadSlotsTest_next         = SITHWEAPON_NO_WEAPON;
    JonesHudDpadSlotsTest_numPreviousCalls = 0;
    JonesHudDpadSlotsTest_numNextCalls     = 0;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudDpadSlotsTest_aOwned); ++i )
    {
        JonesHudDpadSlotsTest_aOwned[i]     = true;
        JonesHudDpadSlotsTest_aAvailable[i] = true;
        JonesHudDpadSlotsTest_aDisabled[i]  = false;
    }

    sithWeaponSlots_Reset();
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpad_Reset();
}

TEST_TEAR_DOWN(JonesHudDpadSlots)
{
    sithWeaponSlots_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
    jonesCog_g_bShowHealthHUD      = 1;
    sithTime_g_msecGameTime        = 0u;
}

static void JonesHudDpadSlotsTest_AssertSlotEquals(const char* pSlotName,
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

static void JonesHudDpadSlotsTest_AssertStateEquals(const JonesHudDpadState* pExpected,
    const JonesHudDpadState* pActual)
{
    JonesHudDpadSlotsTest_AssertSlotEquals("lighter", &pExpected->lighter, &pActual->lighter);
    JonesHudDpadSlotsTest_AssertSlotEquals("health", &pExpected->health, &pActual->health);
    JonesHudDpadSlotsTest_AssertSlotEquals("previousWeapon", &pExpected->previousWeapon,
        &pActual->previousWeapon);
    JonesHudDpadSlotsTest_AssertSlotEquals("nextWeapon", &pExpected->nextWeapon,
        &pActual->nextWeapon);
    JonesHudDpadSlotsTest_AssertSlotEquals("weaponInHand", &pExpected->weaponInHand,
        &pActual->weaponInHand);
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesHudDpadSlots, InactiveShowsPreviousAndNextAsToday)
{
    JonesHudDpadSlotsTest_bActive  = false;
    JonesHudDpadSlotsTest_previous = SITHWEAPON_PISTOL;
    JonesHudDpadSlotsTest_next     = SITHWEAPON_SHOTGUN;
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_MAUSER;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_WHIP);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_FISTS);

    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_TRUE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(0, pState->previousWeapon.assignedInventoryId);
    TEST_ASSERT_EQUAL_INT(0, pState->nextWeapon.assignedInventoryId);
    TEST_ASSERT_EQUAL_INT(1, JonesHudDpadSlotsTest_numPreviousCalls);
    TEST_ASSERT_EQUAL_INT(1, JonesHudDpadSlotsTest_numNextCalls);
}

TEST(JonesHudDpadSlots, ActiveShowsAssignedWeaponsAndEmptyWhenFreeOrNotOwned)
{
    JonesHudDpadSlotsTest_bActive = true;
    JonesHudDpadSlotsTest_previous = SITHWEAPON_PISTOL;
    JonesHudDpadSlotsTest_next     = SITHWEAPON_SHOTGUN;
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_MAUSER;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_TOKAREV);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);

    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_TOKAREV, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_TOKAREV,
        pState->previousWeapon.assignedInventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.assignedInventoryId);
    TEST_ASSERT_TRUE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable);
    TEST_ASSERT_FALSE(pState->previousWeapon.bInHand);
    TEST_ASSERT_FALSE(pState->nextWeapon.bInHand);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadSlotsTest_numPreviousCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadSlotsTest_numNextCalls);

    // Not owned: shown empty, the assignment id still records the change.
    JonesHudDpadSlotsTest_aOwned[SITHWEAPON_SHOTGUN] = false;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, pState->nextWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->nextWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.assignedInventoryId);

    // Owned again: the same assignment comes back by itself.
    JonesHudDpadSlotsTest_aOwned[SITHWEAPON_SHOTGUN] = true;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable);

    // Free slot: empty too.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_TOKAREV); // frees left
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        pState->previousWeapon.assignedInventoryId);
}

TEST(JonesHudDpadSlots, ActiveDimsOwnedUndrawableButNotTheWeaponInHand)
{
    JonesHudDpadSlotsTest_bActive = true;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesHudDpadSlotsTest_aAvailable[SITHWEAPON_PISTOL] = false;
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_SHOTGUN;

    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->previousWeapon.bAvailable); // dimmed: disabled/unavailable
    TEST_ASSERT_FALSE(pState->previousWeapon.bInHand);

    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable); // in hand is not dimmed
    TEST_ASSERT_TRUE(pState->nextWeapon.bInHand);

    // Even unavailable, the weapon in hand stays undimmed.
    JonesHudDpadSlotsTest_aAvailable[SITHWEAPON_SHOTGUN] = false;
    JonesHudDpad_Update();
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable);
    TEST_ASSERT_TRUE(pState->nextWeapon.bInHand);
}

TEST(JonesHudDpadSlots, AssignmentChangeTriggersTheFadeEvenWhenShownEmpty)
{
    JonesHudDpadSlotsTest_bActive = true;
    JonesHudDpadSlotsTest_aOwned[SITHWEAPON_PISTOL] = false;
    JonesHudDpadSlotsTest_aOwned[SITHWEAPON_MAUSER] = false;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_FADE);
    JonesHudDpad_Reset();

    sithTime_g_msecGameTime = 1000u;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 1120u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());

    // Dimmed to the health indicator's rest level.
    sithTime_g_msecGameTime = 5000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    // Both assignments show empty, but the assigned id changed, so the cross fades in again.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithTime_g_msecGameTime = 10000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 10060u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 10120u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpadSlots, DisabledWeaponsAndLighterKeepSnapshotAndFadeSteady)
{
    JonesHudDpadSlotsTest_bActive           = true;
    JonesHudDpadSlotsTest_weaponInHand      = SITHWEAPON_MAUSER;
    JonesHudDpadSlotsTest_carriesLighter    = true;
    JonesHudDpadSlotsTest_carriedHealthItem = 39;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_FADE);
    JonesHudDpad_Reset();

    sithTime_g_msecGameTime = 1000u;
    JonesHudDpad_Update();
    sithTime_g_msecGameTime = 5000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    const JonesHudDpadState before = *JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_ZIPPO, before.lighter.inventoryId);
    TEST_ASSERT_TRUE(before.lighter.bAvailable);
    TEST_ASSERT_EQUAL_INT(39, before.health.inventoryId);
    TEST_ASSERT_EQUAL_INT(1, before.health.count);
    TEST_ASSERT_TRUE(before.health.bAvailable);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, before.previousWeapon.inventoryId);
    TEST_ASSERT_TRUE(before.previousWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, before.nextWeapon.inventoryId);
    TEST_ASSERT_TRUE(before.nextWeapon.bAvailable);

    // Disable every weapon and the lighter as climbing, whip swinging or swimming does.
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudDpadSlotsTest_aDisabled); ++i )
    {
        JonesHudDpadSlotsTest_aDisabled[i] = true;
    }

    JonesHudDpad_Update();
    JonesHudDpadSlotsTest_AssertStateEquals(&before, JonesHudDpad_GetState());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 5060u;
    JonesHudDpad_Update();
    JonesHudDpadSlotsTest_AssertStateEquals(&before, JonesHudDpad_GetState());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());

    // Changing the weapon in hand still counts as a change while disabled.
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_TOKAREV;
    sithTime_g_msecGameTime = 6000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.65f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 6060u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.825f, JonesHudDpad_GetOpacity());
}

TEST(JonesHudDpadSlots, UnavailableOwnedWeaponStillDims)
{
    JonesHudDpadSlotsTest_bActive      = true;
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_MAUSER;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesHudDpadSlotsTest_aAvailable[SITHWEAPON_PISTOL] = false;

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable);

    // Disabled as well, but still not available: it stays dimmed.
    JonesHudDpadSlotsTest_aDisabled[SITHWEAPON_PISTOL] = true;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_FALSE(pState->previousWeapon.bAvailable);
}

TEST(JonesHudDpadSlots, NotOwnedWhileDisabledShowsEmpty)
{
    JonesHudDpadSlotsTest_bActive      = true;
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_MAUSER;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudDpadSlotsTest_aDisabled); ++i )
    {
        JonesHudDpadSlotsTest_aDisabled[i] = true;
    }
    JonesHudDpadSlotsTest_aOwned[SITHWEAPON_PISTOL] = false;

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        pState->previousWeapon.assignedInventoryId);
    TEST_ASSERT_FALSE(pState->previousWeapon.bAvailable);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_TRUE(pState->nextWeapon.bAvailable);
}

TEST(JonesHudDpadSlots, WheelOffHoldsPreviousAndNextWhileDisabled)
{
    JonesHudDpadSlotsTest_bActive      = false;
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_MAUSER;
    JonesHudDpadSlotsTest_previous     = SITHWEAPON_PISTOL;
    JonesHudDpadSlotsTest_next         = SITHWEAPON_SHOTGUN;
    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);

    JonesHudDpad_Update();
    const JonesHudDpadState* pState = JonesHudDpad_GetState();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(1, JonesHudDpadSlotsTest_numPreviousCalls);
    TEST_ASSERT_EQUAL_INT(1, JonesHudDpadSlotsTest_numNextCalls);

    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudDpadSlotsTest_aDisabled); ++i )
    {
        JonesHudDpadSlotsTest_aDisabled[i] = true;
    }
    JonesHudDpadSlotsTest_previous = SITHWEAPON_TOKAREV;
    JonesHudDpadSlotsTest_next     = SITHWEAPON_WHIP;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(1, JonesHudDpadSlotsTest_numPreviousCalls);
    TEST_ASSERT_EQUAL_INT(1, JonesHudDpadSlotsTest_numNextCalls);

    // Weapons enabled again: the arms refresh from the live query.
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudDpadSlotsTest_aDisabled); ++i )
    {
        JonesHudDpadSlotsTest_aDisabled[i] = false;
    }
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_TOKAREV, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, pState->nextWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(2, JonesHudDpadSlotsTest_numPreviousCalls);
    TEST_ASSERT_EQUAL_INT(2, JonesHudDpadSlotsTest_numNextCalls);

    // A last snapshot from the wheel's assigned slots is not kept.
    JonesHudDpadSlotsTest_bActive = true;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    JonesHudDpad_Update();
    JonesHudDpadSlotsTest_bActive = false;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudDpadSlotsTest_aDisabled); ++i )
    {
        JonesHudDpadSlotsTest_aDisabled[i] = true;
    }
    JonesHudDpadSlotsTest_previous = SITHWEAPON_TOKAREV;
    JonesHudDpadSlotsTest_next     = SITHWEAPON_WHIP;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_TOKAREV, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, pState->nextWeapon.inventoryId);

    // With no last snapshot the arms use the live query even while disabled.
    JonesHudDpad_Reset();
    JonesHudDpadSlotsTest_previous = SITHWEAPON_PISTOL;
    JonesHudDpadSlotsTest_next     = SITHWEAPON_SHOTGUN;
    JonesHudDpad_Update();
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, pState->previousWeapon.inventoryId);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN, pState->nextWeapon.inventoryId);
}

#else

TEST(JonesHudDpadSlots, NonQolBuildLocksEveryModeOff)
{
    JonesHudDpadSlotsTest_bActive           = true;
    JonesHudDpadSlotsTest_weaponInHand      = SITHWEAPON_MAUSER;
    JonesHudDpadSlotsTest_carriesLighter    = true;
    JonesHudDpadSlotsTest_carriedHealthItem = 39;
    JonesHudDpadSlotsTest_previous          = SITHWEAPON_PISTOL;
    JonesHudDpadSlotsTest_next              = SITHWEAPON_SHOTGUN;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    JonesHudDpadSlotsTest_numPreviousCalls = 0;
    JonesHudDpadSlotsTest_numNextCalls     = 0;

    JonesHudDpadState expected;
    memset(&expected, 0, sizeof(expected));

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_FADE);
    TEST_ASSERT_EQUAL_INT((int)JONESHUD_DPADMODE_OFF,
        (int)JonesHudDpad_GetMode());
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    JonesHudDpadSlotsTest_AssertStateEquals(&expected, JonesHudDpad_GetState());
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadSlotsTest_numPreviousCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadSlotsTest_numNextCalls);

    JonesHudDpad_SetMode(JONESHUD_DPADMODE_ALWAYS);
    TEST_ASSERT_EQUAL_INT((int)JONESHUD_DPADMODE_OFF,
        (int)JonesHudDpad_GetMode());
    JonesHudDpad_Reset();
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    JonesHudDpadSlotsTest_AssertStateEquals(&expected, JonesHudDpad_GetState());
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadSlotsTest_numPreviousCalls);
    TEST_ASSERT_EQUAL_INT(0, JonesHudDpadSlotsTest_numNextCalls);
}

#endif

TEST_GROUP_RUNNER(JonesHudDpadSlots)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesHudDpadSlots, InactiveShowsPreviousAndNextAsToday);
    RUN_TEST_CASE(JonesHudDpadSlots, ActiveShowsAssignedWeaponsAndEmptyWhenFreeOrNotOwned);
    RUN_TEST_CASE(JonesHudDpadSlots, ActiveDimsOwnedUndrawableButNotTheWeaponInHand);
    RUN_TEST_CASE(JonesHudDpadSlots, AssignmentChangeTriggersTheFadeEvenWhenShownEmpty);
    RUN_TEST_CASE(JonesHudDpadSlots, DisabledWeaponsAndLighterKeepSnapshotAndFadeSteady);
    RUN_TEST_CASE(JonesHudDpadSlots, UnavailableOwnedWeaponStillDims);
    RUN_TEST_CASE(JonesHudDpadSlots, NotOwnedWhileDisabledShowsEmpty);
    RUN_TEST_CASE(JonesHudDpadSlots, WheelOffHoldsPreviousAndNextWhileDisabled);
#else
    RUN_TEST_CASE(JonesHudDpadSlots, NonQolBuildLocksEveryModeOff);
#endif
}

static void JonesHudDpadSlotsTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesHudDpadSlots);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHudDpadSlotsTest_RunAllTests);
}
