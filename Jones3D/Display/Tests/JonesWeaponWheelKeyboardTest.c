// Added: the weapon wheel on Modern keyboard and mouse: Q hold opens after 200 ms, the mouse
// pointer points it, a tap does nothing, Q bound to an action leaves it alone, classic keyboard
// does nothing, classic pad still draws on press, one device owns a press, and the camera look
// is held while open and for 100 ms after closing. The game connection, owner, pointer and
// state machine are compiled with stubs for the input reader, controls, HUD, simulation state
// and fixed tick.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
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
#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include <math.h>
#include <string.h>

TEST_GROUP(JonesWeaponWheelKeyboard);

SithThing*       sithPlayer_g_pLocalPlayerThing;
int              sithPlayerControls_g_bCutsceneMode;
SithCameraState  sithCamera_g_stateFlags;
int              JonesConsole_g_bVisible;
int                     jonesCog_g_bShowHealthHUD = 1;
float            sithTime_g_secGameTime;

static SithThing JonesWeaponWheelKeyboardTest_playerThing;
static SithPlayer JonesWeaponWheelKeyboardTest_player;

static uint32_t JonesWeaponWheelKeyboardTest_msecNow;
static bool     JonesWeaponWheelKeyboardTest_bPadHeld;
static bool     JonesWeaponWheelKeyboardTest_bQHeld;
static float    JonesWeaponWheelKeyboardTest_stickX;
static float    JonesWeaponWheelKeyboardTest_stickY;
static double   JonesWeaponWheelKeyboardTest_mouseDeltaX;
static double   JonesWeaponWheelKeyboardTest_mouseDeltaY;
static bool     JonesWeaponWheelKeyboardTest_bFocused;
static size_t   JonesWeaponWheelKeyboardTest_numReadCalls;
static size_t   JonesWeaponWheelKeyboardTest_numInputResets;

static bool JonesWeaponWheelKeyboardTest_bModernGamepad;
static bool JonesWeaponWheelKeyboardTest_bModernKeyboard;
static bool JonesWeaponWheelKeyboardTest_bQBound;
static bool JonesWeaponWheelKeyboardTest_bFixedTick;
static size_t JonesWeaponWheelKeyboardTest_numJoysticks;

static bool JonesWeaponWheelKeyboardTest_bOverlaySuppressed;
static bool JonesWeaponWheelKeyboardTest_bPaused;
static int  JonesWeaponWheelKeyboardTest_bUnableToUseWeapon;

static bool         JonesWeaponWheelKeyboardTest_bOwned[128];
static bool         JonesWeaponWheelKeyboardTest_bAvailable[128];
static float        JonesWeaponWheelKeyboardTest_amounts[128];
static SithWeaponId JonesWeaponWheelKeyboardTest_weaponInHand;

static SithControlFunction JonesWeaponWheelKeyboardTest_aQueued[32];
static size_t              JonesWeaponWheelKeyboardTest_numQueued;

static bool   JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_MAXFUNCTIONS];
static bool   JonesWeaponWheelKeyboardTest_bLookHeld;
static size_t JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls;
static size_t JonesWeaponWheelKeyboardTest_numTimeScaleCalls;

static bool JonesWeaponWheelKeyboardTest_aAxisHeld[STDCONTROL_MAX_AXES];

static bool JonesWeaponWheelKeyboardTest_bConfigStarted;
static bool JonesWeaponWheelKeyboardTest_bConfigEnabled;
static bool JonesWeaponWheelKeyboardTest_bConfigSlowMotion;

void JonesWeaponWheelInput_Read(JonesWeaponWheelInput* pOut)
{
    ++JonesWeaponWheelKeyboardTest_numReadCalls;
    pOut->msecNow     = JonesWeaponWheelKeyboardTest_msecNow;
    pOut->bButtonHeld = JonesWeaponWheelKeyboardTest_bPadHeld;
    pOut->bKeyHeld    = JonesWeaponWheelKeyboardTest_bQHeld;
    pOut->stickX      = JonesWeaponWheelKeyboardTest_stickX;
    pOut->stickY      = JonesWeaponWheelKeyboardTest_stickY;
    pOut->mouseDeltaX = JonesWeaponWheelKeyboardTest_mouseDeltaX;
    pOut->mouseDeltaY = JonesWeaponWheelKeyboardTest_mouseDeltaY;
    pOut->bFocused    = JonesWeaponWheelKeyboardTest_bFocused;
    // The reader reports motion since the last read, so the next read sees only new motion.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 0.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
}

void JonesWeaponWheelInput_Reset(void)
{
    ++JonesWeaponWheelKeyboardTest_numInputResets;
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 0.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    pOut->bLeftHeld    = false;
    pOut->bRightHeld   = false;
    pOut->bHealthHeld  = false;
    pOut->bLighterHeld = false;
    pOut->bFocused     = JonesWeaponWheelKeyboardTest_bFocused;
}

bool JonesHud_IsOverlaySuppressedByMenu(void)
{
    return JonesWeaponWheelKeyboardTest_bOverlaySuppressed;
}

int sithTime_IsPaused(void)
{
    return JonesWeaponWheelKeyboardTest_bPaused ? 1 : 0;
}

bool J3DAPI sithControl_IsModernGamepadStyle(void)
{
    return JonesWeaponWheelKeyboardTest_bModernGamepad;
}

bool J3DAPI sithControl_IsModernKeyboardStyle(void)
{
    return JonesWeaponWheelKeyboardTest_bModernKeyboard;
}

bool J3DAPI sithControl_IsKeyboardKeyBound(size_t controlId)
{
    return controlId == STDKEY_Q && JonesWeaponWheelKeyboardTest_bQBound;
}

bool JonesFixedTick_IsEnabled(void)
{
    return JonesWeaponWheelKeyboardTest_bFixedTick;
}

size_t stdControl_GetNumJoysticks(void)
{
    return JonesWeaponWheelKeyboardTest_numJoysticks;
}

void stdControl_SetAxisHeld(size_t axisId, bool bHeld)
{
    const size_t aid = STDCONTROL_GETAID(axisId);
    if ( aid < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_aAxisHeld) )
    {
        JonesWeaponWheelKeyboardTest_aAxisHeld[aid] = bHeld;
    }
}

void JonesFixedTick_RequestTimeScale(float scale)
{
    (void)scale;
    ++JonesWeaponWheelKeyboardTest_numTimeScaleCalls;
}

void J3DAPI sithControl_SetGamepadKeyMuted(SithControlFunction keyId, bool bMuted)
{
    if ( (size_t)keyId < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_aMuted) )
    {
        JonesWeaponWheelKeyboardTest_aMuted[keyId] = bMuted;
    }
}

void J3DAPI sithControl_QueueKeyPress(SithControlFunction keyId)
{
    if ( JonesWeaponWheelKeyboardTest_numQueued
        < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_aQueued) )
    {
        JonesWeaponWheelKeyboardTest_aQueued[JonesWeaponWheelKeyboardTest_numQueued] = keyId;
    }
    ++JonesWeaponWheelKeyboardTest_numQueued;
}

void J3DAPI sithModernCamera_HoldLook(bool bHold)
{
    JonesWeaponWheelKeyboardTest_bLookHeld = bHold;
    if ( bHold )
    {
        ++JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls;
    }
}

int sithWeapon_IsLocalPlayerUnableToUseWeapon(void)
{
    return JonesWeaponWheelKeyboardTest_bUnableToUseWeapon;
}

float J3DAPI sithInventory_GetInventory(SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bOwned)
            && JonesWeaponWheelKeyboardTest_bOwned[typeId]
        ? JonesWeaponWheelKeyboardTest_amounts[typeId] : 0.0f;
}

int J3DAPI sithInventory_IsInventoryAvailable(const SithThing* pThing, size_t typeId)
{
    (void)pThing;
    return typeId < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bAvailable)
        && JonesWeaponWheelKeyboardTest_bAvailable[typeId];
}

SithWeaponId J3DAPI sithQuickSelect_GetWeaponInHand(const SithThing* pThing)
{
    (void)pThing;
    return JonesWeaponWheelKeyboardTest_weaponInHand;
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
    return JonesWeaponWheelKeyboardTest_bConfigStarted;
}

bool J3DAPI stdConfig_GetBool(const char* pKey, bool bDefaultValue)
{
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL) == 0 )
    {
        return JonesWeaponWheelKeyboardTest_bConfigEnabled;
    }
    if ( strcmp(pKey, JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION) == 0 )
    {
        return JonesWeaponWheelKeyboardTest_bConfigSlowMotion;
    }
    return bDefaultValue;
}

bool J3DAPI stdConfig_SetBool(const char* pKey, bool bValue)
{
    (void)pKey;
    (void)bValue;
    return true;
}

static void JonesWeaponWheelKeyboardTest_ClearRecording(void)
{
    JonesWeaponWheelKeyboardTest_numReadCalls         = 0;
    JonesWeaponWheelKeyboardTest_numInputResets       = 0;
    JonesWeaponWheelKeyboardTest_numQueued            = 0;
    memset(JonesWeaponWheelKeyboardTest_aQueued, 0,
        sizeof(JonesWeaponWheelKeyboardTest_aQueued));
    memset(JonesWeaponWheelKeyboardTest_aMuted, 0,
        sizeof(JonesWeaponWheelKeyboardTest_aMuted));
    JonesWeaponWheelKeyboardTest_bLookHeld            = false;
    JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls = 0;
    JonesWeaponWheelKeyboardTest_numTimeScaleCalls    = 0;
}

static bool JonesWeaponWheelKeyboardTest_AnyAxisHeld(void)
{
    for ( size_t aid = 0; aid < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_aAxisHeld); ++aid )
    {
        if ( JonesWeaponWheelKeyboardTest_aAxisHeld[aid] )
        {
            return true;
        }
    }
    return false;
}

static void JonesWeaponWheelKeyboardTest_Step(void)
{
    JonesWeaponWheelGame_UpdateFrame();
}

#ifdef J3D_QOL_IMPROVEMENTS
static void JonesWeaponWheelKeyboardTest_SetPadPoint(int place)
{
    const float radians = (float)place * 30.0f * 3.14159265358979323846f / 180.0f;
    JonesWeaponWheelKeyboardTest_stickX = sinf(radians);
    JonesWeaponWheelKeyboardTest_stickY = cosf(radians);
}
#endif

static void JonesWeaponWheelKeyboardTest_SetupActive(void)
{
    memset(&JonesWeaponWheelKeyboardTest_playerThing, 0,
        sizeof(JonesWeaponWheelKeyboardTest_playerThing));
    memset(&JonesWeaponWheelKeyboardTest_player, 0,
        sizeof(JonesWeaponWheelKeyboardTest_player));
    JonesWeaponWheelKeyboardTest_playerThing.type = SITH_THING_PLAYER;
    JonesWeaponWheelKeyboardTest_playerThing.thingInfo.actorInfo.pPlayer =
        &JonesWeaponWheelKeyboardTest_player;
    sithPlayer_g_pLocalPlayerThing     = &JonesWeaponWheelKeyboardTest_playerThing;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithCamera_g_stateFlags            = (SithCameraState)0;
    JonesConsole_g_bVisible            = 0;
    jonesCog_g_bShowHealthHUD          = 1;
    sithTime_g_secGameTime             = 10.0f;

    JonesWeaponWheelKeyboardTest_bModernGamepad     = false;
    JonesWeaponWheelKeyboardTest_bModernKeyboard    = true;
    JonesWeaponWheelKeyboardTest_bQBound            = false;
    JonesWeaponWheelKeyboardTest_bFixedTick         = true;
    JonesWeaponWheelKeyboardTest_numJoysticks       = 0;
    JonesWeaponWheelKeyboardTest_bOverlaySuppressed = false;
    JonesWeaponWheelKeyboardTest_bPaused            = false;
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelKeyboardTest_weaponInHand       = SITHWEAPON_NO_WEAPON;
    for ( size_t i = 0; i < STD_ARRAYLEN(JonesWeaponWheelKeyboardTest_bOwned); ++i )
    {
        JonesWeaponWheelKeyboardTest_bOwned[i]     = true;
        JonesWeaponWheelKeyboardTest_bAvailable[i] = true;
        JonesWeaponWheelKeyboardTest_amounts[i]    = 1.0f;
    }

    JonesWeaponWheelKeyboardTest_msecNow      = 1000u;
    JonesWeaponWheelKeyboardTest_bPadHeld     = false;
    JonesWeaponWheelKeyboardTest_bQHeld       = false;
    JonesWeaponWheelKeyboardTest_stickX       = 0.0f;
    JonesWeaponWheelKeyboardTest_stickY       = 0.0f;
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 0.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY  = 0.0;
    JonesWeaponWheelKeyboardTest_bFocused     = true;
    memset(JonesWeaponWheelKeyboardTest_aAxisHeld, 0,
        sizeof(JonesWeaponWheelKeyboardTest_aAxisHeld));

    JonesWeaponWheelKeyboardTest_bConfigStarted     = false;
    JonesWeaponWheelKeyboardTest_bConfigEnabled     = true;
    JonesWeaponWheelKeyboardTest_bConfigSlowMotion  = true;
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    JonesWeaponWheelKeyboardTest_ClearRecording();

    // Clears the state machine's release latch and starts the reader baseline.
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ClearRecording();
}

#ifdef J3D_QOL_IMPROVEMENTS
static void JonesWeaponWheelKeyboardTest_OpenWithQ(uint32_t msecOpen)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen - JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
}

static void JonesWeaponWheelKeyboardTest_ReleaseQ(uint32_t msecNow)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecNow;
    JonesWeaponWheelKeyboardTest_bQHeld  = false;
    JonesWeaponWheelKeyboardTest_Step();
}
#endif

TEST_SETUP(JonesWeaponWheelKeyboard)
{
    JonesWeaponWheelKeyboardTest_bConfigStarted    = false;
    JonesWeaponWheelKeyboardTest_bConfigEnabled    = true;
    JonesWeaponWheelKeyboardTest_bConfigSlowMotion = true;
}

TEST_TEAR_DOWN(JonesWeaponWheelKeyboard)
{
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesConsole_g_bVisible         = 0;
    jonesCog_g_bShowHealthHUD       = 1;
    sithTime_g_secGameTime          = 0.0f;
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesWeaponWheelKeyboard, HoldPointsSeveralDirectionsAndReleasePicks)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsPadActive());

    // Motion while Q is held before the wheel opens does not count.
    JonesWeaponWheelKeyboardTest_msecNow      = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld       = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 160.0;
    JonesWeaponWheelKeyboardTest_msecNow      = 1199u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 0.0;
    JonesWeaponWheelKeyboardTest_msecNow      = 1200u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_AnyAxisHeld());
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numTimeScaleCalls);

    // Next frame 80 units reach the threshold.
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Pointer at (1, 0): right, place 3.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = -80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Pointer at (0, -1): down, place 6.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = -160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = -160.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(6, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Pointer at (-1, 0): left, place 9.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = -160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 160.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1240u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(9, JonesWeaponWheelGame_GetState()->pointedPlace);

    JonesWeaponWheelKeyboardTest_ReleaseQ(1250u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT11,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, TapDoesNothingAndNeverHoldsTheLook)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1099u);

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
}

TEST(JonesWeaponWheelKeyboard, QBoundToAnActionLeavesTheWheelOff)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bQBound = true;

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1310u);

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
}

TEST(JonesWeaponWheelKeyboard, ClassicKeyboardStyleDoesNothing)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1310u);

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
}

TEST(JonesWeaponWheelKeyboard, ClassicPadStillDrawsOnPressUnmuted)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad  = false;
    JonesWeaponWheelKeyboardTest_bModernKeyboard = true;
    JonesWeaponWheelKeyboardTest_numJoysticks    = 1;

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsPadActive());
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());

    // A held pad draw button is ignored by the wheel and the pad key stays unmuted.
    JonesWeaponWheelKeyboardTest_msecNow  = 1000u;
    JonesWeaponWheelKeyboardTest_bPadHeld = true;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_bPadHeld = false;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, ReleaseWithoutPointingChangesNothingAndHoldsLook)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_weaponInHand = SITHWEAPON_PISTOL;
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);

    JonesWeaponWheelKeyboardTest_ReleaseQ(1210u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // The look hold stays for 100 ms of real time after the close.
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1309u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1310u);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, BigSwingThenSmallReverseFollowsAfterTheLimit)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);

    // A huge diagonal swing clamps to length 1 at 45 degrees, nearest place 2.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 16000.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 16000.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(2, JonesWeaponWheelGame_GetState()->pointedPlace);

    // A small move back follows from the clamped pointer, crossing to place 1.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = -16.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGame_GetState()->pointedPlace);
}

TEST(JonesWeaponWheelKeyboard, PadFirstOwnsUntilReleased)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad  = true;
    JonesWeaponWheelKeyboardTest_bModernKeyboard = true;
    JonesWeaponWheelKeyboardTest_numJoysticks    = 1;

    JonesWeaponWheelKeyboardTest_bPadHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow  = 1000u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow  = 1200u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_SetPadPoint(2);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(2, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Q pressed while the pad owns it is ignored, as is its release and its mouse motion.
    JonesWeaponWheelKeyboardTest_bQHeld       = true;
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 16000.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY  = -16000.0;
    JonesWeaponWheelKeyboardTest_msecNow      = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(2, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_bQHeld  = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    // Releasing the pad closes and picks its pointed place.
    JonesWeaponWheelKeyboardTest_stickX   = 0.0f;
    JonesWeaponWheelKeyboardTest_stickY   = 0.0f;
    JonesWeaponWheelKeyboardTest_bPadHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow  = 1240u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT3,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, KeyboardFirstOwnsUntilQIsReleased)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad  = true;
    JonesWeaponWheelKeyboardTest_bModernKeyboard = true;
    JonesWeaponWheelKeyboardTest_numJoysticks    = 1;

    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_mouseDeltaY = 80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);

    // The pad's press, stick and release are ignored while Q owns the wheel.
    JonesWeaponWheelKeyboardTest_SetPadPoint(4);
    JonesWeaponWheelKeyboardTest_bPadHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow  = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_bPadHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow  = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    JonesWeaponWheelKeyboardTest_ReleaseQ(1240u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT1,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, StyleChangeFocusLossAndLevelChangeReleaseTheLook)
{
    // Keyboard style switched off while the Q wheel is open: closes without a pick at once.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad = true;
    JonesWeaponWheelKeyboardTest_numJoysticks  = 1;
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);

    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // Focus loss while open closes without a pick and does not keep the look on return.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_bFocused = false;
    JonesWeaponWheelKeyboardTest_msecNow  = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_bFocused = true;
    JonesWeaponWheelKeyboardTest_msecNow  = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // A level change (reset) while Q is held closes and releases the look at once.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelGame_Reset();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    // Style change during the post-close look hold releases it at once.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad = true;
    JonesWeaponWheelKeyboardTest_numJoysticks  = 1;
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1210u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, MouseMovementBetweenTicksIsCountedOnce)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);

    // Below the 0.5 threshold: 60 units is 0.375. Counted twice it would already point.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 60.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheelGame_GetState()->pointedPlace);

    // No new motion between rendered frames: still not pointed.
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);

    // Another 20 units continue from 0.375 to 0.5 and point right.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 20.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetState()->pointedPlace);

    // The motion stayed counted once across the next frame without new movement.
    JonesWeaponWheelKeyboardTest_msecNow = 1240u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetState()->pointedPlace);
}

#else

TEST(JonesWeaponWheelKeyboard, NonQolBuildNeverOpensOrHoldsLook)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsPadActive());

    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 2000u;
    JonesWeaponWheelKeyboardTest_Step();

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_AnyAxisHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numTimeScaleCalls);

    JonesWeaponWheelKeyboardTest_bQHeld  = false;
    JonesWeaponWheelKeyboardTest_msecNow = 2010u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);
}

#endif

TEST_GROUP_RUNNER(JonesWeaponWheelKeyboard)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, HoldPointsSeveralDirectionsAndReleasePicks);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, TapDoesNothingAndNeverHoldsTheLook);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, QBoundToAnActionLeavesTheWheelOff);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, ClassicKeyboardStyleDoesNothing);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, ClassicPadStillDrawsOnPressUnmuted);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, ReleaseWithoutPointingChangesNothingAndHoldsLook);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, BigSwingThenSmallReverseFollowsAfterTheLimit);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, PadFirstOwnsUntilReleased);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, KeyboardFirstOwnsUntilQIsReleased);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, StyleChangeFocusLossAndLevelChangeReleaseTheLook);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, MouseMovementBetweenTicksIsCountedOnce);
#else
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, NonQolBuildNeverOpensOrHoldsLook);
#endif
}

static void JonesWeaponWheelKeyboardTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelKeyboard);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelKeyboardTest_RunAllTests);
}
