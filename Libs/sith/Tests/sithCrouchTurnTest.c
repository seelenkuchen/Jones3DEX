// Added: Faster moves, crouching: the speed of both moves, the turn halfway, the room above and the
// collision size in every order of presses.
#include <unity_fixture.h>

#include "sithFasterMovesTestSupport.h"

#include <math.h>

#include <sith/Gameplay/sithCrouchTurn.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/Null/stdControlNull.h>

#define STAND_Z 0.09f
#define CRAWL_Z (STAND_Z - SITHFASTERMOVESTEST_CROUCH_WAY)

TEST_GROUP(sithCrouchTurn);

TEST_SETUP(sithCrouchTurn)
{
    sithFasterMovesTest_Startup();
    sithAutoMoveTest_Tick();
}

TEST_TEAR_DOWN(sithCrouchTurn)
{
    stdControl_QueueKeyEvent(SITHFASTERMOVESTEST_KEY_CROUCH, 0);
    sithFasterMovesTest_Shutdown();
}

static void AssertStands(void)
{
    const SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    TEST_ASSERT_FALSE(sithFasterMovesTest_IsMoving());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(SITHPUPPET_MOVEMODE_NORMAL, pPlayer->pPuppetState->moveMode);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.04f, pPlayer->collide.movesize);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.09f, pPlayer->moveInfo.physics.height);
    TEST_ASSERT_TRUE((pPlayer->moveInfo.physics.flags & SITH_PF_ALIGNSURFACE) == 0);
    TEST_ASSERT_FLOAT_WITHIN(0.002f, STAND_Z, pPlayer->pos.z);
}

static void AssertCrawls(void)
{
    const SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    TEST_ASSERT_FALSE(sithFasterMovesTest_IsMoving());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CRAWLIDLE, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(SITHPUPPET_MOVEMODE_CRAWL, pPlayer->pPuppetState->moveMode);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.02f, pPlayer->collide.movesize);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.045f, pPlayer->moveInfo.physics.height);
    TEST_ASSERT_TRUE((pPlayer->moveInfo.physics.flags & SITH_PF_ALIGNSURFACE) != 0);
    TEST_ASSERT_FLOAT_WITHIN(0.002f, CRAWL_Z, pPlayer->pos.z);
}

// Presses crouch, checks the length of the whole move and lets one tick pass.
static void CrouchAndFinish(int numTicks)
{
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    const int numRest = sithFasterMovesTest_Finish(200);
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, numTicks, numRest + 1);
    sithAutoMoveTest_Tick();
}

TEST(sithCrouchTurn, BothMovesPlayFasterAndEndWhereTheOriginalOnesDo)
{
#if SITHAUTOMOVETEST_SUPPORTED
    CrouchAndFinish(SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_DOWN_FRAMES));
    AssertCrawls();
    CrouchAndFinish(SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_UP_FRAMES));
#else
    CrouchAndFinish(SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_DOWN_FRAMES));
    AssertCrawls();
    CrouchAndFinish(SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_UP_FRAMES));
#endif
    AssertStands();
}

TEST(sithCrouchTurn, OffKeepsTheOriginalSpeedAndIgnoresPressesDuringTheMove)
{
    sithFasterMoves_SetEnabled(0);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(20);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 2);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STAND_TO_CRAWL, sithAutoMoveTest_GetPlayer()->moveStatus);
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, SITHFASTERMOVESTEST_TICKS(SITHFASTERMOVESTEST_DOWN_FRAMES),
        24 + sithFasterMovesTest_Finish(200));
    sithAutoMoveTest_Tick();
    AssertCrawls();

    // A key that stays down stands him up again, as in the original.
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 85);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STAND_TO_CRAWL, sithAutoMoveTest_GetPlayer()->moveStatus);
}

#if SITHAUTOMOVETEST_SUPPORTED

// Runs the move while watching that neither the pose nor Indy jumps.
static int FinishSmoothly(SithPuppetSubMode submode)
{
    const SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    for ( int i = 1; i < 200; ++i )
    {
        const float lastFrame = sithFasterMovesTest_GetTrack(submode)->curFrame;
        const float lastZ     = pPlayer->pos.z;
        sithAutoMoveTest_Tick();
        TEST_ASSERT_FLOAT_WITHIN(0.002f, lastZ, pPlayer->pos.z);
        if ( !sithFasterMovesTest_IsMoving() )
        {
            return i;
        }

        TEST_ASSERT_NOT_NULL(sithFasterMovesTest_GetTrack(submode));
        TEST_ASSERT_FLOAT_WITHIN(1.0f, lastFrame, sithFasterMovesTest_GetTrack(submode)->curFrame);
    }

    return -1;
}

TEST(sithCrouchTurn, AnotherPressOnTheWayDownBringsHimBackUp)
{
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(19);
    const float turnFrame = sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_STAND2CRAWL)->curFrame;
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CRAWL_TO_STAND, sithAutoMoveTest_GetPlayer()->moveStatus);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.04f, sithAutoMoveTest_GetPlayer()->collide.movesize);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, turnFrame - 0.96f, sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_STAND2CRAWL)->curFrame);

    // The way back takes as long as the way there.
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, 20, 1 + FinishSmoothly(SITHPUPPETSUBMODE_STAND2CRAWL));
    sithAutoMoveTest_Ticks(2);
    AssertStands();

    // He can crouch again.
    CrouchAndFinish(SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_DOWN_FRAMES));
    AssertCrawls();
}

TEST(sithCrouchTurn, AnotherPressOnTheWayUpBringsHimBackDown)
{
    CrouchAndFinish(SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_DOWN_FRAMES));
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(25);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STAND_TO_CRAWL, sithAutoMoveTest_GetPlayer()->moveStatus);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.02f, sithAutoMoveTest_GetPlayer()->collide.movesize);
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, 26, 1 + FinishSmoothly(SITHPUPPETSUBMODE_CRAWL2STAND));
    sithAutoMoveTest_Ticks(2);
    AssertCrawls();
}

TEST(sithCrouchTurn, EveryNumberOfPressesEndsInTheRightState)
{
    for ( int numPresses = 2; numPresses <= 5; ++numPresses )
    {
        for ( int i = 0; i < numPresses; ++i )
        {
            sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
            sithAutoMoveTest_Ticks(3 + 2 * i);
        }

        TEST_ASSERT_GREATER_THAN(0, sithFasterMovesTest_Finish(200));
        sithAutoMoveTest_Ticks(2);
        if ( (numPresses & 1) != 0 )
        {
            AssertCrawls();
            CrouchAndFinish(SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_UP_FRAMES));
        }

        AssertStands();
        sithAutoMoveTest_GetPlayer()->pos.z = STAND_Z; // the physics, which doesn't run here, keeps his height
    }
}

TEST(sithCrouchTurn, ATurnInTheFirstTicksStandsHimUpAtOnce)
{
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Tick();
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(3);
    AssertStands();
}

TEST(sithCrouchTurn, TurnsInTheLastFramesStillFitTheFinalState)
{
    // Frame 45 has already given him the crawl's height.
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(46);
    TEST_ASSERT_TRUE(sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_STAND2CRAWL)->curFrame > 45.0f);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    TEST_ASSERT_GREATER_THAN(0, sithFasterMovesTest_Finish(200));
    sithAutoMoveTest_Ticks(2);
    AssertStands();

    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(46);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(4);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    TEST_ASSERT_GREATER_THAN(0, sithFasterMovesTest_Finish(200));
    sithAutoMoveTest_Ticks(2);
    AssertCrawls();
}

TEST(sithCrouchTurn, WithoutRoomHeGoesOnDown)
{
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(25);

    // A ceiling the original wouldn't let him stand up under.
    sithFasterMovesTest_AddCeiling(CRAWL_Z + 0.1f);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STAND_TO_CRAWL, sithAutoMoveTest_GetPlayer()->moveStatus);
    TEST_ASSERT_GREATER_THAN(0, sithFasterMovesTest_Finish(200));
    sithAutoMoveTest_Ticks(2);
    AssertCrawls();

    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 2);
    sithAutoMoveTest_Tick();
    AssertCrawls();

    // One he can stand up under.
    sithFasterMovesTest_AddCeiling(CRAWL_Z + 0.145f);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CRAWL_TO_STAND, sithAutoMoveTest_GetPlayer()->moveStatus);
}

TEST(sithCrouchTurn, AKeyHeldPastTheMoveDoesNotUndoIt)
{
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 120);
    AssertCrawls();

    sithAutoMoveTest_Tick();
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 120);
    AssertStands();
}

TEST(sithCrouchTurn, ShallowWaterRefusesTheWayDown)
{
    CrouchAndFinish(SITHFASTERMOVESTEST_FASTTICKS(SITHFASTERMOVESTEST_DOWN_FRAMES));
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(20);
    sithAutoMoveTest_GetFloor()->flags |= SITH_SURFACE_SHALLOWWATER;
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CRAWL_TO_STAND, sithAutoMoveTest_GetPlayer()->moveStatus);
    TEST_ASSERT_GREATER_THAN(0, sithFasterMovesTest_Finish(200));
    sithAutoMoveTest_Ticks(2);
    AssertStands();
}

TEST(sithCrouchTurn, ALoadedTurnedMoveGoesOnTheRightWay)
{
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(25);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(3);

    // A load resets the controls and gives a track that played backward the speed 1.
    sithPlayerControls_Reset();
    rdPuppetTrack* pTrack = sithFasterMovesTest_GetTrack(SITHPUPPETSUBMODE_STAND2CRAWL);
    const float frame     = pTrack->curFrame;
    pTrack->playbackSpeed = 1.0f;
    sithAutoMoveTest_Tick();
    TEST_ASSERT_TRUE(pTrack->curFrame < frame);
    TEST_ASSERT_GREATER_THAN(0, sithFasterMovesTest_Finish(200));
    sithAutoMoveTest_Ticks(2);
    AssertStands();
}

TEST(sithCrouchTurn, TurningTheOptionOffLetsTheTurnedMoveFinish)
{
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithAutoMoveTest_Ticks(25);
    sithFasterMovesTest_Press(SITHFASTERMOVESTEST_KEY_CROUCH, 1);
    sithFasterMoves_SetEnabled(0);
    TEST_ASSERT_INT_WITHIN(SITHFASTERMOVESTEST_SLACK, 25, sithFasterMovesTest_Finish(200));
    sithAutoMoveTest_Ticks(2);
    AssertStands();
}

#endif

TEST_GROUP_RUNNER(sithCrouchTurn)
{
    RUN_TEST_CASE(sithCrouchTurn, BothMovesPlayFasterAndEndWhereTheOriginalOnesDo);
    RUN_TEST_CASE(sithCrouchTurn, OffKeepsTheOriginalSpeedAndIgnoresPressesDuringTheMove);
#if SITHAUTOMOVETEST_SUPPORTED
    RUN_TEST_CASE(sithCrouchTurn, AnotherPressOnTheWayDownBringsHimBackUp);
    RUN_TEST_CASE(sithCrouchTurn, AnotherPressOnTheWayUpBringsHimBackDown);
    RUN_TEST_CASE(sithCrouchTurn, EveryNumberOfPressesEndsInTheRightState);
    RUN_TEST_CASE(sithCrouchTurn, ATurnInTheFirstTicksStandsHimUpAtOnce);
    RUN_TEST_CASE(sithCrouchTurn, TurnsInTheLastFramesStillFitTheFinalState);
    RUN_TEST_CASE(sithCrouchTurn, WithoutRoomHeGoesOnDown);
    RUN_TEST_CASE(sithCrouchTurn, AKeyHeldPastTheMoveDoesNotUndoIt);
    RUN_TEST_CASE(sithCrouchTurn, ShallowWaterRefusesTheWayDown);
    RUN_TEST_CASE(sithCrouchTurn, ALoadedTurnedMoveGoesOnTheRightWay);
    RUN_TEST_CASE(sithCrouchTurn, TurningTheOptionOffLetsTheTurnedMoveFinish);
#endif
}
