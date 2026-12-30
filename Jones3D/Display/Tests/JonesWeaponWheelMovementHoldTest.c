// Added: the weapon wheel's left-stick movement hold: held while open and after a normal close
// until centred or 400 ms, released at once on every other close, and the camera's right stick
// left free. JonesWeaponWheelGame.c and the pure state machine are compiled with the same stubs
// as the game test, plus a stdControl axis-hold recorder and the HUD visibility flag.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Play/jonesCog.h>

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

TEST_GROUP(JonesWeaponWheelMovementHold);

SithThing*      sithPlayer_g_pLocalPlayerThing;
int             sithPlayerControls_g_bCutsceneMode;
SithCameraState sithCamera_g_stateFlags;
int             JonesConsole_g_bVisible;
int             jonesCog_g_bShowHealthHUD;
float           sithTime_g_secGameTime;

static SithThing JonesWeaponWheelMovementHoldTest_playerThing;
static SithPlayer JonesWeaponWheelMovementHoldTest_player;

static uint32_t JonesWeaponWheelMovementHoldTest_msecNow;
static bool     JonesWeaponWheelMovementHoldTest_bButtonHeld;
static float    JonesWeaponWheelMovementHoldTest_stickX;
static float    JonesWeaponWheelMovementHoldTest_stickY;
static bool     JonesWeaponWheelMovementHoldTest_bFocused;

static bool   JonesWeaponWheelMovementHoldTest_bModernGamepad;
static bool   JonesWeaponWheelMovementHoldTest_bFixedTickEnabled;
static size_t JonesWeaponWheelMovementHoldTest_numJoysticks;

static bool JonesWeaponWheelMovementHoldTest_bOverlaySuppressed;
static bool JonesWeaponWheelMovementHoldTest_bPaused;
static int  JonesWeaponWheelMovementHoldTest_bUnableToUseWeapon;

static bool       JonesWeaponWheelMovementHoldTest_bOwned[128];
static bool       JonesWeaponWheelMovementHoldTest_bAvailable[128];
static float      JonesWeaponWheelMovementHoldTest_amounts[128];
static SithWeaponId JonesWeaponWheelMovementHoldTest_weaponInHand;

static SithControlFunction JonesWeaponWheelMovementHoldTest_aQueued[32];
static size_t JonesWeaponWheelMovementHoldTest_numQueued;

static bool     JonesWeaponWheelMovementHoldTest_bLookHeld;
static size_t   JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls;
static size_t   JonesWeaponWheelMovementHoldTest_numTimeScaleCalls;
static bool     JonesWeaponWheelMovementHoldTest_aAxisHeld[STDCONTROL_MAX_AXES];

void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    pOut->msecNow     = JonesWeaponWheelMovementHoldTest_msecNow;
    pOut->bButtonHeld = JonesWeaponWheelMovementHoldTest_bButtonHeld;
    pOut->stickX      = JonesWeaponWheelMovementHoldTest_stickX;
    pOut->stickY      = JonesWeaponWheelMovementHoldTest_stickY;
    pOut->bFocused    = JonesWeaponWheelMovementHoldTest_bFocused;
}

void JonesWeaponWheelInput_Reset(void)
{
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    pOut->bLeftHeld    = false;
    pOut->bRightHeld   = false;
    pOut->bHealthHeld  = false;
    pOut->bLighterHeld = false;
    pOut->bFocused     = JonesWeaponWheelMovementHoldTest_bFocused;
}

void stdControl_SetAxisHeld(size_t axisId, bool bHeld)
{
    const size_t aid = STDCONTROL_GETAID(axisId);
    if ( aid < STD_ARRAYLEN(JonesWeaponWheelMovementHoldTest_aAxisHeld) )
    {
        JonesWeaponWheelMovementHoldTest_aAxisHeld[aid] = bHeld;
    }
}

bool JonesHud_IsOverlaySuppressedByMenu(void)
{
    return JonesWeaponWheelMovementHoldTest_bOverlaySuppressed;
}

int sithTime_IsPaused(void)
{
    return JonesWeaponWheelMovementHoldTest_bPaused ? 1 : 0;
}

bool J3DAPI sithControl_IsModernGamepadStyle(void)
{
    return JonesWeaponWheelMovementHoldTest_bModernGamepad;
}

bool J3DAPI sithControl_IsModernKeyboardStyle(void)
{
    return false;
}

bool J3DAPI sithControl_IsKeyboardKeyBound(size_t controlId)
{
    (void)controlId;
    return false;
}

bool JonesFixedTick_IsEnabled(void)
{
    return JonesWeaponWheelMovementHoldTest_bFixedTickEnabled;
}

size_t stdControl_GetNumJoysticks(void)
{
    return JonesWeaponWheelMovementHoldTest_numJoysticks;
}

void JonesFixedTick_RequestTimeScale(float scale)
{
    (void)scale;
    ++JonesWeaponWheelMovementHoldTest_numTimeScaleCalls;
}

void J3DAPI sithControl_SetGamepadKeyMuted(SithControlFunction keyId, bool bMuted)
{
    (void)keyId;
    (void)bMuted;
}

void J3DAPI sithControl_SetDeviceKeyMuted(SithControlFunction keyId,
    SithControlDevice device, bool bMuted)
{
    (void)keyId;
    (void)device;
    (void)bMuted;
}

void J3DAPI sithControl_QueueKeyPress(SithControlFunction keyId)
{
    if ( JonesWeaponWheelMovementHoldTest_numQueued
        < STD_ARRAYLEN(JonesWeaponWheelMovementHoldTest_aQueued) )
    {
        JonesWeaponWheelMovementHoldTest_aQueued[JonesWeaponWheelMovementHoldTest_numQueued]
            = keyId;
    }
    ++JonesWeaponWheelMovementHoldTest_numQueued;
}

void J3DAPI sithModernCamera_HoldLook(bool bHold)
{
    JonesWeaponWheelMovementHoldTest_bLookHeld = bHold;
    if ( bHold )
    {
        ++JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls;
    }
}

int sithWeapon_IsLocalPlayerUnableToUseWeapon(void)
{
    return JonesWeaponWheelMovementHoldTest_bUnableToUseWeapon;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelMovementHoldTest_bOwned)
            && JonesWeaponWheelMovementHoldTest_bOwned[typeId]
        ? JonesWeaponWheelMovementHoldTest_amounts[typeId]
        : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelMovementHoldTest_bAvailable)
        && JonesWeaponWheelMovementHoldTest_bAvailable[typeId];
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponWheelMovementHoldTest_weaponInHand;
}

SithWeaponId J3DAPI sithQuickSelect_GetDrawWeapon(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponWheelMovementHoldTest_weaponInHand;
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
    return weaponID == SITHWEAPON_NO_WEAPON
        ? (SithControlFunction)-1
        : SITHCONTROL_WSELECT0;
}

bool stdConfig_HasStarted(void)
{
    return false;
}

bool J3DAPI stdConfig_GetBool(const char* pKey, bool bDefaultValue)
{
    (void)pKey;
    return bDefaultValue;
}

bool J3DAPI stdConfig_SetBool(const char* pKey, bool bValue)
{
    (void)pKey;
    (void)bValue;
    return true;
}

static bool JonesWeaponWheelMovementHoldTest_AllLeftStickHeld(void)
{
    for ( size_t joyNum = 0; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        if ( !JonesWeaponWheelMovementHoldTest_aAxisHeld[
                STDCONTROL_GET_JOYSTICK_AXIS_X(joyNum)]
            || !JonesWeaponWheelMovementHoldTest_aAxisHeld[
                STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum)] )
        {
            return false;
        }
    }

    return true;
}

static bool JonesWeaponWheelMovementHoldTest_AnyRightStickHeld(void)
{
    for ( size_t joyNum = 0; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        if ( JonesWeaponWheelMovementHoldTest_aAxisHeld[
                STDCONTROL_GET_JOYSTICK_AXIS_RX(joyNum)]
            || JonesWeaponWheelMovementHoldTest_aAxisHeld[
                STDCONTROL_GET_JOYSTICK_AXIS_RY(joyNum)] )
        {
            return true;
        }
    }

    return false;
}

static bool JonesWeaponWheelMovementHoldTest_NoAxisHeld(void)
{
    for ( size_t aid = 0; aid < STDCONTROL_MAX_AXES; ++aid )
    {
        if ( JonesWeaponWheelMovementHoldTest_aAxisHeld[aid] )
        {
            return false;
        }
    }

    return true;
}

static void JonesWeaponWheelMovementHoldTest_ClearRecording(void)
{
    JonesWeaponWheelMovementHoldTest_numQueued            = 0;
    JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls = 0;
    JonesWeaponWheelMovementHoldTest_numTimeScaleCalls    = 0;
}

static void JonesWeaponWheelMovementHoldTest_Step(void)
{
    JonesWeaponWheelGame_UpdateFrame();
}

static void JonesWeaponWheelMovementHoldTest_PointAtPlace(int place)
{
    const float radians = (float)place * 30.0f * 3.14159265358979323846f / 180.0f;
    JonesWeaponWheelMovementHoldTest_stickX = sinf(radians);
    JonesWeaponWheelMovementHoldTest_stickY = cosf(radians);
}

static void JonesWeaponWheelMovementHoldTest_SetupActive(void)
{
    memset(&JonesWeaponWheelMovementHoldTest_playerThing, 0,
        sizeof(JonesWeaponWheelMovementHoldTest_playerThing));
    memset(&JonesWeaponWheelMovementHoldTest_player, 0,
        sizeof(JonesWeaponWheelMovementHoldTest_player));
    JonesWeaponWheelMovementHoldTest_playerThing.type = SITH_THING_PLAYER;
    JonesWeaponWheelMovementHoldTest_playerThing.thingInfo.actorInfo.pPlayer =
        &JonesWeaponWheelMovementHoldTest_player;
    sithPlayer_g_pLocalPlayerThing     = &JonesWeaponWheelMovementHoldTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithCamera_g_stateFlags            = (SithCameraState)0;
    JonesConsole_g_bVisible            = 0;
    jonesCog_g_bShowHealthHUD          = 1;
    sithTime_g_secGameTime             = 10.0f;

    JonesWeaponWheelMovementHoldTest_bModernGamepad     = true;
    JonesWeaponWheelMovementHoldTest_bFixedTickEnabled  = true;
    JonesWeaponWheelMovementHoldTest_numJoysticks       = 1;
    JonesWeaponWheelMovementHoldTest_bOverlaySuppressed = false;
    JonesWeaponWheelMovementHoldTest_bPaused            = false;
    JonesWeaponWheelMovementHoldTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelMovementHoldTest_weaponInHand       = SITHWEAPON_NO_WEAPON;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesWeaponWheelMovementHoldTest_bOwned); ++i )
    {
        JonesWeaponWheelMovementHoldTest_bOwned[i]     = true;
        JonesWeaponWheelMovementHoldTest_bAvailable[i] = true;
        JonesWeaponWheelMovementHoldTest_amounts[i]    = 1.0f;
    }

    JonesWeaponWheelMovementHoldTest_msecNow     = 1000u;
    JonesWeaponWheelMovementHoldTest_bButtonHeld = false;
    JonesWeaponWheelMovementHoldTest_stickX      = 0.0f;
    JonesWeaponWheelMovementHoldTest_stickY      = 0.0f;
    JonesWeaponWheelMovementHoldTest_bFocused    = true;

    memset(JonesWeaponWheelMovementHoldTest_aAxisHeld, 0,
        sizeof(JonesWeaponWheelMovementHoldTest_aAxisHeld));
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    JonesWeaponWheelMovementHoldTest_ClearRecording();

    // One active released frame clears the reset's release latch.
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_ClearRecording();
}

#ifdef J3D_QOL_IMPROVEMENTS
static bool JonesWeaponWheelMovementHoldTest_TryHoldOpen(void)
{
    JonesWeaponWheelMovementHoldTest_msecNow     = 1000u;
    JonesWeaponWheelMovementHoldTest_bButtonHeld = true;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_msecNow =
        1000u + JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelMovementHoldTest_Step();
    return JonesWeaponWheelGame_GetState()->bOpen;
}

// Opens with the stick centred, then pushes it at the given place so the wheel is open,
// pointing and holding movement at the same time.
static void JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(int place)
{
    JonesWeaponWheelMovementHoldTest_SetupActive();
    JonesWeaponWheelMovementHoldTest_bButtonHeld = true;
    JonesWeaponWheelMovementHoldTest_msecNow     = 1000u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_msecNow =
        1000u + JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);

    JonesWeaponWheelMovementHoldTest_PointAtPlace(place);
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_EQUAL_INT(place, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_AllLeftStickHeld());
    JonesWeaponWheelMovementHoldTest_ClearRecording();
}

static void JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased(void)
{
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_NoAxisHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelMovementHoldTest_numQueued);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls);
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_bLookHeld);
}
#endif

TEST_SETUP(JonesWeaponWheelMovementHold)
{
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
}

TEST_TEAR_DOWN(JonesWeaponWheelMovementHold)
{
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesConsole_g_bVisible         = 0;
    jonesCog_g_bShowHealthHUD      = 1;
    sithTime_g_secGameTime         = 0.0f;
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(JonesWeaponWheelMovementHold, OpenHoldsLeftStickMovementAndLeavesRightStickFree)
{
    JonesWeaponWheelMovementHoldTest_SetupActive();
    JonesWeaponWheelMovementHoldTest_bButtonHeld = true;
    JonesWeaponWheelMovementHoldTest_msecNow     = 1000u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_AllLeftStickHeld());
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_AnyRightStickHeld());

    JonesWeaponWheelMovementHoldTest_msecNow =
        1000u + JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_AllLeftStickHeld());
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_AnyRightStickHeld());
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls);

    // Pointing with the left stick keeps it held and the camera's right stick free.
    JonesWeaponWheelMovementHoldTest_PointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_AllLeftStickHeld());
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_AnyRightStickHeld());
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls);

    // Closing with the stick centred releases movement at once.
    JonesWeaponWheelMovementHoldTest_stickX      = 0.0f;
    JonesWeaponWheelMovementHoldTest_stickY      = 0.0f;
    JonesWeaponWheelMovementHoldTest_bButtonHeld = false;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_NoAxisHeld());
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls);
}

TEST(JonesWeaponWheelMovementHold, NormalCloseKeepsMovementHeldUntilCentred)
{
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);

    JonesWeaponWheelMovementHoldTest_bButtonHeld = false;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_AllLeftStickHeld());
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_AnyRightStickHeld());
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelMovementHoldTest_numHoldLookTrueCalls);

    // Below 0.3 releases the movement hold.
    JonesWeaponWheelMovementHoldTest_stickX = 0.2f;
    JonesWeaponWheelMovementHoldTest_stickY = 0.2f;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_NoAxisHeld());
}

TEST(JonesWeaponWheelMovementHold, NormalCloseKeepsMovementHeldUntilFourHundredMilliseconds)
{
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);

    JonesWeaponWheelMovementHoldTest_bButtonHeld = false;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    const uint32_t msecClosed = JonesWeaponWheelMovementHoldTest_msecNow;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_AllLeftStickHeld());

    JonesWeaponWheelMovementHoldTest_msecNow = msecClosed + 399u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_AllLeftStickHeld());
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelMovementHoldTest_numTimeScaleCalls);

    JonesWeaponWheelMovementHoldTest_msecNow = msecClosed + 400u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_NoAxisHeld());
}

TEST(JonesWeaponWheelMovementHold, ResetAndFocusLossReleaseAtOnce)
{
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelGame_Reset();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    // Focus loss closes without a pick and releases the stick on that frame.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_bFocused = false;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();
}

TEST(JonesWeaponWheelMovementHold, MenuCutsceneAndDisallowedStatesReleaseAtOnce)
{
    // Menu/overlay.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_bOverlaySuppressed = true;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    // Paused, console and controls disabled are the same disallowed path.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_bPaused = true;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesConsole_g_bVisible = 1;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_playerThing.thingInfo.actorInfo.bControlsDisabled = 1;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_playerThing.thingInfo.actorInfo.flags |=
        SITH_AF_CONTROLSDISABLED;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    // Cutscene, both the player flag and the camera flag.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    sithPlayerControls_g_bCutsceneMode = 1;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    sithCamera_g_stateFlags = SITHCAMERA_STATE_CUTSCENE;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    const uint32_t aVehicles[] = { SITH_PF_JEEP, SITH_PF_RAFT, SITH_PF_MINECAR };
    for ( size_t i = 0; i < STD_ARRAYLEN(aVehicles); ++i )
    {
        JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
        JonesWeaponWheelMovementHoldTest_playerThing.moveInfo.physics.flags = aVehicles[i];
        JonesWeaponWheelMovementHoldTest_msecNow += 10u;
        JonesWeaponWheelMovementHoldTest_Step();
        JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();
    }
}

TEST(JonesWeaponWheelMovementHold, SettingStyleAndInactiveReleaseAtOnce)
{
    // Wheel setting switched off while open.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelGame_SetEnabled(false);
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    // Gamepad style switched off while open.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_bModernGamepad = false;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    // Fixed tick off and the pad disconnected take the same inactive path.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_bFixedTickEnabled = false;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    JonesWeaponWheelMovementHoldTest_numJoysticks = 0;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();
}

TEST(JonesWeaponWheelMovementHold, HiddenHudPreventsOpeningAndClosesOpenWheelWithoutPick)
{
    JonesWeaponWheelMovementHoldTest_SetupActive();
    jonesCog_g_bShowHealthHUD = 0;
    TEST_ASSERT_FALSE(JonesWeaponWheelMovementHoldTest_TryHoldOpen());
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_NoAxisHeld());

    // A wheel already open while pointing closes without a pick and releases at once.
    JonesWeaponWheelMovementHoldTest_OpenAndPointAtPlace(2);
    jonesCog_g_bShowHealthHUD = 0;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    JonesWeaponWheelMovementHoldTest_AssertClosedWithoutPickAndReleased();

    // Releasing later after the HUD returns picks nothing.
    JonesWeaponWheelMovementHoldTest_bButtonHeld = false;
    jonesCog_g_bShowHealthHUD = 1;
    JonesWeaponWheelMovementHoldTest_msecNow += 10u;
    JonesWeaponWheelMovementHoldTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelMovementHoldTest_numQueued);
    TEST_ASSERT_TRUE(JonesWeaponWheelMovementHoldTest_NoAxisHeld());
}
#endif // J3D_QOL_IMPROVEMENTS

TEST_GROUP_RUNNER(JonesWeaponWheelMovementHold)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesWeaponWheelMovementHold, OpenHoldsLeftStickMovementAndLeavesRightStickFree);
    RUN_TEST_CASE(JonesWeaponWheelMovementHold, NormalCloseKeepsMovementHeldUntilCentred);
    RUN_TEST_CASE(JonesWeaponWheelMovementHold,
        NormalCloseKeepsMovementHeldUntilFourHundredMilliseconds);
    RUN_TEST_CASE(JonesWeaponWheelMovementHold, ResetAndFocusLossReleaseAtOnce);
    RUN_TEST_CASE(JonesWeaponWheelMovementHold, MenuCutsceneAndDisallowedStatesReleaseAtOnce);
    RUN_TEST_CASE(JonesWeaponWheelMovementHold, SettingStyleAndInactiveReleaseAtOnce);
    RUN_TEST_CASE(JonesWeaponWheelMovementHold,
        HiddenHudPreventsOpeningAndClosesOpenWheelWithoutPick);
#endif
}

static void JonesWeaponWheelMovementHoldTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelMovementHold);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelMovementHoldTest_RunAllTests);
}
