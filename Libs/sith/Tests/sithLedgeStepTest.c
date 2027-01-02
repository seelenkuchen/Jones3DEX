// Added: Faster moves on a ledge: the speed while running and walking, the stop when the direction is
// released, and what Indy can do from there.
#include <unity_fixture.h>

#include "sithFasterMovesTestSupport.h"

#include <math.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithLedgeStep.h>

#include <rdroid/Math/rdVector.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/Null/stdControlNull.h>

#define HANG_Z (0.5f - 0.118f)

static float sithLedgeStepTest_hangY;

TEST_GROUP(sithLedgeStep);

TEST_SETUP(sithLedgeStep)
{
    sithFasterMovesTest_Startup();
    sithFasterMovesTest_HangOnSurface(-5.0f, 5.0f);
    sithControl_g_controlOptions |= 0x02; // Default to Run
    sithAutoMoveTest_Tick();
    sithLedgeStepTest_hangY = sithAutoMoveTest_GetPlayer()->pos.y;
}

TEST_TEAR_DOWN(sithLedgeStep)
{
    static const int aKeys[] = { STDKEY_LEFT, STDKEY_RIGHT, STDKEY_W, STDKEY_S, STDKEY_SPACE, STDKEY_LSHIFT };
    for ( size_t i = 0; i < sizeof(aKeys) / sizeof(aKeys[0]); ++i )
    {
        stdControl_QueueKeyEvent(aKeys[i], 0);
    }
    sithFasterMovesTest_Shutdown();
}

static void UseClassicControls(void)
{
    sithControl_SetModernControlStyle(false);
}

// Indy hangs at the ledge as after a grab, at rest and with his own collision size.
static void AssertHangs(float x)
{
    const SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    TEST_ASSERT_FALSE(sithFasterMovesTest_IsMoving());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_HANGING, pPlayer->moveStatus);
    TEST_ASSERT_NOT_NULL(sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_HANGLEDGE));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.04f, pPlayer->collide.movesize);
    TEST_ASSERT_TRUE((pPlayer->attach.flags & (SITH_ATTACH_CLIMBSURFACE | SITH_ATTACH_THINGFACE)) != 0);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, x, pPlayer->pos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, sithLedgeStepTest_hangY, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, HANG_Z, pPlayer->pos.z);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, pPlayer->moveInfo.physics.velocity.x);
}

// Holds the key until the first step has ended and returns its ticks.
static int TimeStep(int keyId)
{
    stdControl_QueueKeyEvent(keyId, 1);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_TRUE(sithFasterMovesTest_IsMoving());
    return 1 + sithFasterMovesTest_Finish(200);
}

TEST(sithLedgeStep, AStepIsFasterWhileRunningAndOriginalWhileWalking)
{
    UseClassicControls();
#if SITHAUTOMOVETEST_SUPPORTED
    const int numRunTicks = SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_STEP_FRAMES);
#else
    const int numRunTicks = SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_STEP_FRAMES);
#endif
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, numRunTicks, TimeStep(STDKEY_RIGHT));
    TEST_ASSERT_FLOAT_WITHIN(0.002f, SITHFASTERMOVESTEST_STEP_WAY, sithAutoMoveTest_GetPlayer()->pos.x);
    TEST_ASSERT_GREATER_THAN(0, sithFasterMovesTest_Finish(200)); // the second step

    // Without Default to Run he walks, as on a climbing wall.
    sithControl_g_controlOptions &= ~0x02;
    sithAutoMoveTest_Tick();
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_STEP_FRAMES),
        1 + sithFasterMovesTest_Finish(200));
}

TEST(sithLedgeStep, PullingUpIsFasterWhileRunningAndOriginalWhileWalking)
{
    UseClassicControls();
#if SITHAUTOMOVETEST_SUPPORTED
    const int numRunTicks = SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_PULLUP_FRAMES);
#else
    const int numRunTicks = SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_PULLUP_FRAMES);
#endif
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, numRunTicks, TimeStep(STDKEY_W));
    stdControl_QueueKeyEvent(STDKEY_W, 0);
    sithAutoMoveTest_Tick();

    sithFasterMovesTest_HangOnSurface(-5.0f, 5.0f);
    sithControl_g_controlOptions &= ~0x02;
    sithAutoMoveTest_Tick();
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_PULLUP_FRAMES),
        TimeStep(STDKEY_W));
}

TEST(sithLedgeStep, OffPlaysTheWholeStepAtTheOriginalSpeed)
{
    UseClassicControls();
    sithFasterMoves_SetEnabled(0);
    sithFasterMovesTest_Press(STDKEY_RIGHT, 5);
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_STEP_FRAMES),
        5 + sithFasterMovesTest_Finish(200));
    TEST_ASSERT_FLOAT_WITHIN(0.002f, SITHFASTERMOVESTEST_STEP_WAY, sithAutoMoveTest_GetPlayer()->pos.x);
}

#if SITHAUTOMOVETEST_SUPPORTED

// Steps for numTicks with the key, releases it, and checks that he stops there and the blend is over
// after 0.1 s. Returns where he hangs.
static float StepAndRelease(int keyId, int numTicks)
{
    const SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    sithFasterMovesTest_Press(keyId, numTicks);
    TEST_ASSERT_TRUE(sithFasterMovesTest_IsMoving());
    const float x = pPlayer->pos.x;

    int numRest = 0;
    while ( sithFasterMovesTest_IsMoving() && numRest < 50 )
    {
        sithAutoMoveTest_Tick();
        ++numRest;
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, x, pPlayer->pos.x);
    }

    TEST_ASSERT_INT_WITHIN(1, 5, numRest);
    AssertHangs(x);
    return x;
}

TEST(sithLedgeStep, HeStopsWhereTheDirectionIsReleased)
{
    UseClassicControls();
    const float x = StepAndRelease(STDKEY_RIGHT, 12);
    TEST_ASSERT_TRUE(x > 0.01f && x < 0.5f * SITHFASTERMOVESTEST_STEP_WAY);
    sithAutoMoveTest_Ticks(20);
    AssertHangs(x);

    const float leftX = StepAndRelease(STDKEY_LEFT, 20);
    TEST_ASSERT_TRUE(leftX < x - 0.02f);

    // A whole step from there.
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_STEP_FRAMES), TimeStep(STDKEY_RIGHT));
    TEST_ASSERT_FLOAT_WITHIN(0.002f, leftX + SITHFASTERMOVESTEST_STEP_WAY, sithAutoMoveTest_GetPlayer()->pos.x);
}

TEST(sithLedgeStep, ATapMovesHimOnlyALittle)
{
    UseClassicControls();
    TEST_ASSERT_TRUE(StepAndRelease(STDKEY_RIGHT, 2) < 0.005f);
}

TEST(sithLedgeStep, TheStopWorksWithTheModernDirections)
{
    sithControl_SetModernControlStyle(true);
    TEST_ASSERT_TRUE(StepAndRelease(STDKEY_RIGHT, 12) > 0.01f);

    // The stick, whose half tilt isn't the run speed of a climbing wall either way.
    sithAutoMoveTest_SetStick(-1.0f, 0.0f);
    sithAutoMoveTest_Ticks(12);
    const float x = sithAutoMoveTest_GetPlayer()->pos.x;
    TEST_ASSERT_TRUE(sithFasterMovesTest_IsMoving());
    sithAutoMoveTest_SetStick(0.0f, 0.0f);
    sithAutoMoveTest_Ticks(8);
    AssertHangs(x);
}

TEST(sithLedgeStep, TheStopWorksOnTheLedgeOfAThing)
{
    sithFasterMovesTest_HangOnThing(-1.0f, 1.0f);
    sithAutoMoveTest_Tick();
    sithLedgeStepTest_hangY = sithAutoMoveTest_GetPlayer()->pos.y;
    TEST_ASSERT_TRUE((sithAutoMoveTest_GetPlayer()->attach.flags & SITH_ATTACH_THINGFACE) != 0);

    UseClassicControls();
    StepAndRelease(STDKEY_RIGHT, 12);
    TEST_ASSERT_TRUE((sithAutoMoveTest_GetPlayer()->attach.flags & SITH_ATTACH_THINGFACE) != 0);
    StepAndRelease(STDKEY_LEFT, 20);
}

TEST(sithLedgeStep, TheOppositeDirectionStopsFirstAndThenMovesBack)
{
    UseClassicControls();
    sithFasterMovesTest_Press(STDKEY_LEFT, 15);
    const float x = sithAutoMoveTest_GetPlayer()->pos.x;
    stdControl_QueueKeyEvent(STDKEY_RIGHT, 1);
    sithAutoMoveTest_Ticks(3);
    TEST_ASSERT_NULL(sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_HANGSHIMRIGHT));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, x, sithAutoMoveTest_GetPlayer()->pos.x);

    sithAutoMoveTest_Ticks(10);
    TEST_ASSERT_NOT_NULL(sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_HANGSHIMRIGHT));
    TEST_ASSERT_TRUE(sithAutoMoveTest_GetPlayer()->pos.x > x + 0.003f);
}

TEST(sithLedgeStep, FromAStopHeCanPullUpAndDrop)
{
    UseClassicControls();
    StepAndRelease(STDKEY_RIGHT, 12);
    sithFasterMovesTest_Press(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PULLINGUP, sithAutoMoveTest_GetPlayer()->moveStatus);
    sithAutoMoveTest_Tick();

    sithFasterMovesTest_HangOnSurface(-5.0f, 5.0f);
    sithAutoMoveTest_GetPlayer()->thingInfo.actorInfo.bForceMovePlay = 0;
    sithAutoMoveTest_GetPlayer()->collide.movesize = 0.04f;
    sithAutoMoveTest_Tick();
    StepAndRelease(STDKEY_RIGHT, 12);
    sithFasterMovesTest_Press(STDKEY_S, 1);
    TEST_ASSERT_TRUE(sithAutoMoveTest_GetPlayer()->moveStatus != SITHPLAYERMOVE_HANGING);
}

TEST(sithLedgeStep, WithoutALedgeAtHisHandsTheStepGoesOn)
{
    UseClassicControls();
    stdControl_QueueKeyEvent(STDKEY_RIGHT, 1);
    sithAutoMoveTest_Ticks(12);
    sithFasterMovesTest_SetLedge(false);
    stdControl_QueueKeyEvent(STDKEY_RIGHT, 0);
    sithAutoMoveTest_Ticks(5);
    const float x = sithAutoMoveTest_GetPlayer()->pos.x;
    sithAutoMoveTest_Tick();
    TEST_ASSERT_TRUE(sithAutoMoveTest_GetPlayer()->pos.x > x + 0.001f);

    // He stops as soon as there is one again.
    sithFasterMovesTest_SetLedge(true);
    sithAutoMoveTest_Tick();
    const float stopX = sithAutoMoveTest_GetPlayer()->pos.x;
    sithAutoMoveTest_Ticks(6);
    AssertHangs(stopX);
}

TEST(sithLedgeStep, ALedgeAnotherGrabWouldPullHimToIsNotTaken)
{
    UseClassicControls();
    SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    stdControl_QueueKeyEvent(STDKEY_RIGHT, 1);
    sithAutoMoveTest_Ticks(12);

    // The ledge is in reach of his hands, but 0.015 further away than one he holds.
    rdVector_MultAcc3(&pPlayer->forceMoveStartPos, &pPlayer->orient.lvec, -0.015f);
    sithAutoMoveTest_Tick();
    stdControl_QueueKeyEvent(STDKEY_RIGHT, 0);
    const float x = pPlayer->pos.x;
    sithAutoMoveTest_Ticks(5);
    TEST_ASSERT_TRUE(pPlayer->pos.x > x + 0.005f);

    rdVector_MultAcc3(&pPlayer->forceMoveStartPos, &pPlayer->orient.lvec, 0.015f);
    sithAutoMoveTest_Ticks(2);
    const float stopX = pPlayer->pos.x;
    sithAutoMoveTest_Ticks(6);
    AssertHangs(stopX);
}

TEST(sithLedgeStep, AnotherLedgeRightAboveDoesNotKeepHimFromStopping)
{
    UseClassicControls();
    sithFasterMovesTest_AddLedgeAbove();
    StepAndRelease(STDKEY_RIGHT, 12);
    StepAndRelease(STDKEY_LEFT, 20);
}

TEST(sithLedgeStep, NearTheEndHeNeverGetsFurtherThanAWholeStepWould)
{
    UseClassicControls();
    sithFasterMovesTest_HangOnSurface(-1.0f, 0.15f);
    sithAutoMoveTest_Tick();

    // Many short steps: each one needs the ledge 0.1 further on, as in the original.
    for ( int i = 0; i < 40; ++i )
    {
        sithFasterMovesTest_Press(STDKEY_RIGHT, 6);
        sithAutoMoveTest_Ticks(8);
    }

    const float x = sithAutoMoveTest_GetPlayer()->pos.x;
    AssertHangs(x);
    TEST_ASSERT_TRUE(x > 0.04f && x < 0.15f - 0.1f + SITHFASTERMOVESTEST_STEP_WAY);
}

TEST(sithLedgeStep, ASaveEndsTheStopFirst)
{
    UseClassicControls();
    sithFasterMovesTest_Press(STDKEY_RIGHT, 12);
    sithAutoMoveTest_Tick();
    const float x = sithAutoMoveTest_GetPlayer()->pos.x;
    TEST_ASSERT_TRUE(sithFasterMovesTest_IsMoving());
    sithLedgeStep_PrepareSave(sithAutoMoveTest_GetPlayer());
    AssertHangs(x);
    TEST_ASSERT_NULL(sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_HANGSHIMRIGHT));

    // A running step is saved as it is.
    sithFasterMovesTest_Press(STDKEY_RIGHT, 12);
    sithLedgeStep_PrepareSave(sithAutoMoveTest_GetPlayer());
    TEST_ASSERT_TRUE(sithFasterMovesTest_IsMoving());
}

#endif

TEST_GROUP_RUNNER(sithLedgeStep)
{
    RUN_TEST_CASE(sithLedgeStep, AStepIsFasterWhileRunningAndOriginalWhileWalking);
    RUN_TEST_CASE(sithLedgeStep, PullingUpIsFasterWhileRunningAndOriginalWhileWalking);
    RUN_TEST_CASE(sithLedgeStep, OffPlaysTheWholeStepAtTheOriginalSpeed);
#if SITHAUTOMOVETEST_SUPPORTED
    RUN_TEST_CASE(sithLedgeStep, HeStopsWhereTheDirectionIsReleased);
    RUN_TEST_CASE(sithLedgeStep, ATapMovesHimOnlyALittle);
    RUN_TEST_CASE(sithLedgeStep, TheStopWorksWithTheModernDirections);
    RUN_TEST_CASE(sithLedgeStep, TheStopWorksOnTheLedgeOfAThing);
    RUN_TEST_CASE(sithLedgeStep, TheOppositeDirectionStopsFirstAndThenMovesBack);
    RUN_TEST_CASE(sithLedgeStep, FromAStopHeCanPullUpAndDrop);
    RUN_TEST_CASE(sithLedgeStep, WithoutALedgeAtHisHandsTheStepGoesOn);
    RUN_TEST_CASE(sithLedgeStep, ALedgeAnotherGrabWouldPullHimToIsNotTaken);
    RUN_TEST_CASE(sithLedgeStep, AnotherLedgeRightAboveDoesNotKeepHimFromStopping);
    RUN_TEST_CASE(sithLedgeStep, NearTheEndHeNeverGetsFurtherThanAWholeStepWould);
    RUN_TEST_CASE(sithLedgeStep, ASaveEndsTheStopFirst);
#endif
}
