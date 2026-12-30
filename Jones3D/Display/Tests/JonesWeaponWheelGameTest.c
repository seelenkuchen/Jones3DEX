// Added: the weapon wheel's game connection. JonesWeaponWheelGame.c and the pure state machine
// are compiled with stubs for the input reader, controls, HUD, simulation state and fixed tick,
// so every active/inactive case, allowed condition, waiting tap or pick and time-scale request
// is observed directly.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Main/JonesFixedTick.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdConfig.h>
#include <std/General/stdControl.h>

#include <math.h>
#include <string.h>

TEST_GROUP(JonesWeaponWheelGame);

SithThing* sithPlayer_g_pLocalPlayerThing;
int        sithPlayerControls_g_bCutsceneMode;
SithCameraState sithCamera_g_stateFlags;
int        JonesConsole_g_bVisible;
float      sithTime_g_secGameTime;
bool JonesWeaponWheelGameTest_IsMovementHeld(void);

static SithThing JonesWeaponWheelGameTest_playerThing;
static SithPlayer JonesWeaponWheelGameTest_player;

static uint32_t JonesWeaponWheelGameTest_msecNow;
static bool     JonesWeaponWheelGameTest_bButtonHeld;
static float    JonesWeaponWheelGameTest_stickX;
static float    JonesWeaponWheelGameTest_stickY;
static bool     JonesWeaponWheelGameTest_bFocused;
static size_t   JonesWeaponWheelGameTest_numReadCalls;

static bool     JonesWeaponWheelGameTest_bModernGamepad;
static bool     JonesWeaponWheelGameTest_bFixedTickEnabled;
static size_t   JonesWeaponWheelGameTest_numJoysticks;

static bool     JonesWeaponWheelGameTest_bOverlaySuppressed;
static bool     JonesWeaponWheelGameTest_bPaused;
static int      JonesWeaponWheelGameTest_bUnableToUseWeapon;

static bool     JonesWeaponWheelGameTest_bOwned[128];
static bool     JonesWeaponWheelGameTest_bAvailable[128];
static float    JonesWeaponWheelGameTest_amounts[128];
static size_t   JonesWeaponWheelGameTest_numInventoryCalls;
static SithWeaponId JonesWeaponWheelGameTest_weaponInHand;

static SithControlFunction JonesWeaponWheelGameTest_aQueued[32];
static size_t   JonesWeaponWheelGameTest_numQueued;

static size_t   JonesWeaponWheelGameTest_numMuteCalls;
static SithControlFunction JonesWeaponWheelGameTest_muteKey;
static bool     JonesWeaponWheelGameTest_bMuted;

static size_t   JonesWeaponWheelGameTest_numTimeScaleCalls;
static float    JonesWeaponWheelGameTest_lastTimeScale;

static size_t   JonesWeaponWheelGameTest_numHoldLookCalls;
static bool     JonesWeaponWheelGameTest_bLookHeld;

static bool     JonesWeaponWheelGameTest_bConfigStarted;
static bool     JonesWeaponWheelGameTest_bConfigEnabled;
static bool     JonesWeaponWheelGameTest_bConfigSlowMotion;
static int      JonesWeaponWheelGameTest_numGetEnabled;
static int      JonesWeaponWheelGameTest_numGetSlowMotion;
static int      JonesWeaponWheelGameTest_numSetEnabled;
static int      JonesWeaponWheelGameTest_numSetSlowMotion;
static bool     JonesWeaponWheelGameTest_lastSetEnabled;
static bool     JonesWeaponWheelGameTest_lastSetSlowMotion;

void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    ++JonesWeaponWheelGameTest_numReadCalls;
    pOut->msecNow     = JonesWeaponWheelGameTest_msecNow;
    pOut->bButtonHeld = JonesWeaponWheelGameTest_bButtonHeld;
    pOut->stickX      = JonesWeaponWheelGameTest_stickX;
    pOut->stickY      = JonesWeaponWheelGameTest_stickY;
    pOut->bFocused    = JonesWeaponWheelGameTest_bFocused;
}

bool JonesHud_IsOverlaySuppressedByMenu(void)
{
    return JonesWeaponWheelGameTest_bOverlaySuppressed;
}

int sithTime_IsPaused(void)
{
    return JonesWeaponWheelGameTest_bPaused ? 1 : 0;
}

bool J3DAPI sithControl_IsModernGamepadStyle(void)
{
    return JonesWeaponWheelGameTest_bModernGamepad;
}

bool JonesFixedTick_IsEnabled(void)
{
    return JonesWeaponWheelGameTest_bFixedTickEnabled;
}

size_t stdControl_GetNumJoysticks(void)
{
    return JonesWeaponWheelGameTest_numJoysticks;
}

void JonesFixedTick_RequestTimeScale(float scale)
{
    ++JonesWeaponWheelGameTest_numTimeScaleCalls;
    JonesWeaponWheelGameTest_lastTimeScale = scale;
}

void J3DAPI sithControl_SetGamepadKeyMuted(SithControlFunction keyId, bool bMuted)
{
    ++JonesWeaponWheelGameTest_numMuteCalls;
    JonesWeaponWheelGameTest_muteKey = keyId;
    JonesWeaponWheelGameTest_bMuted  = bMuted;
}

void J3DAPI sithControl_QueueKeyPress(SithControlFunction keyId)
{
    if ( JonesWeaponWheelGameTest_numQueued < STD_ARRAYLEN(JonesWeaponWheelGameTest_aQueued) )
    {
        JonesWeaponWheelGameTest_aQueued[JonesWeaponWheelGameTest_numQueued] = keyId;
    }
    ++JonesWeaponWheelGameTest_numQueued;
}

void J3DAPI sithModernCamera_HoldLook(bool bHold)
{
    ++JonesWeaponWheelGameTest_numHoldLookCalls;
    JonesWeaponWheelGameTest_bLookHeld = bHold;
}

int sithWeapon_IsLocalPlayerUnableToUseWeapon(void)
{
    return JonesWeaponWheelGameTest_bUnableToUseWeapon;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    ++JonesWeaponWheelGameTest_numInventoryCalls;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelGameTest_bOwned)
            && JonesWeaponWheelGameTest_bOwned[typeId]
        ? JonesWeaponWheelGameTest_amounts[typeId]
        : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    ++JonesWeaponWheelGameTest_numInventoryCalls;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelGameTest_bAvailable)
        && JonesWeaponWheelGameTest_bAvailable[typeId];
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponWheelGameTest_weaponInHand;
}

SithWeaponId J3DAPI sithQuickSelect_GetDrawWeapon(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponWheelGameTest_weaponInHand;
}

bool J3DAPI sithQuickSelect_CarriesHealthItem(SithThing* pThing, int itemId)
{
    (void)pThing;
    (void)itemId;
    return false;
}

bool J3DAPI sithQuickSelect_CanUseHealthItemNow(SithThing* pThing, int itemId)
{
    (void)pThing;
    (void)itemId;
    return false;
}

SithControlFunction J3DAPI sithWeapon_GetControlKeyForWeapon(SithWeaponId weaponID)
{
    switch ( weaponID )
    {
        case SITHWEAPON_FISTS:      return SITHCONTROL_WSELECT0;
        case SITHWEAPON_WHIP:       return SITHCONTROL_WSELECT1;
        case SITHWEAPON_PISTOL:     return SITHCONTROL_WSELECT2;
        case SITHWEAPON_TOKAREV:    return SITHCONTROL_WSELECT3;
        case SITHWEAPON_MAUSER:     return SITHCONTROL_WSELECT4;
        case SITHWEAPON_SIMONOV:    return SITHCONTROL_WSELECT5;
        case SITHWEAPON_MACHETE:    return SITHCONTROL_WSELECT6;
        case SITHWEAPON_SUBMACHINE: return SITHCONTROL_WSELECT7;
        case SITHWEAPON_SHOTGUN:    return SITHCONTROL_WSELECT8;
        case SITHWEAPON_BAZOOKA:    return SITHCONTROL_WSELECT9;
        case SITHWEAPON_GRENADE:    return SITHCONTROL_WSELECT10;
        case SITHWEAPON_SATCHEL:    return SITHCONTROL_WSELECT11;
        default:                    return (SithControlFunction)-1;
    }
}

bool stdConfig_HasStarted(void)
{
    return JonesWeaponWheelGameTest_bConfigStarted;
}

bool J3DAPI stdConfig_GetBool(const char* pKey, bool bDefaultValue)
{
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL) == 0 )
    {
        ++JonesWeaponWheelGameTest_numGetEnabled;
        return JonesWeaponWheelGameTest_bConfigEnabled;
    }
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION) == 0 )
    {
        ++JonesWeaponWheelGameTest_numGetSlowMotion;
        return JonesWeaponWheelGameTest_bConfigSlowMotion;
    }
    return bDefaultValue;
}

bool J3DAPI stdConfig_SetBool(const char* pKey, bool bValue)
{
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL) == 0 )
    {
        ++JonesWeaponWheelGameTest_numSetEnabled;
        JonesWeaponWheelGameTest_lastSetEnabled = bValue;
        return true;
    }
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION) == 0 )
    {
        ++JonesWeaponWheelGameTest_numSetSlowMotion;
        JonesWeaponWheelGameTest_lastSetSlowMotion = bValue;
        return true;
    }
    return false;
}

static void JonesWeaponWheelGameTest_ClearRecording(void)
{
    JonesWeaponWheelGameTest_numReadCalls        = 0;
    JonesWeaponWheelGameTest_numQueued           = 0;
    JonesWeaponWheelGameTest_numMuteCalls        = 0;
    JonesWeaponWheelGameTest_muteKey             = (SithControlFunction)0;
    JonesWeaponWheelGameTest_bMuted              = false;
    JonesWeaponWheelGameTest_numTimeScaleCalls   = 0;
    JonesWeaponWheelGameTest_lastTimeScale       = 0.0f;
    JonesWeaponWheelGameTest_numHoldLookCalls    = 0;
    JonesWeaponWheelGameTest_bLookHeld           = false;
    JonesWeaponWheelGameTest_numInventoryCalls   = 0;
}

static void JonesWeaponWheelGameTest_Step(void)
{
    JonesWeaponWheelGame_UpdateFrame();
}

static void JonesWeaponWheelGameTest_SetupActive(void)
{
    memset(&JonesWeaponWheelGameTest_playerThing, 0,
        sizeof(JonesWeaponWheelGameTest_playerThing));
    memset(&JonesWeaponWheelGameTest_player, 0, sizeof(JonesWeaponWheelGameTest_player));
    JonesWeaponWheelGameTest_playerThing.type = SITH_THING_PLAYER;
    JonesWeaponWheelGameTest_playerThing.thingInfo.actorInfo.pPlayer =
        &JonesWeaponWheelGameTest_player;
    sithPlayer_g_pLocalPlayerThing = &JonesWeaponWheelGameTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithCamera_g_stateFlags            = (SithCameraState)0;
    JonesConsole_g_bVisible            = 0;
    sithTime_g_secGameTime             = 10.0f;

    JonesWeaponWheelGameTest_bModernGamepad     = true;
    JonesWeaponWheelGameTest_bFixedTickEnabled  = true;
    JonesWeaponWheelGameTest_numJoysticks       = 1;
    JonesWeaponWheelGameTest_bOverlaySuppressed = false;
    JonesWeaponWheelGameTest_bPaused            = false;
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelGameTest_weaponInHand       = SITHWEAPON_NO_WEAPON;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesWeaponWheelGameTest_bOwned); ++i )
    {
        JonesWeaponWheelGameTest_bOwned[i]     = true;
        JonesWeaponWheelGameTest_bAvailable[i] = true;
        JonesWeaponWheelGameTest_amounts[i]    = 1.0f;
    }

    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_stickX      = 0.0f;
    JonesWeaponWheelGameTest_stickY      = 0.0f;
    JonesWeaponWheelGameTest_bFocused    = true;

    JonesWeaponWheelGameTest_bConfigStarted = false;
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);

    JonesWeaponWheelGame_Reset();
    JonesWeaponWheelGameTest_ClearRecording();

    // One active released frame clears the reset's release latch and syncs the last button state.
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_ClearRecording();
}

#ifdef J3D_QOL_IMPROVEMENTS
static bool JonesWeaponWheelGameTest_TryHoldOpen(void)
{
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow     = 1000u + JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelGameTest_Step();
    return JonesWeaponWheelGame_GetState()->bOpen;
}

static void JonesWeaponWheelGameTest_PointAtPlace(int place)
{
    const float radians = (float)place * 30.0f * 3.14159265358979323846f / 180.0f;
    JonesWeaponWheelGameTest_stickX = sinf(radians);
    JonesWeaponWheelGameTest_stickY = cosf(radians);
}
#endif

TEST_SETUP(JonesWeaponWheelGame)
{
    JonesWeaponWheelGameTest_bConfigStarted = false;
    JonesWeaponWheelGameTest_bConfigEnabled = true;
    JonesWeaponWheelGameTest_bConfigSlowMotion = true;
    JonesWeaponWheelGameTest_numGetEnabled = 0;
    JonesWeaponWheelGameTest_numGetSlowMotion = 0;
    JonesWeaponWheelGameTest_numSetEnabled = 0;
    JonesWeaponWheelGameTest_numSetSlowMotion = 0;
}

TEST_TEAR_DOWN(JonesWeaponWheelGame)
{
    JonesWeaponWheelGameTest_bConfigStarted = false;
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesConsole_g_bVisible = 0;
    sithTime_g_secGameTime = 0.0f;
}

TEST(JonesWeaponWheelGame, InactiveLeavesMuteAndLookOffInEveryInactiveCase)
{
    for ( int inactive = 0; inactive < 4; ++inactive )
    {
        JonesWeaponWheelGameTest_SetupActive();

        if ( inactive == 0 )
        {
            JonesWeaponWheelGameTest_bConfigStarted = false;
            JonesWeaponWheelGame_SetEnabled(false);
        }
        else if ( inactive == 1 )
        {
            JonesWeaponWheelGameTest_bModernGamepad = false;
        }
        else if ( inactive == 2 )
        {
            JonesWeaponWheelGameTest_bFixedTickEnabled = false;
        }
        else
        {
            JonesWeaponWheelGameTest_numJoysticks = 0;
        }

        // Pretend a previous frame left them on, so the frame has to turn them off.
        JonesWeaponWheelGameTest_bMuted    = true;
        JonesWeaponWheelGameTest_bLookHeld = true;
        JonesWeaponWheelGameTest_ClearRecording();
        JonesWeaponWheelGameTest_bMuted    = true;
        JonesWeaponWheelGameTest_bLookHeld = true;

        JonesWeaponWheelGameTest_Step();

        TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numMuteCalls);
        TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
            (int)JonesWeaponWheelGameTest_muteKey);
        TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_bMuted);
        TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numHoldLookCalls);
        TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_bLookHeld);
        TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numReadCalls);
        TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);
        TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);
    }
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesWeaponWheelGame, ActiveMutesAndReadsEveryFrame)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_Step();

    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numReadCalls);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numMuteCalls);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE, (int)JonesWeaponWheelGameTest_muteKey);
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_bMuted);
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);
    TEST_ASSERT_EQUAL_INT(12 * 2, (int)JonesWeaponWheelGameTest_numInventoryCalls);
}

TEST(JonesWeaponWheelGame, AllowedExcludesEachInactiveGameState)
{
    JonesWeaponWheelGameTest_SetupActive();
    sithPlayer_g_pLocalPlayerThing = NULL;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_SetupActive();
    sithPlayerControls_g_bCutsceneMode = 1;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_SetupActive();
    sithCamera_g_stateFlags = SITHCAMERA_STATE_CUTSCENE;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bOverlaySuppressed = true;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bPaused = true;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_SetupActive();
    JonesConsole_g_bVisible = 1;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_playerThing.thingInfo.actorInfo.bControlsDisabled = 1;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_playerThing.thingInfo.actorInfo.flags |= SITH_AF_CONTROLSDISABLED;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    const uint32_t aVehicles[] = { SITH_PF_JEEP, SITH_PF_RAFT, SITH_PF_MINECAR };
    for ( size_t i = 0; i < STD_ARRAYLEN(aVehicles); ++i )
    {
        JonesWeaponWheelGameTest_SetupActive();
        JonesWeaponWheelGameTest_playerThing.moveInfo.physics.flags = aVehicles[i];
        TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());
    }
}

TEST(JonesWeaponWheelGame, OpeningNeedsWeaponsUsableOrInTheAirAndJumpKeepsItOpen)
{
    // Grounded and unable to use weapons: the wheel does not open.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_STILL;
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_TryHoldOpen());

    // In the air: it opens although weapons cannot be used; once open, landing (still unable)
    // does not close it.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_TryHoldOpen());

    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_STILL;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);

    // A pick made while unable waits instead of being queued.
    JonesWeaponWheelGameTest_PointAtPlace(1);
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);

    // Once weapons can be used, the waiting pick is queued on the next rendered frame.
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT2, (int)JonesWeaponWheelGameTest_aQueued[0]);

    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numQueued);
}

TEST(JonesWeaponWheelGame, TapQueuesToggleOnReleaseAndPickQueuesTheSelectKey)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow = 1080u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1080u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponWheelGameTest_aQueued[0]);

    // Hold, point at Tokarev (place 2), release: WSELECT3.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelGameTest_PointAtPlace(2);
    JonesWeaponWheelGameTest_msecNow = 1210u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1220u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT3, (int)JonesWeaponWheelGameTest_aQueued[0]);
}

TEST(JonesWeaponWheelGame, OpenFrameHoldsMovementAndRequestsSlowMotionEveryFrame)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);

    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, JonesWeaponWheelGameTest_lastTimeScale);

    JonesWeaponWheelGameTest_msecNow = 1210u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(2, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, JonesWeaponWheelGameTest_lastTimeScale);

    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1220u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(2, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);

    // Slow motion switched off: the wheel still opens and holds movement, never asks for the scale.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bConfigStarted = false;
    JonesWeaponWheelGame_SetSlowMotionEnabled(false);
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow = 1210u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);
}

TEST(JonesWeaponWheelGame, WaitingTapQueuesWhenUsableAndDropsAfterOneGameSecond)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    sithTime_g_secGameTime = 10.0f;

    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow     = 1080u;
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);

    // Usable before the deadline: queued.
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponWheelGameTest_aQueued[0]);

    // Another tap while unable, then a full second of game time passes: dropped.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    sithTime_g_secGameTime = 10.0f;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow     = 1080u;
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);

    sithTime_g_secGameTime = 11.0f;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);
}

TEST(JonesWeaponWheelGame, NewPressResetAndNotAllowedDropAWaitingAction)
{
    // New press drops the pending action.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow     = 1080u;
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);

    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1090u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);

    // Reset drops it.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow     = 1080u;
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGame_Reset();
    JonesWeaponWheelGameTest_ClearRecording();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step(); // clears the reset release latch
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);

    // Not allowed drops it.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelGameTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow     = 1080u;
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bOverlaySuppressed = true;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bOverlaySuppressed = false;
    JonesWeaponWheelGameTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);
}

TEST(JonesWeaponWheelGame, PlacesComeFromInventoryAndWeaponInHand)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bOwned[SITHWEAPON_SHOTGUN] = false;
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();

    // Shotgun is place 6; pointing there sends nothing.
    JonesWeaponWheelGameTest_PointAtPlace(6);
    JonesWeaponWheelGameTest_msecNow = 1210u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1220u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);

    // Pointing at the weapon in hand also sends nothing.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_weaponInHand = SITHWEAPON_PISTOL;
    JonesWeaponWheelGameTest_bButtonHeld  = true;
    JonesWeaponWheelGameTest_msecNow      = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_PointAtPlace(1);
    JonesWeaponWheelGameTest_msecNow = 1210u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1220u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numQueued);
}

TEST(JonesWeaponWheelGame, ClosingWithStickPushedKeepsMovementUntilStickIsCentred)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_PointAtPlace(2);
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);

    JonesWeaponWheelGameTest_ClearRecording();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1210u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);

    // Below 0.3 releases the movement hold on the next frame.
    JonesWeaponWheelGameTest_stickX = 0.1f;
    JonesWeaponWheelGameTest_stickY = 0.1f;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());

    // Closing because the game stopped allowing the wheel (menu/overlay) releases at once.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_PointAtPlace(3);
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_PointAtPlace(3);
    JonesWeaponWheelGameTest_msecNow = 1210u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_ClearRecording();
    JonesWeaponWheelGameTest_bOverlaySuppressed = true;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);
}

TEST(JonesWeaponWheelGame, PostCloseMovementReleasesAfterFourHundredMilliseconds)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_PointAtPlace(2);
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);

    JonesWeaponWheelGameTest_ClearRecording();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1210u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());

    JonesWeaponWheelGameTest_msecNow = 1210u + 399u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);

    JonesWeaponWheelGameTest_msecNow = 1210u + 400u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);
}

TEST(JonesWeaponWheelGame, TapNeverStartsThePostCloseMovementHold)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_PointAtPlace(4);
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1080u;
    JonesWeaponWheelGameTest_Step();

    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponWheelGameTest_aQueued[0]);
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelGameTest_numTimeScaleCalls);

    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());
}

TEST(JonesWeaponWheelGame, ResetAndInactiveDropThePostCloseMovementHold)
{
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_PointAtPlace(5);
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1210u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());

    JonesWeaponWheelGame_Reset();
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());

    // Closing again then becoming inactive releases it on the inactive frame too.
    JonesWeaponWheelGameTest_SetupActive();
    JonesWeaponWheelGameTest_bButtonHeld = true;
    JonesWeaponWheelGameTest_msecNow     = 1000u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_PointAtPlace(5);
    JonesWeaponWheelGameTest_msecNow = 1200u;
    JonesWeaponWheelGameTest_Step();
    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow     = 1210u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_IsMovementHeld());

    JonesWeaponWheelGameTest_bModernGamepad = false;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGameTest_IsMovementHeld());
}

TEST(JonesWeaponWheelGame, ActiveQueryFollowsSettingStyleAndGamepad)
{
    JonesWeaponWheelGameTest_SetupActive();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());

    JonesWeaponWheelGameTest_bModernGamepad = false;
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelGameTest_bModernGamepad = true;

    JonesWeaponWheelGameTest_bFixedTickEnabled = false;
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelGameTest_bFixedTickEnabled = true;

    JonesWeaponWheelGameTest_numJoysticks = 0;
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelGameTest_numJoysticks = 1;

    JonesWeaponWheelGameTest_bConfigStarted = false;
    JonesWeaponWheelGame_SetEnabled(false);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelGame_SetEnabled(true);
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());
}

TEST(JonesWeaponWheelGame, SnapshotReflectsStatusesAndCountsWhileOpen)
{
    JonesWeaponWheelGameTest_SetupActive();
    SithPlayer* pPlayer = &JonesWeaponWheelGameTest_player;
    pPlayer->aItems[SITHWEAPON_WHIP].status = SITHINVENTORY_ITEM_FOUND;
    pPlayer->aItems[SITHWEAPON_PISTOL].status =
        (SithInventoryItemStatus)(SITHINVENTORY_ITEM_FOUND | SITHINVENTORY_ITEM_DISABLED);
    pPlayer->aItems[SITHWEAPON_TOKAREV].status = SITHINVENTORY_ITEM_FOUND;
    pPlayer->aItems[SITHWEAPON_MAUSER].status = SITHINVENTORY_ITEM_FOUND;
    pPlayer->aItems[SITHWEAPON_SIMONOV].status = SITHINVENTORY_ITEM_FOUND;
    pPlayer->aItems[SITHWEAPON_MACHETE].status = SITHINVENTORY_ITEM_FOUND;
    pPlayer->aItems[SITHWEAPON_FISTS].status = SITHINVENTORY_ITEM_FOUND;
    JonesWeaponWheelGameTest_playerThing.thingInfo.actorInfo.flags |=
        SITH_AF_ELECTRICWHIP;
    JonesWeaponWheelGameTest_weaponInHand = SITHWEAPON_WHIP;

    JonesWeaponWheelGameTest_amounts[SITHWEAPON_WHIP]    = 1.0f;
    JonesWeaponWheelGameTest_amounts[SITHWEAPON_PISTOL]  = 4.0f;
    JonesWeaponWheelGameTest_amounts[SITHWEAPON_TOKAREV] = 0.0f;
    JonesWeaponWheelGameTest_amounts[SITHWEAPON_MAUSER]  = 5.0f;
    JonesWeaponWheelGameTest_amounts[SITHWEAPON_SIMONOV] = 1.0f;
    JonesWeaponWheelGameTest_amounts[SITHWEAPON_SATCHEL] = 0.0f;
    JonesWeaponWheelGameTest_amounts[SITHWEAPON_MACHETE] = 4.0f;
    JonesWeaponWheelGameTest_amounts[SITHWEAPON_FISTS]   = 5.0f;
    JonesWeaponWheelGameTest_bAvailable[SITHWEAPON_PISTOL]  = false;
    JonesWeaponWheelGameTest_bOwned[SITHWEAPON_TOKAREV]     = false;
    JonesWeaponWheelGameTest_bAvailable[SITHWEAPON_TOKAREV] = false;

    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_TryHoldOpen());
    const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
    TEST_ASSERT_TRUE(pSnapshot->bValid);
    TEST_ASSERT_EQUAL_INT(0, pSnapshot->pointedPlace); // whip in hand is the top place

    // Whip place: electric whip shows its amount, and the place is usable.
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[0].bFound);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[0].bUsable);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[0].bDisabled);
    TEST_ASSERT_EQUAL_INT(1, pSnapshot->aPlaces[0].count);

    // Pistol: found, disabled and unavailable, so not usable.
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[1].bFound);
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[1].bDisabled);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[1].bUsable);
    TEST_ASSERT_EQUAL_INT(4, pSnapshot->aPlaces[1].count);

    // Tokarev: found at zero shows 0 even though it is not owned.
    TEST_ASSERT_TRUE(pSnapshot->aPlaces[2].bFound);
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[2].bUsable);
    TEST_ASSERT_EQUAL_INT(0, pSnapshot->aPlaces[2].count);

    // Mauser at 5 shows 5; Simonov at 1 shows none.
    TEST_ASSERT_EQUAL_INT(5, pSnapshot->aPlaces[3].count);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE, pSnapshot->aPlaces[4].count);

    // A satchel never marked found has no count.
    TEST_ASSERT_FALSE(pSnapshot->aPlaces[9].bFound);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE, pSnapshot->aPlaces[9].count);

    // Machete and fists never show a count.
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE, pSnapshot->aPlaces[10].count);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_COUNT_NONE, pSnapshot->aPlaces[11].count);

    // Pointing updates the snapshot's place while open; closing keeps it until a reset.
    JonesWeaponWheelGameTest_PointAtPlace(3);
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetSnapshot()->pointedPlace);

    JonesWeaponWheelGameTest_bButtonHeld = false;
    JonesWeaponWheelGameTest_msecNow += 10u;
    JonesWeaponWheelGameTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetSnapshot()->bValid);
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetSnapshot()->pointedPlace);

    JonesWeaponWheelGame_Reset();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetSnapshot()->bValid);
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheelGame_GetSnapshot()->pointedPlace);
}

#endif // J3D_QOL_IMPROVEMENTS

TEST(JonesWeaponWheelGame, PlaceWeaponReturnsTheFixedOrder)
{
    const SithWeaponId aExpected[JONESWEAPONWHEEL_NUMPLACES] = {
        SITHWEAPON_WHIP,
        SITHWEAPON_PISTOL,
        SITHWEAPON_TOKAREV,
        SITHWEAPON_MAUSER,
        SITHWEAPON_SIMONOV,
        SITHWEAPON_SUBMACHINE,
        SITHWEAPON_SHOTGUN,
        SITHWEAPON_BAZOOKA,
        SITHWEAPON_GRENADE,
        SITHWEAPON_SATCHEL,
        SITHWEAPON_MACHETE,
        SITHWEAPON_FISTS,
    };
    for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
    {
        TEST_ASSERT_EQUAL_INT((int)aExpected[place],
            (int)JonesWeaponWheelGame_GetPlaceWeapon(place));
    }
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, (int)JonesWeaponWheelGame_GetPlaceWeapon(-1));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)JonesWeaponWheelGame_GetPlaceWeapon(JONESWEAPONWHEEL_NUMPLACES));
}

TEST(JonesWeaponWheelGame, LoadConfigReadsDefaultsWithoutWritingAndSettersWriteOnChange)
{
    JonesWeaponWheelGameTest_bConfigStarted     = true;
    JonesWeaponWheelGameTest_bConfigEnabled     = true;
    JonesWeaponWheelGameTest_bConfigSlowMotion  = true;
    JonesWeaponWheelGameTest_numGetEnabled      = 0;
    JonesWeaponWheelGameTest_numGetSlowMotion   = 0;
    JonesWeaponWheelGameTest_numSetEnabled      = 0;
    JonesWeaponWheelGameTest_numSetSlowMotion   = 0;

    JonesWeaponWheelGame_LoadConfig();
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(true, false) ? 1 : 0,
        JonesWeaponWheelGame_IsEnabled() ? 1 : 0);
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(true, false) ? 1 : 0,
        JonesWeaponWheelGame_IsSlowMotionEnabled() ? 1 : 0);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGameTest_numSetEnabled);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGameTest_numSetSlowMotion);
#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGameTest_numGetEnabled);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGameTest_numGetSlowMotion);
#else
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGameTest_numGetEnabled);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGameTest_numGetSlowMotion);
#endif

#ifdef J3D_QOL_IMPROVEMENTS
    JonesWeaponWheelGameTest_bConfigEnabled    = false;
    JonesWeaponWheelGameTest_bConfigSlowMotion = false;
    JonesWeaponWheelGame_LoadConfig();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsEnabled());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsSlowMotionEnabled());
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGameTest_numSetEnabled);

    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsEnabled());
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsSlowMotionEnabled());
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGameTest_numSetEnabled);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGameTest_numSetSlowMotion);
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_lastSetEnabled);
    TEST_ASSERT_TRUE(JonesWeaponWheelGameTest_lastSetSlowMotion);

    // Setting the same value writes nothing.
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGameTest_numSetEnabled);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGameTest_numSetSlowMotion);
#else
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsEnabled());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsSlowMotionEnabled());
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGameTest_numSetEnabled);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGameTest_numSetSlowMotion);
#endif
}

TEST_GROUP_RUNNER(JonesWeaponWheelGame)
{
    RUN_TEST_CASE(JonesWeaponWheelGame, InactiveLeavesMuteAndLookOffInEveryInactiveCase);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesWeaponWheelGame, ActiveMutesAndReadsEveryFrame);
    RUN_TEST_CASE(JonesWeaponWheelGame, AllowedExcludesEachInactiveGameState);
    RUN_TEST_CASE(JonesWeaponWheelGame, OpeningNeedsWeaponsUsableOrInTheAirAndJumpKeepsItOpen);
    RUN_TEST_CASE(JonesWeaponWheelGame, TapQueuesToggleOnReleaseAndPickQueuesTheSelectKey);
    RUN_TEST_CASE(JonesWeaponWheelGame, OpenFrameHoldsMovementAndRequestsSlowMotionEveryFrame);
    RUN_TEST_CASE(JonesWeaponWheelGame, WaitingTapQueuesWhenUsableAndDropsAfterOneGameSecond);
    RUN_TEST_CASE(JonesWeaponWheelGame, NewPressResetAndNotAllowedDropAWaitingAction);
    RUN_TEST_CASE(JonesWeaponWheelGame, PlacesComeFromInventoryAndWeaponInHand);
    RUN_TEST_CASE(JonesWeaponWheelGame, ClosingWithStickPushedKeepsMovementUntilStickIsCentred);
    RUN_TEST_CASE(JonesWeaponWheelGame, PostCloseMovementReleasesAfterFourHundredMilliseconds);
    RUN_TEST_CASE(JonesWeaponWheelGame, TapNeverStartsThePostCloseMovementHold);
    RUN_TEST_CASE(JonesWeaponWheelGame, ResetAndInactiveDropThePostCloseMovementHold);
    RUN_TEST_CASE(JonesWeaponWheelGame, ActiveQueryFollowsSettingStyleAndGamepad);
    RUN_TEST_CASE(JonesWeaponWheelGame, SnapshotReflectsStatusesAndCountsWhileOpen);
#endif
    RUN_TEST_CASE(JonesWeaponWheelGame, PlaceWeaponReturnsTheFixedOrder);
    RUN_TEST_CASE(JonesWeaponWheelGame, LoadConfigReadsDefaultsWithoutWritingAndSettersWriteOnChange);
}

static void JonesWeaponWheelGameTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelGame);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelGameTest_RunAllTests);
}
