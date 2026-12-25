// Added: the D-pad display while the weapon wheel's pad feature is active: the left and right
// arms show the assigned slots instead of previous/next, empty/not-owned, dimmed when owned but
// undrawable, not dimmed in hand, and an assignment change counts as a changed value.
#include <unity_fixture.h>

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
        && JonesHudDpadSlotsTest_aAvailable[typeId];
}

int J3DAPI sithQuickSelect_GetHealthItem(SithThing* pThing)
{
    (void)pThing;
    return 0;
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

    JonesHudDpadSlotsTest_bActive      = false;
    JonesHudDpadSlotsTest_weaponInHand = SITHWEAPON_NO_WEAPON;
    JonesHudDpadSlotsTest_previous     = SITHWEAPON_NO_WEAPON;
    JonesHudDpadSlotsTest_next         = SITHWEAPON_NO_WEAPON;
    JonesHudDpadSlotsTest_numPreviousCalls = 0;
    JonesHudDpadSlotsTest_numNextCalls     = 0;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHudDpadSlotsTest_aOwned); ++i )
    {
        JonesHudDpadSlotsTest_aOwned[i]     = true;
        JonesHudDpadSlotsTest_aAvailable[i] = true;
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

    // Fade fully out.
    sithTime_g_msecGameTime = 5000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());

    // Both assignments show empty, but the assigned id changed, so the cross fades in again.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithTime_g_msecGameTime = 10000u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 10060u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f, JonesHudDpad_GetOpacity());
    sithTime_g_msecGameTime = 10120u;
    JonesHudDpad_Update();
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, JonesHudDpad_GetOpacity());
}

TEST_GROUP_RUNNER(JonesHudDpadSlots)
{
    RUN_TEST_CASE(JonesHudDpadSlots, InactiveShowsPreviousAndNextAsToday);
    RUN_TEST_CASE(JonesHudDpadSlots, ActiveShowsAssignedWeaponsAndEmptyWhenFreeOrNotOwned);
    RUN_TEST_CASE(JonesHudDpadSlots, ActiveDimsOwnedUndrawableButNotTheWeaponInHand);
    RUN_TEST_CASE(JonesHudDpadSlots, AssignmentChangeTriggersTheFadeEvenWhenShownEmpty);
}

static void JonesHudDpadSlotsTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesHudDpadSlots);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHudDpadSlotsTest_RunAllTests);
}
