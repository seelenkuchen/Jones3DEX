// Added: the healing item choice on the pad: active gating, the muted pad health binding, the
// stepping sequence for every ownership pattern, held at opening and held over closing, every
// unmute path, the keyboard and keyboard-wheel exceptions, and the real quick-select key path.
// JonesHealthChoiceGame.c and JonesWeaponWheelAllowed.c are compiled with stubs for the wheel
// state, input reader, controls and inventory; the real sith health choice and quick-select
// getters are linked.
#include <unity_fixture.h>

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
static bool JonesHealthChoiceGameTest_bFocused;
static bool JonesHealthChoiceGameTest_bOverlaySuppressed;
static bool JonesHealthChoiceGameTest_bPaused;

static bool JonesHealthChoiceGameTest_aOwned[128];
static bool JonesHealthChoiceGameTest_aAvailable[128];
static bool JonesHealthChoiceGameTest_aDisabled[128];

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

bool JonesWeaponWheelGame_IsOpenedByPad(void)
{
    return JonesHealthChoiceGameTest_bOpenedByPad;
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    pOut->bLeftHeld   = false;
    pOut->bRightHeld  = false;
    pOut->bHealthHeld = JonesHealthChoiceGameTest_bHealthHeld;
    pOut->bFocused    = JonesHealthChoiceGameTest_bFocused;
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
        ? 1.0f : 0.0f;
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

static void JonesHealthChoiceGameTest_OpenPadWheel(void)
{
    JonesHealthChoiceGameTest_wheelState.bOpen = true;
    JonesHealthChoiceGameTest_bOpenedByPad = true;
}

static void JonesHealthChoiceGameTest_CloseWheel(void)
{
    JonesHealthChoiceGameTest_wheelState.bOpen = false;
    JonesHealthChoiceGameTest_bOpenedByPad = false;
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
    JonesHealthChoiceGameTest_bFocused      = true;
    memset(&JonesHealthChoiceGameTest_wheelState, 0,
        sizeof(JonesHealthChoiceGameTest_wheelState));
    JonesHealthChoiceGameTest_wheelState.pointedPlace = -1;

    for ( size_t i = 0; i < STD_ARRAYLEN(JonesHealthChoiceGameTest_aOwned); ++i )
    {
        JonesHealthChoiceGameTest_aOwned[i]     = true;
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

TEST(JonesHealthChoiceGame, StepsThroughAllSomeOneAndNoItemsOwned)
{
    static const int aAll[]  = { 39, 49, 38, 48, 46, 0 };
    static const int aFirstFour[] = { 39, 49, 38, 48, 0 };
    static const int aKit[] = { 46, 0 };
    static const int aSome[] = { 39, 38, 0 };
    static const int aOne[]  = { 38, 0 };
    static const int aNone[] = { 0, 0 };
    const struct
    {
        int        mask;
        const int* pExpected;
        size_t     numExpected;
    } aCases[] = {
        { 0x1F, aAll, STD_ARRAYLEN(aAll) },
        { 0x0F, aFirstFour, STD_ARRAYLEN(aFirstFour) },
        { 0x10, aKit, STD_ARRAYLEN(aKit) },
        { 0x05, aSome, STD_ARRAYLEN(aSome) },
        { 0x04, aOne, STD_ARRAYLEN(aOne) },
        { 0x00, aNone, STD_ARRAYLEN(aNone) },
    };

    for ( size_t c = 0; c < STD_ARRAYLEN(aCases); ++c )
    {
        JonesHealthChoiceGameTest_ResetState();
        JonesHealthChoiceGameTest_SetOwnedMask(aCases[c].mask);
        JonesHealthChoiceGameTest_OpenPadWheel();
        JonesHealthChoiceGameTest_Step();
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
        TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());

        for ( size_t i = 0; i < aCases[c].numExpected; ++i )
        {
            JonesHealthChoiceGameTest_PressHealth();
            TEST_ASSERT_EQUAL_INT(aCases[c].pExpected[i], sithHealthChoice_Get());
            JonesHealthChoiceGameTest_ReleaseHealth();
            TEST_ASSERT_EQUAL_INT(aCases[c].pExpected[i], sithHealthChoice_Get());
        }

        // The cycle starts again at the first owned item, or stays automatic with none.
        JonesHealthChoiceGameTest_PressHealth();
        TEST_ASSERT_EQUAL_INT(aCases[c].pExpected[0], sithHealthChoice_Get());
        JonesHealthChoiceGameTest_ReleaseHealth();
    }

    // A temporarily disabled owned item still steps; an unavailable one is skipped.
    JonesHealthChoiceGameTest_ResetState();
    JonesHealthChoiceGameTest_SetOwnedMask(0x03); // 39 and 49
    JonesHealthChoiceGameTest_aDisabled[49] = true;
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();

    JonesHealthChoiceGameTest_ResetState();
    JonesHealthChoiceGameTest_SetOwnedMask(0x03);
    JonesHealthChoiceGameTest_aAvailable[39] = false;
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
}

TEST(JonesHealthChoiceGame, HeldAtOpeningDoesNotStepUntilReleasedAndPressed)
{
    JonesHealthChoiceGameTest_bHealthHeld = true;
    JonesHealthChoiceGameTest_Step();

    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());

    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
}

TEST(JonesHealthChoiceGame, HeldOverClosingStaysMutedUntilReleased)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());

    // Pressing while closed does not step the choice; the normal health path uses it.
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();

    // Closing with the button released unmutes at once.
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
}

TEST(JonesHealthChoiceGame, InactiveLeavesNothingActiveOrMuted)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

    JonesHealthChoiceGameTest_bActive = false;
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    const int chosen = sithHealthChoice_Get();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(chosen, sithHealthChoice_Get());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

    // Inactive with the pad wheel open changes nothing either.
    JonesHealthChoiceGameTest_bActive = false;
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
}

TEST(JonesHealthChoiceGame, EveryUnmutePathFollowsReleaseRule)
{
    for ( int path = 0; path < 10; ++path )
    {
        JonesHealthChoiceGameTest_ResetState();
        JonesHealthChoiceGameTest_OpenPadWheel();
        JonesHealthChoiceGameTest_Step();
        JonesHealthChoiceGameTest_PressHealth(); // held, muted and stepped
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

        if ( path == 0 )
        {
            JonesHealthChoiceGameTest_CloseWheel();
            JonesHealthChoiceGameTest_ReleaseHealth();
        }
        else if ( path == 1 )
        {
            JonesHealthChoiceGame_Reset();
        }
        else if ( path == 2 )
        {
            JonesHealthChoiceGameTest_bActive = false; // losing the pad, style or setting
            JonesHealthChoiceGameTest_Step();
        }
        else
        {
            if ( path == 3 )
            {
                JonesHealthChoiceGameTest_bFocused = false;
            }
            else if ( path == 4 )
            {
                JonesHealthChoiceGameTest_playerThing.flags |= SITH_TF_DYING;
            }
            else if ( path == 5 )
            {
                sithPlayer_g_pLocalPlayerThing = NULL;
            }
            else if ( path == 6 )
            {
                sithPlayerControls_g_bCutsceneMode = 1;
            }
            else if ( path == 7 )
            {
                sithCamera_g_stateFlags = SITHCAMERA_STATE_CUTSCENE;
            }
            else if ( path == 8 )
            {
                JonesHealthChoiceGameTest_bPaused = true;
            }
            else
            {
                JonesHealthChoiceGameTest_bOverlaySuppressed = true;
            }
            JonesHealthChoiceGameTest_Step();
            TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

            JonesHealthChoiceGameTest_ReleaseHealth();
        }

        TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    }

    // Reset while held leaves the choice alone and makes the held press wait for a release.
    JonesHealthChoiceGameTest_ResetState();
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    JonesHealthChoiceGame_Reset();
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
}

TEST(JonesHealthChoiceGame, HeldAcrossFocusLossOrCutsceneDoesNotHealUntilReleased)
{
    for ( int condition = 0; condition < 2; ++condition )
    {
        JonesHealthChoiceGameTest_ResetState();
        JonesHealthChoiceGameTest_OpenPadWheel();
        JonesHealthChoiceGameTest_Step();
        JonesHealthChoiceGameTest_PressHealth();
        TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

        // Losing focus or a cutscene closes the wheel while the button is still held.
        JonesHealthChoiceGameTest_CloseWheel();
        if ( condition == 0 )
        {
            JonesHealthChoiceGameTest_bFocused = false;
        }
        else
        {
            sithPlayerControls_g_bCutsceneMode = 1;
        }
        JonesHealthChoiceGameTest_Step();
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
        TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());

        // Input returns while the button is still held: no heal and no step.
        if ( condition == 0 )
        {
            JonesHealthChoiceGameTest_bFocused = true;
        }
        else
        {
            sithPlayerControls_g_bCutsceneMode = 0;
        }
        JonesHealthChoiceGameTest_Step();
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
        TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());

        JonesHealthChoiceGameTest_ReleaseHealth();
        TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
        JonesHealthChoiceGameTest_PressHealth();
        TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
        TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
        TEST_ASSERT_EQUAL_INT(39,
            sithQuickSelect_GetHealthItem(&JonesHealthChoiceGameTest_playerThing));
        JonesHealthChoiceGameTest_ReleaseHealth();
    }
}

TEST(JonesHealthChoiceGame, KeyboardHealthKeyAndKeyboardWheelAreUntouched)
{
    // Keyboard H goes through the engine keyboard binding, which the pad mute leaves alone; the
    // game layer touches none of the keyboard override, suppression or queued-press paths.
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numOverrides);
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numSuppressed);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_HEALTH, (int)JonesHealthChoiceGameTest_lastMuteKey);

    // A keyboard-opened wheel neither mutes the health button nor steps the choice.
    JonesHealthChoiceGameTest_ResetState();
    JonesHealthChoiceGameTest_wheelState.bOpen = true;
    JonesHealthChoiceGameTest_bOpenedByPad = false;
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();

    sithHealthChoice_Restore(49);
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
}

TEST(JonesHealthChoiceGame, SharedPadControlMutesOnlyHealthAndNeverSticks)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_PREVWEAPON]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_NEXTWEAPON]);

    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_PREVWEAPON]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_NEXTWEAPON]);
}

TEST(JonesHealthChoiceGame, RealKeyPathPickClosePressSendsTheChosenItem)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x0F);
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();

    // Pick the second item (49 small health pack), then close and release the pad button.
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());

    // The real health key path asks the real quick-select getter for the item to send.
    TEST_ASSERT_EQUAL_INT(49, sithQuickSelect_GetHealthItem(&JonesHealthChoiceGameTest_playerThing));
    TEST_ASSERT_EQUAL_INT(49,
        sithQuickSelect_GetCarriedHealthItem(&JonesHealthChoiceGameTest_playerThing));
}

TEST(JonesHealthChoiceGame, RealKeyPathWithPoisonKitUsesItOnlyWhenPoisoned)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();

    // Step past 39, 49, 38 and 48 to the kit.
    for ( int step = 0; step < 5; ++step )
    {
        JonesHealthChoiceGameTest_PressHealth();
        JonesHealthChoiceGameTest_ReleaseHealth();
    }
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_TRUE(sithHealthChoice_IsActive());

    // Poisoned: the real getter sends the kit.
    JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.flags = (SithActorFlag)(
        JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.flags | SITH_AF_POISONED);
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetHealthItem(&JonesHealthChoiceGameTest_playerThing));
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetCarriedHealthItem(&JonesHealthChoiceGameTest_playerThing));

    // Not poisoned: the press does nothing and does not fall through to another carried item.
    JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.flags = (SithActorFlag)(
        JonesHealthChoiceGameTest_playerThing.thingInfo.actorInfo.flags & ~SITH_AF_POISONED);
    TEST_ASSERT_EQUAL_INT(0,
        sithQuickSelect_GetHealthItem(&JonesHealthChoiceGameTest_playerThing));
    TEST_ASSERT_EQUAL_INT(SITHHEALTHCHOICE_POISONKIT,
        sithQuickSelect_GetCarriedHealthItem(&JonesHealthChoiceGameTest_playerThing));
}

#else

TEST(JonesHealthChoiceGame, NonQolBuildLeavesNothingActiveOrMuted)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x0F);
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_PressHealth();

    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numMuteCalls);

    JonesHealthChoiceGame_Reset();
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
}

#endif

TEST_GROUP_RUNNER(JonesHealthChoiceGame)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesHealthChoiceGame, StepsThroughAllSomeOneAndNoItemsOwned);
    RUN_TEST_CASE(JonesHealthChoiceGame, HeldAtOpeningDoesNotStepUntilReleasedAndPressed);
    RUN_TEST_CASE(JonesHealthChoiceGame, HeldOverClosingStaysMutedUntilReleased);
    RUN_TEST_CASE(JonesHealthChoiceGame, InactiveLeavesNothingActiveOrMuted);
    RUN_TEST_CASE(JonesHealthChoiceGame, EveryUnmutePathFollowsReleaseRule);
    RUN_TEST_CASE(JonesHealthChoiceGame,
        HeldAcrossFocusLossOrCutsceneDoesNotHealUntilReleased);
    RUN_TEST_CASE(JonesHealthChoiceGame, KeyboardHealthKeyAndKeyboardWheelAreUntouched);
    RUN_TEST_CASE(JonesHealthChoiceGame, SharedPadControlMutesOnlyHealthAndNeverSticks);
    RUN_TEST_CASE(JonesHealthChoiceGame, RealKeyPathPickClosePressSendsTheChosenItem);
    RUN_TEST_CASE(JonesHealthChoiceGame, RealKeyPathWithPoisonKitUsesItOnlyWhenPoisoned);
#else
    RUN_TEST_CASE(JonesHealthChoiceGame, NonQolBuildLeavesNothingActiveOrMuted);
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
