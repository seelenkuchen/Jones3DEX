// Added: the healing page's inactive reset and drawing snapshot on the pad: valid, page shown
// through the closing fade, pointed place, has pointed, set item, poisoned and every place's
// item id, count, carried and usable.
// JonesHealthChoiceGame.c, JonesHealthPage.c, JonesWheelPointing.c and JonesWeaponWheelAllowed.c
// are compiled with stubs for the wheel state, input reader, controls and inventory; the real
// sith health choice and quick-select getters are linked.
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdUtil.h>

TEST_GROUP(JonesHealthChoiceGame);

SithThing* sithPlayer_g_pLocalPlayerThing;
int sithPlayerControls_g_bCutsceneMode;
SithCameraState sithCamera_g_stateFlags;
int JonesConsole_g_bVisible;
int jonesCog_g_bShowHealthHUD = 1;

static SithThing JonesHealthChoiceGameTest_playerThing;
static SithPlayer JonesHealthChoiceGameTest_player;

static bool JonesHealthChoiceGameTest_bActive;
static JonesWeaponWheelState JonesHealthChoiceGameTest_wheelState;
static bool JonesHealthChoiceGameTest_bOpenedByPad;
static bool JonesHealthChoiceGameTest_bHealthHeld;
static bool JonesHealthChoiceGameTest_bLighterHeld;
static bool JonesHealthChoiceGameTest_bFocused;
static bool JonesHealthChoiceGameTest_bOverlaySuppressed;
static bool JonesHealthChoiceGameTest_bPaused;

static bool  JonesHealthChoiceGameTest_aOwned[128];
static float JonesHealthChoiceGameTest_aAmount[128];
static bool  JonesHealthChoiceGameTest_aAvailable[128];
static bool  JonesHealthChoiceGameTest_aDisabled[128];

static bool JonesHealthChoiceGameTest_aMuted[SITHCONTROL_MAXFUNCTIONS];
static int  JonesHealthChoiceGameTest_numMuteCalls;
static SithControlFunction JonesHealthChoiceGameTest_lastMuteKey;
static int  JonesHealthChoiceGameTest_numQueued;
static int  JonesHealthChoiceGameTest_numOverrides;
static int  JonesHealthChoiceGameTest_numSuppressed;

bool JonesWeaponSlotsGame_IsActive(void)
{
    return JonesHealthChoiceGameTest_bActive;
}

const JonesWeaponWheelState* JonesWeaponWheelGame_GetState(void)
{
    return &JonesHealthChoiceGameTest_wheelState;
}

bool JonesWeaponWheelGame_IsHealthKeyActive(void)
{
    return false;
}

bool JonesWeaponWheelGame_IsOpenedByPad(void)
{
    return JonesHealthChoiceGameTest_bOpenedByPad;
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    pOut->bLeftHeld    = false;
    pOut->bRightHeld   = false;
    pOut->bHealthHeld  = JonesHealthChoiceGameTest_bHealthHeld;
    pOut->bLighterHeld = JonesHealthChoiceGameTest_bLighterHeld;
    pOut->bFocused     = JonesHealthChoiceGameTest_bFocused;
}

bool JonesHud_IsOverlaySuppressedByMenu(void)
{
    return JonesHealthChoiceGameTest_bOverlaySuppressed;
}

int sithTime_IsPaused(void)
{
    return JonesHealthChoiceGameTest_bPaused ? 1 : 0;
}

void J3DAPI sithControl_SetGamepadKeyMuted(SithControlFunction keyId, bool bMuted)
{
    if ( (size_t)keyId < STD_ARRAYLEN(JonesHealthChoiceGameTest_aMuted) )
    {
        JonesHealthChoiceGameTest_aMuted[keyId] = bMuted;
    }
    ++JonesHealthChoiceGameTest_numMuteCalls;
    JonesHealthChoiceGameTest_lastMuteKey = keyId;
}

void J3DAPI sithControl_QueueKeyPress(SithControlFunction keyId)
{
    (void)keyId;
    ++JonesHealthChoiceGameTest_numQueued;
}

void J3DAPI sithControl_SetKeyOverride(SithControlFunction keyId, int bPressed, float amount)
{
    (void)keyId;
    (void)bPressed;
    (void)amount;
    ++JonesHealthChoiceGameTest_numOverrides;
}

void J3DAPI sithControl_SuppressKey(SithControlFunction keyId)
{
    (void)keyId;
    ++JonesHealthChoiceGameTest_numSuppressed;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesHealthChoiceGameTest_aOwned)
            && JonesHealthChoiceGameTest_aOwned[typeId]
        ? JonesHealthChoiceGameTest_aAmount[typeId] : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesHealthChoiceGameTest_aAvailable)
        && JonesHealthChoiceGameTest_aAvailable[typeId]
        && !JonesHealthChoiceGameTest_aDisabled[typeId];
}

int J3DAPI sithInventory_IsInventoryAvailableOrDisabled(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesHealthChoiceGameTest_aAvailable)
        && JonesHealthChoiceGameTest_aAvailable[typeId];
}

int J3DAPI sithInventory_IsInventoryDisabled(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesHealthChoiceGameTest_aDisabled)
        && JonesHealthChoiceGameTest_aDisabled[typeId];
}

SithWeaponId J3DAPI sithWeapon_QueryWeaponSelect(const SithThing* pThing, int bNext)
{
    (void)pThing;
    (void)bNext;
    return SITHWEAPON_NO_WEAPON;
}

SithWeaponId sithWeapon_GetLastWeapon(void)
{
    return SITHWEAPON_NO_WEAPON;
}

static void JonesHealthChoiceGameTest_Step(void)
{
    JonesHealthChoiceGame_UpdateFrame();
}

static void JonesHealthChoiceGameTest_PressHealth(void)
{
    JonesHealthChoiceGameTest_bHealthHeld = true;
    JonesHealthChoiceGameTest_Step();
}

static void JonesHealthChoiceGameTest_ReleaseHealth(void)
{
    JonesHealthChoiceGameTest_bHealthHeld = false;
    JonesHealthChoiceGameTest_Step();
}

static void JonesHealthChoiceGameTest_PressLighter(void)
{
    JonesHealthChoiceGameTest_bLighterHeld = true;
    JonesHealthChoiceGameTest_Step();
}

static void JonesHealthChoiceGameTest_ReleaseLighter(void)
{
    JonesHealthChoiceGameTest_bLighterHeld = false;
    JonesHealthChoiceGameTest_Step();
}

static void JonesHealthChoiceGameTest_OpenPadWheel(void)
{
    JonesHealthChoiceGameTest_wheelState.bOpen = true;
    JonesHealthChoiceGameTest_wheelState.pointedPlace = -1;
    JonesHealthChoiceGameTest_bOpenedByPad = true;
}

static void JonesHealthChoiceGameTest_CloseWheel(void)
{
    JonesHealthChoiceGameTest_wheelState.bOpen = false;
    JonesHealthChoiceGameTest_bOpenedByPad = false;
}

static void JonesHealthChoiceGameTest_PointAtPlace(int place)
{
    const float degrees = (float)place * 72.0f;
    const float radians = degrees * 3.14159265358979323846f / 180.0f;
    JonesHealthChoiceGame_OfferWheelFrame(sinf(radians), cosf(radians), false);
    JonesHealthChoiceGameTest_Step();
}

static void JonesHealthChoiceGameTest_ReleaseOnPage(void)
{
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGame_OfferWheelFrame(0.0f, 0.0f, true);
    JonesHealthChoiceGameTest_Step();
}

static void JonesHealthChoiceGameTest_OpenHealingPage(void)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_PressHealth(); // opens the healing page
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
}

static void JonesHealthChoiceGameTest_SetOwnedMask(int mask)
{
    for ( size_t i = 0; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        const int itemId = sithHealthChoice_aItems[i];
        JonesHealthChoiceGameTest_aOwned[itemId]     = (mask & (1 << i)) != 0;
        JonesHealthChoiceGameTest_aAvailable[itemId] = true;
        JonesHealthChoiceGameTest_aDisabled[itemId]  = false;
    }
}

static void JonesHealthChoiceGameTest_ClearMuteRecording(void)
{
    memset(JonesHealthChoiceGameTest_aMuted, 0,
        sizeof(JonesHealthChoiceGameTest_aMuted));
    JonesHealthChoiceGameTest_numMuteCalls   = 0;
    JonesHealthChoiceGameTest_lastMuteKey    = (SithControlFunction)-1;
    JonesHealthChoiceGameTest_numQueued      = 0;
    JonesHealthChoiceGameTest_numOverrides   = 0;
    JonesHealthChoiceGameTest_numSuppressed  = 0;
}

static void JonesHealthChoiceGameTest_ResetState(void)
{
    memset(&JonesHealthChoiceGameTest_playerThing, 0,
        sizeof(JonesHealthChoiceGameTest_playerThing));
    memset(&JonesHealthChoiceGameTest_player, 0,
        sizeof(JonesHealthChoiceGameTest_player));
    JonesHealthChoiceGameTest_playerThing.type = SITH_THING_PLAYER;
    JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.pPlayer =
        &JonesHealthChoiceGameTest_player;
    sithPlayer_g_pLocalPlayerThing     = &JonesHealthChoiceGameTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithCamera_g_stateFlags            = (SithCameraState)0;
    JonesConsole_g_bVisible            = 0;
    jonesCog_g_bShowHealthHUD          = 1;
    JonesHealthChoiceGameTest_bOverlaySuppressed = false;
    JonesHealthChoiceGameTest_bPaused            = false;

    JonesHealthChoiceGameTest_bActive       = true;
    JonesHealthChoiceGameTest_bOpenedByPad  = false;
    JonesHealthChoiceGameTest_bHealthHeld   = false;
    JonesHealthChoiceGameTest_bLighterHeld  = false;
    JonesHealthChoiceGameTest_bFocused      = true;
    memset(&JonesHealthChoiceGameTest_wheelState, 0,
        sizeof(JonesHealthChoiceGameTest_wheelState));
    JonesHealthChoiceGameTest_wheelState.pointedPlace = -1;

    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHealthChoiceGameTest_aOwned); ++i )
    {
        JonesHealthChoiceGameTest_aOwned[i]     = true;
        JonesHealthChoiceGameTest_aAmount[i]    = 1.0f;
        JonesHealthChoiceGameTest_aAvailable[i] = true;
        JonesHealthChoiceGameTest_aDisabled[i]  = false;
    }

    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);
    JonesHealthChoiceGameTest_ClearMuteRecording();
    JonesHealthChoiceGame_Reset();
    JonesHealthChoiceGameTest_ClearMuteRecording();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_ClearMuteRecording();
}

TEST_SETUP(JonesHealthChoiceGame)
{
    JonesHealthChoiceGameTest_ResetState();
}

TEST_TEAR_DOWN(JonesHealthChoiceGame)
{
    JonesHealthChoiceGame_Reset();
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesConsole_g_bVisible         = 0;
    jonesCog_g_bShowHealthHUD      = 1;
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesHealthChoiceGame, InactiveLeavesNothingActiveMutedOrRequested)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);

    sithHealthChoice_RequestUse(39);
    JonesHealthChoiceGameTest_bActive = false;
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    const int chosen = sithHealthChoice_Get();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(chosen, sithHealthChoice_Get());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    JonesHealthChoiceGameTest_ReleaseHealth();

    // Inactive with the pad wheel open changes nothing either.
    JonesHealthChoiceGameTest_bActive = false;
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
}

TEST(JonesHealthChoiceGame, SnapshotReportsPageStateAndEveryPlace)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    JonesHealthChoiceGameTest_aAmount[39] = 3.0f;
    JonesHealthChoiceGameTest_aAmount[49] = 2.0f;
    JonesHealthChoiceGameTest_aDisabled[49] = true;
    JonesHealthChoiceGameTest_aAvailable[38] = false;
    JonesHealthChoiceGameTest_aOwned[48] = false;
    JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.flags |=
        SITH_AF_POISONED;
    sithHealthChoice_Set(48);

    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_TRUE(pSnapshot->bValid);
    TEST_ASSERT_FALSE(pSnapshot->bPageShown);
    TEST_ASSERT_EQUAL_INT(-1, pSnapshot->pointedPlace);
    TEST_ASSERT_FALSE(pSnapshot->bHasPointed);
    TEST_ASSERT_EQUAL_INT(48, pSnapshot->setItem);
    TEST_ASSERT_TRUE(pSnapshot->bPoisoned);

    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_PointAtPlace(1);
    pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_TRUE(pSnapshot->bValid);
    TEST_ASSERT_TRUE(pSnapshot->bPageShown);
    TEST_ASSERT_EQUAL_INT(1, pSnapshot->pointedPlace);
    TEST_ASSERT_TRUE(pSnapshot->bHasPointed);
    TEST_ASSERT_EQUAL_INT(48, pSnapshot->setItem);
    TEST_ASSERT_TRUE(pSnapshot->bPoisoned);

    TEST_ASSERT_EQUAL_INT(39, pSnapshot->aPlaces[0].itemId);
    TEST_ASSERT_EQUAL_INT(3, pSnapshot->aPlaces[0].count);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[0].bCarried);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[0].bUsable);

    // 49 is carried (ignores disabled) but temporarily disabled, so not usable now.
    TEST_ASSERT_EQUAL_INT(49, pSnapshot->aPlaces[1].itemId);
    TEST_ASSERT_EQUAL_INT(2, pSnapshot->aPlaces[1].count);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[1].bCarried);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[1].bUsable);

    // 38 is owned but not available.
    TEST_ASSERT_EQUAL_INT(38, pSnapshot->aPlaces[2].itemId);
    TEST_ASSERT_EQUAL_INT(1, pSnapshot->aPlaces[2].count);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[2].bCarried);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[2].bUsable);

    // 48 is used up, so it is not carried and not usable; the set item still reports 48.
    TEST_ASSERT_EQUAL_INT(48, pSnapshot->aPlaces[3].itemId);
    TEST_ASSERT_EQUAL_INT(0, pSnapshot->aPlaces[3].count);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[3].bCarried);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[3].bUsable);

    // 46 is carried and usable only because Indy is poisoned.
    TEST_ASSERT_EQUAL_INT(46, pSnapshot->aPlaces[4].itemId);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[4].bCarried);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[4].bUsable);
    JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.flags =
        (SithActorFlag)(JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.flags
            & ~SITH_AF_POISONED);
    JonesHealthChoiceGameTest_Step();
    pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_FALSE(pSnapshot->bPoisoned);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[4].bCarried);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[4].bUsable);
}

TEST(JonesHealthChoiceGame, SnapshotStaysThroughClosingFadeAndNewOpeningStartsOnWeapons)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    JonesHealthChoiceGameTest_OpenHealingPage();
    JonesHealthChoiceGameTest_PointAtPlace(2);

    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_TRUE(pSnapshot->bValid);
    TEST_ASSERT_TRUE(pSnapshot->bPageShown);
    TEST_ASSERT_EQUAL_INT(2, pSnapshot->pointedPlace);

    // A normal close keeps the last page for the closing fade.
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_TRUE(pSnapshot->bValid);
    TEST_ASSERT_TRUE(pSnapshot->bPageShown);
    TEST_ASSERT_EQUAL_INT(2, pSnapshot->pointedPlace);

    // A new opening refreshes the snapshot and starts on the weapon page.
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_TRUE(pSnapshot->bValid);
    TEST_ASSERT_FALSE(pSnapshot->bPageShown);
    TEST_ASSERT_EQUAL_INT(-1, pSnapshot->pointedPlace);
    TEST_ASSERT_FALSE(pSnapshot->bHasPointed);

    // Reset clears the snapshot.
    JonesHealthChoiceGame_Reset();
    pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_FALSE(pSnapshot->bValid);
    TEST_ASSERT_FALSE(pSnapshot->bPageShown);
    TEST_ASSERT_EQUAL_INT(-1, pSnapshot->pointedPlace);
}

#else

TEST(JonesHealthChoiceGame, NonQolBuildSnapshotStaysInvalid)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
    TEST_ASSERT_FALSE(pSnapshot->bValid);
    TEST_ASSERT_FALSE(pSnapshot->bPageShown);
    TEST_ASSERT_EQUAL_INT(-1, pSnapshot->pointedPlace);
}

#endif

TEST_GROUP_RUNNER(JonesHealthChoiceGame)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesHealthChoiceGame, InactiveLeavesNothingActiveMutedOrRequested);
    RUN_TEST_CASE(JonesHealthChoiceGame, SnapshotReportsPageStateAndEveryPlace);
    RUN_TEST_CASE(JonesHealthChoiceGame,
        SnapshotStaysThroughClosingFadeAndNewOpeningStartsOnWeapons);
#else
    RUN_TEST_CASE(JonesHealthChoiceGame, NonQolBuildSnapshotStaysInvalid);
#endif
}

static void JonesHealthChoiceGameTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesHealthChoiceGame);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHealthChoiceGameTest_RunAllTests);
}
