// Added: the healing page on the pad: active gating, the muted health and lighter bindings on
// both pages, held buttons at opening and over closing, every unmute path for both buttons, the
// page actions set and use, health over lighter, the snapshot and the keyboard exceptions.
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

TEST(JonesHealthChoiceGame, BothButtonsAreMutedOnBothPagesAndUnmuteOnRelease)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);

    // On the healing page both are still muted.
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
    JonesHealthChoiceGameTest_ReleaseHealth();

    // A held lighter stays muted over closing until it reads released once.
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_bLighterHeld = true;
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
    JonesHealthChoiceGameTest_ReleaseLighter();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);

    // With both released closing unmutes both at once.
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
}

TEST(JonesHealthChoiceGame, HeldAtOpeningDoesNothingUntilReleasedAndPressed)
{
    // Health held before the wheel opens neither opens the page nor heals.
    JonesHealthChoiceGameTest_bHealthHeld = true;
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());

    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());

    // A lighter held at opening does nothing until released and pressed again.
    JonesHealthChoiceGameTest_bHealthHeld = false;
    JonesHealthChoiceGame_Reset();
    JonesHealthChoiceGameTest_ClearMuteRecording();
    JonesHealthChoiceGameTest_bLighterHeld = true;
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
    JonesHealthChoiceGameTest_bLighterHeld = true;
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());

    // Open the page and confirm the still-held lighter neither closes nor re-triggers.
    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    JonesHealthChoiceGameTest_ReleaseLighter();
    JonesHealthChoiceGameTest_PressLighter();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
}

TEST(JonesHealthChoiceGame, HealthOpensPageAndReleaseOnPageUsesTheItem)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());

    JonesHealthChoiceGameTest_PressHealth();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_ReleaseHealth();

    JonesHealthChoiceGameTest_PointAtPlace(1); // 49 small health pack
    JonesHealthChoiceGameTest_ReleaseOnPage();
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
}

TEST(JonesHealthChoiceGame, PressSetsAndReleasingAfterSetUsesNothing)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    JonesHealthChoiceGameTest_OpenHealingPage();

    // Without a mark the press does nothing.
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());

    // Mark place 0 (39) and set it.
    JonesHealthChoiceGameTest_PointAtPlace(0);
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());

    // Releasing right after setting uses nothing.
    JonesHealthChoiceGameTest_ReleaseOnPage();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // Pointing elsewhere after a set uses the new item.
    JonesHealthChoiceGameTest_ResetState();
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    JonesHealthChoiceGameTest_OpenHealingPage();
    JonesHealthChoiceGameTest_PointAtPlace(0);
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    JonesHealthChoiceGameTest_PointAtPlace(2);
    JonesHealthChoiceGameTest_ReleaseOnPage();
    TEST_ASSERT_EQUAL_INT(38, sithHealthChoice_TakeUseRequest());
}

TEST(JonesHealthChoiceGame, PressingTheSetItemAgainReturnsToAutomatic)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    sithHealthChoice_Set(48);
    JonesHealthChoiceGameTest_OpenHealingPage();

    JonesHealthChoiceGameTest_PointAtPlace(3);
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());

    // Even when the already set item is used up, pressing it returns to automatic.
    sithHealthChoice_Set(48);
    JonesHealthChoiceGameTest_aOwned[48] = false;
    JonesHealthChoiceGameTest_PointAtPlace(3);
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
}

TEST(JonesHealthChoiceGame, LighterReturnsToWeaponPageAndHealthWinsSameFrame)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x1F);
    JonesHealthChoiceGameTest_OpenHealingPage();
    JonesHealthChoiceGameTest_PointAtPlace(1);

    JonesHealthChoiceGameTest_PressLighter();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    JonesHealthChoiceGameTest_ReleaseLighter();

    // Both edges on the weapon page: health opens the page.
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_bHealthHeld  = true;
    JonesHealthChoiceGameTest_bLighterHeld = true;
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    JonesHealthChoiceGameTest_bHealthHeld  = false;
    JonesHealthChoiceGameTest_bLighterHeld = false;
    JonesHealthChoiceGameTest_Step();

    // Both edges on the healing page: health sets and the lighter does not close it.
    JonesHealthChoiceGameTest_PointAtPlace(0);
    JonesHealthChoiceGameTest_bHealthHeld  = true;
    JonesHealthChoiceGameTest_bLighterHeld = true;
    JonesHealthChoiceGameTest_Step();
    TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
}

TEST(JonesHealthChoiceGame, HeldOverClosingStaysMutedUntilReleasedForBothButtons)
{
    for ( int button = 0; button < 2; ++button )
    {
        const SithControlFunction key = button == 0
            ? SITHCONTROL_HEALTH : SITHCONTROL_LIGHTERTOGGLE;
        JonesHealthChoiceGameTest_ResetState();
        JonesHealthChoiceGameTest_OpenPadWheel();
        JonesHealthChoiceGameTest_Step();
        if ( button == 0 )
        {
            JonesHealthChoiceGameTest_PressHealth();
        }
        else
        {
            JonesHealthChoiceGameTest_PressLighter();
        }
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[key]);

        JonesHealthChoiceGameTest_CloseWheel();
        JonesHealthChoiceGameTest_Step();
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[key]);

        if ( button == 0 )
        {
            JonesHealthChoiceGameTest_ReleaseHealth();
        }
        else
        {
            JonesHealthChoiceGameTest_ReleaseLighter();
        }
        TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[key]);

        // A press while closed stays unmuted.
        if ( button == 0 )
        {
            JonesHealthChoiceGameTest_PressHealth();
        }
        else
        {
            JonesHealthChoiceGameTest_PressLighter();
        }
        TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[key]);
        if ( button == 0 )
        {
            JonesHealthChoiceGameTest_ReleaseHealth();
        }
        else
        {
            JonesHealthChoiceGameTest_ReleaseLighter();
        }

        // Closing with the button released unmutes at once.
        JonesHealthChoiceGameTest_OpenPadWheel();
        JonesHealthChoiceGameTest_Step();
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[key]);
        JonesHealthChoiceGameTest_CloseWheel();
        JonesHealthChoiceGameTest_Step();
        TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[key]);
    }
}

TEST(JonesHealthChoiceGame, EveryUnmutePathFollowsReleaseRuleForBothButtons)
{
    for ( int path = 0; path < 10; ++path )
    {
        for ( int button = 0; button < 2; ++button )
        {
            const SithControlFunction key = button == 0
                ? SITHCONTROL_HEALTH : SITHCONTROL_LIGHTERTOGGLE;
            JonesHealthChoiceGameTest_ResetState();

            // Hold the button while the wheel opens so the mute starts from it.
            if ( button == 0 )
            {
                JonesHealthChoiceGameTest_bHealthHeld = true;
            }
            else
            {
                JonesHealthChoiceGameTest_bLighterHeld = true;
            }
            JonesHealthChoiceGameTest_Step();
            JonesHealthChoiceGameTest_OpenPadWheel();
            JonesHealthChoiceGameTest_Step();
            TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[key]);

            if ( path == 0 )
            {
                JonesHealthChoiceGameTest_CloseWheel();
                if ( button == 0 )
                {
                    JonesHealthChoiceGameTest_ReleaseHealth();
                }
                else
                {
                    JonesHealthChoiceGameTest_ReleaseLighter();
                }
            }
            else if ( path == 1 )
            {
                JonesHealthChoiceGame_Reset();
            }
            else if ( path == 2 )
            {
                JonesHealthChoiceGameTest_bActive = false; // losing pad, style or setting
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
                TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[key]);

                if ( button == 0 )
                {
                    JonesHealthChoiceGameTest_ReleaseHealth();
                }
                else
                {
                    JonesHealthChoiceGameTest_ReleaseLighter();
                }
            }

            TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[key]);
        }
    }
}

TEST(JonesHealthChoiceGame, HeldAcrossFocusLossOrCutsceneDoesNotHealUntilReleased)
{
    for ( int condition = 0; condition < 2; ++condition )
    {
        JonesHealthChoiceGameTest_ResetState();
        JonesHealthChoiceGameTest_OpenHealingPage();
        JonesHealthChoiceGameTest_PointAtPlace(0);
        JonesHealthChoiceGameTest_bHealthHeld = true;
        JonesHealthChoiceGameTest_Step();
        TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
        TEST_ASSERT_TRUE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);

        // Losing focus or a cutscene closes the wheel and the page while the button is held.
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
        TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
        TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());

        // Input returns while the button is still held: no heal and no page press.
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
        JonesHealthChoiceGameTest_OpenPadWheel();
        JonesHealthChoiceGameTest_Step();
        JonesHealthChoiceGameTest_PressHealth();
        TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
        TEST_ASSERT_EQUAL_INT(39, sithHealthChoice_Get());
        TEST_ASSERT_EQUAL_INT(39,
            sithQuickSelect_GetHealthItem(&JonesHealthChoiceGameTest_playerThing));
    }
}

TEST(JonesHealthChoiceGame, KeyboardKeysAndKeyboardWheelAreUntouched)
{
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_PressLighter();
    JonesHealthChoiceGameTest_ReleaseLighter();
    JonesHealthChoiceGameTest_CloseWheel();
    JonesHealthChoiceGameTest_Step();
    // The game layer only mutes pad bindings; it never queues, overrides or suppresses a key.
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numQueued);
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numOverrides);
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numSuppressed);

    // A keyboard-opened wheel neither mutes either button nor opens the page.
    JonesHealthChoiceGameTest_ResetState();
    JonesHealthChoiceGameTest_wheelState.bOpen = true;
    JonesHealthChoiceGameTest_bOpenedByPad = false;
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_ReleaseHealth();
    JonesHealthChoiceGameTest_PressLighter();
    JonesHealthChoiceGameTest_ReleaseLighter();
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

#else

TEST(JonesHealthChoiceGame, NonQolBuildLeavesNothingActiveMutedOrRequested)
{
    JonesHealthChoiceGameTest_SetOwnedMask(0x0F);
    JonesHealthChoiceGameTest_OpenPadWheel();
    JonesHealthChoiceGameTest_Step();
    JonesHealthChoiceGameTest_PressHealth();
    JonesHealthChoiceGameTest_PressLighter();

    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGameTest_numMuteCalls);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_GetSnapshot()->bValid);

    JonesHealthChoiceGame_Reset();
    TEST_ASSERT_FALSE(sithHealthChoice_IsActive());
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesHealthChoiceGameTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
}

#endif

TEST_GROUP_RUNNER(JonesHealthChoiceGame)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesHealthChoiceGame,
        BothButtonsAreMutedOnBothPagesAndUnmuteOnRelease);
    RUN_TEST_CASE(JonesHealthChoiceGame, HeldAtOpeningDoesNothingUntilReleasedAndPressed);
    RUN_TEST_CASE(JonesHealthChoiceGame, HealthOpensPageAndReleaseOnPageUsesTheItem);
    RUN_TEST_CASE(JonesHealthChoiceGame, PressSetsAndReleasingAfterSetUsesNothing);
    RUN_TEST_CASE(JonesHealthChoiceGame, PressingTheSetItemAgainReturnsToAutomatic);
    RUN_TEST_CASE(JonesHealthChoiceGame, LighterReturnsToWeaponPageAndHealthWinsSameFrame);
    RUN_TEST_CASE(JonesHealthChoiceGame,
        HeldOverClosingStaysMutedUntilReleasedForBothButtons);
    RUN_TEST_CASE(JonesHealthChoiceGame,
        EveryUnmutePathFollowsReleaseRuleForBothButtons);
    RUN_TEST_CASE(JonesHealthChoiceGame,
        HeldAcrossFocusLossOrCutsceneDoesNotHealUntilReleased);
    RUN_TEST_CASE(JonesHealthChoiceGame, KeyboardKeysAndKeyboardWheelAreUntouched);
#else
    RUN_TEST_CASE(JonesHealthChoiceGame, NonQolBuildLeavesNothingActiveMutedOrRequested);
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
