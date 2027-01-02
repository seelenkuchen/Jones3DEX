// Added: Auto-grab ladders (gameplay.autoGrabLadders), driven through the real player controls, key
// bindings and stick.
#include <unity_fixture.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithLadderGrab.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>

#include <std/General/std.h>
#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include "sithAutoMoveTestSupport.h"
#include "sithModernKeyboardTestSupport.h"

#define SITHLADDERGRABTEST_WALL_Y 0.06f // 0.02 in front of him; the search reaches 0.08

static SithThing* sithLadderGrabTest_pPlayer;

TEST_GROUP(sithLadderGrab);

TEST_SETUP(sithLadderGrab)
{
    sithAutoMoveTest_Startup();
    sithLadderGrabTest_pPlayer = sithAutoMoveTest_GetPlayer();
}

TEST_TEAR_DOWN(sithLadderGrab)
{
    sithAutoMoveTest_Shutdown();
}

static bool sithLadderGrabTest_IsOnWall(void)
{
    return (sithLadderGrabTest_pPlayer->attach.flags & SITH_ATTACH_CLIMBSURFACE) != 0;
}

// Ticks until he holds the wall; returns how many, or -1.
static int sithLadderGrabTest_TicksToGrab(int maxTicks)
{
    for ( int i = 1; i <= maxTicks; ++i )
    {
        sithAutoMoveTest_Tick();
        if ( sithLadderGrabTest_IsOnWall() )
        {
            return i;
        }
    }
    return -1;
}

static void sithLadderGrabTest_AddLadder(void)
{
    sithAutoMoveTest_AddWall(SITHLADDERGRABTEST_WALL_Y, SITH_SURFACE_CLIMBABLE);
}

#if SITHAUTOMOVETEST_SUPPORTED
// Puts him back on the ground in front of the wall, as after a jump off or a climb down.
static void sithLadderGrabTest_LeaveWall(void)
{
    sithPuppet_RemoveAllTracks(sithLadderGrabTest_pPlayer);
    sithLadderGrabTest_pPlayer->pos                                  = (rdVector3){ 0.0f, 0.0f, 0.09f };
    sithLadderGrabTest_pPlayer->moveStatus                           = SITHPLAYERMOVE_STILL;
    sithLadderGrabTest_pPlayer->attach.flags                         = SITH_ATTACH_SURFACE;
    sithLadderGrabTest_pPlayer->attach.pFace                         = &sithAutoMoveTest_GetFloor()->face;
    sithLadderGrabTest_pPlayer->attach.attachedToStructure.pSurfaceAttached = sithAutoMoveTest_GetFloor();
    sithLadderGrabTest_pPlayer->thingInfo.actorInfo.bControlsDisabled = 0;
    sithLadderGrabTest_pPlayer->thingInfo.actorInfo.bForceMovePlay    = 0;
    sithAutoMoveTest_FaceYaw(0.0f);
}

TEST(sithLadderGrab, AFullyPushedStickGrabsAtOnce)
{
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetStick(0.0f, -0.95f);
    TEST_ASSERT_EQUAL_INT(1, sithLadderGrabTest_TicksToGrab(1));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_MOUNTING_WALL, sithLadderGrabTest_pPlayer->moveStatus);
    TEST_ASSERT_NOT_NULL(sithPuppet_GetModeTrack(sithLadderGrabTest_pPlayer, SITHPUPPETSUBMODE_MOUNTWALL));
}

TEST(sithLadderGrab, APartlyPushedStickNeverGrabs)
{
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetStick(0.0f, -0.94f);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(60));
}

// Classic pads bind the stick's axes as the movement keys, so a slow push is a full key press too.
TEST(sithLadderGrab, APartlyPushedStickBoundAsKeysNeverGrabs)
{
    sithLadderGrabTest_AddLadder();
    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    sithAutoMoveTest_SetStick(0.0f, -0.5f);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(60));
}

static void sithLadderGrabTest_CheckKeyHold(void)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(11, sithLadderGrabTest_TicksToGrab(60)); // the first tick, then 0.2 s
}

TEST(sithLadderGrab, KeysGrabAfterAFifthOfASecond)
{
    sithLadderGrabTest_CheckKeyHold();
}

TEST(sithLadderGrab, KeysGrabInTheClassicStyleToo)
{
    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
    sithLadderGrabTest_CheckKeyHold();
}

TEST(sithLadderGrab, ReleasingTheKeyStartsTheTimeOver)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(9));
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithAutoMoveTest_Tick();
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(11, sithLadderGrabTest_TicksToGrab(60));
}

TEST(sithLadderGrab, TurningAwayStartsTheTimeOver)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(9));
    sithModernKeyboardTest_ReadKey(STDKEY_D, 1); // 45 degrees to the wall
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(3));
    sithModernKeyboardTest_ReadKey(STDKEY_D, 0);
    TEST_ASSERT_GREATER_THAN_INT(10, sithLadderGrabTest_TicksToGrab(60));
}

TEST(sithLadderGrab, LosingTheWallStartsTheTimeOver)
{
    SithSurface* pWall = sithAutoMoveTest_AddWall(SITHLADDERGRABTEST_WALL_Y, SITH_SURFACE_CLIMBABLE);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(9));
    pWall->flags &= ~SITH_SURFACE_CLIMBABLE;
    sithAutoMoveTest_Tick();
    pWall->flags |= SITH_SURFACE_CLIMBABLE;
    TEST_ASSERT_EQUAL_INT(11, sithLadderGrabTest_TicksToGrab(60));
}

TEST(sithLadderGrab, APauseStartsTheTimeOver)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(9));
    sithTime_g_bPaused = 1;
    sithAutoMoveTest_Ticks(20);
    TEST_ASSERT_FALSE(sithLadderGrabTest_IsOnWall());
    sithTime_g_bPaused = 0;
    TEST_ASSERT_EQUAL_INT(11, sithLadderGrabTest_TicksToGrab(60));
}

TEST(sithLadderGrab, AWallTooFarAwayIsLeftAlone)
{
    sithAutoMoveTest_AddWall(0.2f, SITH_SURFACE_CLIMBABLE);
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_FALSE(sithLadderGrabTest_IsOnWall());
}

// A 1 m or 2 m climb-on needs Jump as before.
TEST(sithLadderGrab, AWallThatIsNotClimbableIsLeftAlone)
{
    sithAutoMoveTest_AddWall(SITHLADDERGRABTEST_WALL_Y, SITH_SURFACE_LEDGE);
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    for ( int i = 0; i < 60; ++i )
    {
        sithAutoMoveTest_Tick();
        TEST_ASSERT_FALSE(sithAutoMoveTest_IsPushing()); // no climb-on's forced move either
    }
    TEST_ASSERT_FALSE(sithLadderGrabTest_IsOnWall());
}

TEST(sithLadderGrab, AWeaponInHandStaysInHand)
{
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetWeapon(SITHWEAPON_PISTOL);
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(1));
}

// He looks at the wall, but the input asks for the side or the back.
TEST(sithLadderGrab, OnlyAMoveStraightIntoTheWallGrabs)
{
    static const float aSticks[][2] = { { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.8f, -0.6f }, { -0.8f, -0.6f } };
    sithLadderGrabTest_AddLadder();
    for ( size_t i = 0; i < STD_ARRAYLEN(aSticks); ++i )
    {
        sithAutoMoveTest_FaceYaw(0.0f);
        sithAutoMoveTest_SetStick(aSticks[i][0], aSticks[i][1]);
        TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(1));
    }
}

// Locked, he faces the target while the stick moves him; only the stick's own direction counts.
TEST(sithLadderGrab, ALockFacingTheWallDoesNotGrabOnASideStep)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_F, 1);
    sithAutoMoveTest_SetStick(0.7f, -0.72f);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(1));
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());

    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(1, sithLadderGrabTest_TicksToGrab(1));
}

TEST(sithLadderGrab, AQuickStepTowardTheWallDoesNotGrab)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(1));
}

TEST(sithLadderGrab, NotInTheAirCrawlingImmobileOrWithDisabledControls)
{
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    SithActorInfo* pActor = &sithLadderGrabTest_pPlayer->thingInfo.actorInfo;

    pActor->flags |= SITH_AF_CONTROLSDISABLED;
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(2));
    pActor->flags &= ~SITH_AF_CONTROLSDISABLED;

    pActor->flags |= SITH_AF_IMMOBILE;
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(2));
    pActor->flags &= ~SITH_AF_IMMOBILE;

    sithPlayerControls_g_bCutsceneMode = 1;
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(2));
    sithPlayerControls_g_bCutsceneMode = 0;

    sithLadderGrabTest_pPlayer->moveStatus = SITHPLAYERMOVE_CRAWLIDLE;
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(1));
    sithLadderGrabTest_LeaveWall();

    sithLadderGrabTest_pPlayer->attach.flags = 0;
    sithModernControls_Update(sithLadderGrabTest_pPlayer, SITHAUTOMOVETEST_TICK);
    TEST_ASSERT_FALSE(sithLadderGrab_WantsWall(sithLadderGrabTest_pPlayer));
    sithLadderGrabTest_pPlayer->attach.flags = SITH_ATTACH_SURFACE;
    sithModernControls_Update(sithLadderGrabTest_pPlayer, SITHAUTOMOVETEST_TICK);
    TEST_ASSERT_TRUE(sithLadderGrab_WantsWall(sithLadderGrabTest_pPlayer));
}

// After he left the wall the same push doesn't grab again; letting go once does it.
TEST(sithLadderGrab, NoSecondGrabUntilTheStickWasReleased)
{
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(1, sithLadderGrabTest_TicksToGrab(1));
    sithAutoMoveTest_Tick();

    sithLadderGrabTest_LeaveWall();
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(60));

    sithAutoMoveTest_SetStick(0.0f, 0.0f);
    sithAutoMoveTest_Tick();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(1, sithLadderGrabTest_TicksToGrab(1));
}

TEST(sithLadderGrab, NoSecondGrabUntilTheInputPointedAwayOnce)
{
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(1, sithLadderGrabTest_TicksToGrab(1));
    sithAutoMoveTest_Tick();
    sithLadderGrabTest_LeaveWall();

    sithAutoMoveTest_SetStick(0.7f, -0.7f); // beside it still counts as toward it
    sithAutoMoveTest_Tick();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    sithAutoMoveTest_FaceYaw(0.0f);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(5));

    sithAutoMoveTest_SetStick(0.0f, 1.0f);
    sithAutoMoveTest_Tick();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    sithLadderGrabTest_LeaveWall();
    TEST_ASSERT_EQUAL_INT(1, sithLadderGrabTest_TicksToGrab(1));
}

TEST(sithLadderGrab, KeysDoNotGrabAgainWithoutARelease)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(11, sithLadderGrabTest_TicksToGrab(60));
    sithAutoMoveTest_Tick();
    sithLadderGrabTest_LeaveWall();
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(60));
}

// A load, a death and a teleport all end in this reset.
TEST(sithLadderGrab, TheResetForgetsTheHeldTimeAndTheWallHeLeft)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(9));
    sithPlayerControls_Reset();
    TEST_ASSERT_EQUAL_INT(11, sithLadderGrabTest_TicksToGrab(60));

    sithLadderGrabTest_LeaveWall();
    sithPlayerControls_Reset();
    TEST_ASSERT_EQUAL_INT(11, sithLadderGrabTest_TicksToGrab(60));
}

// At the edge above a ladder the wall's face looks the same way as he does, so only the climb-down
// gesture can take it; the same held push then doesn't grab on the way.
TEST(sithLadderGrab, TheWallBelowAnEdgeIsNotGrabbedFromAbove)
{
    SithSurface* pWall = sithAutoMoveTest_AddWall(SITHLADDERGRABTEST_WALL_Y, SITH_SURFACE_CLIMBABLE);
    pWall->face.normal = (rdVector3){ 0.0f, 1.0f, 0.0f };
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(20));
}

TEST(sithLadderGrab, AClimbDownCountsAsBeingOnTheWall)
{
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    sithLadderGrabTest_pPlayer->moveStatus = SITHPLAYERMOVE_CLIMBING_DOWN;
    sithLadderGrab_BeginFrame(sithLadderGrabTest_pPlayer);
    sithLadderGrabTest_LeaveWall();
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(20));
}

TEST(sithLadderGrab, NoSearchWithoutAnInputThatMayGrab)
{
    sithLadderGrabTest_AddLadder();
    sithModernControls_Update(sithLadderGrabTest_pPlayer, SITHAUTOMOVETEST_TICK);
    TEST_ASSERT_FALSE(sithLadderGrab_WantsWall(sithLadderGrabTest_pPlayer));
    sithAutoMoveTest_SetStick(0.0f, -0.9f);
    sithModernControls_Update(sithLadderGrabTest_pPlayer, SITHAUTOMOVETEST_TICK);
    TEST_ASSERT_FALSE(sithLadderGrab_WantsWall(sithLadderGrabTest_pPlayer));
}
#endif // SITHAUTOMOVETEST_SUPPORTED

TEST(sithLadderGrab, JumpStillGrabsAtOnce)
{
    sithLadderGrabTest_AddLadder();
    sithModernKeyboardTest_ReadKey(STDKEY_SPACE, 1);
    TEST_ASSERT_EQUAL_INT(1, sithLadderGrabTest_TicksToGrab(1));
}

// Option off, and in a build without the option whatever the setter says: only Jump grabs.
TEST(sithLadderGrab, WithTheOptionOffOnlyJumpGrabs)
{
    sithLadderGrab_SetEnabled(SITHAUTOMOVETEST_SUPPORTED ? 0 : 1);
    TEST_ASSERT_EQUAL_INT(0, sithLadderGrab_IsEnabled());
    sithLadderGrabTest_AddLadder();
    sithAutoMoveTest_SetStick(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(30));
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(-1, sithLadderGrabTest_TicksToGrab(30));
}

TEST_GROUP_RUNNER(sithLadderGrab)
{
#if SITHAUTOMOVETEST_SUPPORTED
    RUN_TEST_CASE(sithLadderGrab, AFullyPushedStickGrabsAtOnce);
    RUN_TEST_CASE(sithLadderGrab, APartlyPushedStickNeverGrabs);
    RUN_TEST_CASE(sithLadderGrab, APartlyPushedStickBoundAsKeysNeverGrabs);
    RUN_TEST_CASE(sithLadderGrab, KeysGrabAfterAFifthOfASecond);
    RUN_TEST_CASE(sithLadderGrab, KeysGrabInTheClassicStyleToo);
    RUN_TEST_CASE(sithLadderGrab, ReleasingTheKeyStartsTheTimeOver);
    RUN_TEST_CASE(sithLadderGrab, TurningAwayStartsTheTimeOver);
    RUN_TEST_CASE(sithLadderGrab, LosingTheWallStartsTheTimeOver);
    RUN_TEST_CASE(sithLadderGrab, APauseStartsTheTimeOver);
    RUN_TEST_CASE(sithLadderGrab, AWallTooFarAwayIsLeftAlone);
    RUN_TEST_CASE(sithLadderGrab, AWallThatIsNotClimbableIsLeftAlone);
    RUN_TEST_CASE(sithLadderGrab, AWeaponInHandStaysInHand);
    RUN_TEST_CASE(sithLadderGrab, OnlyAMoveStraightIntoTheWallGrabs);
    RUN_TEST_CASE(sithLadderGrab, ALockFacingTheWallDoesNotGrabOnASideStep);
    RUN_TEST_CASE(sithLadderGrab, AQuickStepTowardTheWallDoesNotGrab);
    RUN_TEST_CASE(sithLadderGrab, NotInTheAirCrawlingImmobileOrWithDisabledControls);
    RUN_TEST_CASE(sithLadderGrab, NoSecondGrabUntilTheStickWasReleased);
    RUN_TEST_CASE(sithLadderGrab, NoSecondGrabUntilTheInputPointedAwayOnce);
    RUN_TEST_CASE(sithLadderGrab, KeysDoNotGrabAgainWithoutARelease);
    RUN_TEST_CASE(sithLadderGrab, TheResetForgetsTheHeldTimeAndTheWallHeLeft);
    RUN_TEST_CASE(sithLadderGrab, TheWallBelowAnEdgeIsNotGrabbedFromAbove);
    RUN_TEST_CASE(sithLadderGrab, AClimbDownCountsAsBeingOnTheWall);
    RUN_TEST_CASE(sithLadderGrab, NoSearchWithoutAnInputThatMayGrab);
#endif
    RUN_TEST_CASE(sithLadderGrab, JumpStillGrabsAtOnce);
    RUN_TEST_CASE(sithLadderGrab, WithTheOptionOffOnlyJumpGrabs);
}
