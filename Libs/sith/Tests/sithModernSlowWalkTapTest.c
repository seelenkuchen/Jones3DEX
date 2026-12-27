// Added: a tap of W or S in the Shift slow walk takes one precise step (ADR-0029, amendment
// 2026-12-27).
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithPlayerActions.h>

#include <rdroid/Math/rdVector.h>

#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include "sithModernKeyboardTestSupport.h"
#include "sithModernStepTestSupport.h"

TEST_GROUP(sithModernSlowWalkTap);

#define SITHMODERNTAP_TEST_OPTION_ON 0x06

static void sithModernSlowWalkTap_Press(int key)
{
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNTAP_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernKeyboardTest_ReadKey(key, 1);
}

static void sithModernSlowWalkTap_Release(int key)
{
    sithModernKeyboardTest_ReadKey(key, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
}

static void sithModernSlowWalkTap_RunUntilInactive(void)
{
    for ( int frame = 0; frame < 200 && sithPlayerActions_IsTimedStepActive(); ++frame )
    {
        sithModernStepTest_Frame(0.02f);
    }
}

static void sithModernSlowWalkTap_ResetWorld(float floorEdgeY)
{
    sithModernStepTest_ResetWorld(floorEdgeY);
    sithModernStepTest_SetStepTime(1.1f);
}

TEST_SETUP(sithModernSlowWalkTap)
{
    sithModernStepTest_Startup();
}

TEST_TEAR_DOWN(sithModernSlowWalkTap)
{
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_D, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernStepTest_Shutdown();
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernSlowWalkTap, ForwardTapTurnsThenStepsOnceAndFinishes)
{
    sithModernSlowWalkTap_ResetWorld(10.0f);
    sithModernStepTest_FaceYaw(90.0f);
    sithModernSlowWalkTap_Press(STDKEY_W);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();

    // Released at 0.38 s, before the 0.4 s hand-over, with a 1.1 s step animation.
    for ( int i = 0; i < 19; ++i )
    {
        sithModernStepTest_Frame(0.02f);
        TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
        TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
        TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pPlayer->moveStatus);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f * (0.38f / 1.1f), pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());

    sithModernSlowWalkTap_Release(STDKEY_W);
    sithModernSlowWalkTap_RunUntilInactive();

    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.0f, pPlayer->pos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());
}

TEST(sithModernSlowWalkTap, BackwardTapFacesCameraThenStepsOnce)
{
    sithModernSlowWalkTap_ResetWorld(10.0f);
    sithModernStepTest_FaceYaw(180.0f);
    sithModernSlowWalkTap_Press(STDKEY_S);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();

    for ( int i = 0; i < 19; ++i )
    {
        sithModernStepTest_Frame(0.02f);
        TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
        TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
        TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pPlayer->moveStatus);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.005f, -0.1f * (0.38f / 1.1f), pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());

    sithModernSlowWalkTap_Release(STDKEY_S);
    sithModernSlowWalkTap_RunUntilInactive();

    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FLOAT_WITHIN(0.005f, -0.1f, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());
}

TEST(sithModernSlowWalkTap, HeldForwardGoesOverIntoSlowWalkAt040)
{
    sithModernSlowWalkTap_ResetWorld(10.0f);
    sithModernSlowWalkTap_Press(STDKEY_W);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();

    for ( int i = 0; i < 19; ++i )
    {
        sithModernStepTest_Frame(0.02f);
        TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
        TEST_ASSERT_NOT_EQUAL(SITHPLAYERMOVE_STILL, pPlayer->moveStatus);
        TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    }
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f * (0.38f / 1.1f), pPlayer->pos.y);

    // At 0.4 s the running 1.1 s tap step ends and the slow walk owns the frame; no stand frame.
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_TRUE(sithPuppet_IsModeOnTrack(pPlayer, SITHPUPPETSUBMODE_WALK));
    TEST_ASSERT_FALSE(sithPuppet_IsModeOnTrack(pPlayer, SITHPUPPETSUBMODE_STAND));
    TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, rdVector_Len3(&pPlayer->moveInfo.physics.velocity));

    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
}

TEST(sithModernSlowWalkTap, HeldBackwardGoesOverIntoBackwardWalkAt040)
{
    sithModernSlowWalkTap_ResetWorld(10.0f);
    sithModernSlowWalkTap_Press(STDKEY_S);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();

    for ( int i = 0; i < 19; ++i )
    {
        sithModernStepTest_Frame(0.02f);
        TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
        TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
        TEST_ASSERT_NOT_EQUAL(SITHPLAYERMOVE_STILL, pPlayer->moveStatus);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.005f, -0.1f * (0.38f / 1.1f), pPlayer->pos.y);
    float beforeHandoverY = pPlayer->pos.y;

    // At 0.4 s the continuous backward walk owns the movement, still in the walk-back animation.
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_LESS_THAN_FLOAT(beforeHandoverY, pPlayer->pos.y);
    TEST_ASSERT_TRUE(sithPuppet_IsModeOnTrack(pPlayer, SITHPUPPETSUBMODE_WALKBACK));
    TEST_ASSERT_FALSE(sithPuppet_IsModeOnTrack(pPlayer, SITHPUPPETSUBMODE_STAND));
    TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, rdVector_Len3(&pPlayer->moveInfo.physics.velocity));

    float handoverY = pPlayer->pos.y;
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pPlayer->moveStatus);
    TEST_ASSERT_LESS_THAN_FLOAT(handoverY, pPlayer->pos.y);
}

TEST(sithModernSlowWalkTap, ShiftReleasedDuringTheStepFinishesIt)
{
    sithModernSlowWalkTap_ResetWorld(10.0f);
    sithModernSlowWalkTap_Press(STDKEY_W);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();

    for ( int i = 0; i < 19; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));

    sithModernSlowWalkTap_RunUntilInactive();
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pPlayer->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));

    // The backward step also finishes after Shift is released.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernSlowWalkTap_ResetWorld(10.0f);
    sithModernSlowWalkTap_Press(STDKEY_S);
    pPlayer = sithModernKeyboardTest_GetPlayer();
    for ( int i = 0; i < 19; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    sithModernSlowWalkTap_RunUntilInactive();
    TEST_ASSERT_FLOAT_WITHIN(0.005f, -0.1f, pPlayer->pos.y);
}

TEST(sithModernSlowWalkTap, AlreadyMovingShiftPressStartsNoStep)
{
    sithModernSlowWalkTap_ResetWorld(10.0f);
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNTAP_TEST_OPTION_ON;
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();

    // W held while running; pressing Shift then walks instead of tapping a step.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());

    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    sithModernSlowWalkTap_Release(STDKEY_W);

    // A walking or running Indy also goes straight into the slow walk.
    const SithThingMoveStatus aMoving[] = { SITHPLAYERMOVE_RUNNING, SITHPLAYERMOVE_WALKING, SITHPLAYERMOVE_WALKING };
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernStepTest_Frame(0.02f);
    for ( size_t i = 0; i < STD_ARRAYLEN(aMoving); ++i )
    {
        pPlayer->moveStatus = aMoving[i];
        sithModernSlowWalkTap_Press(STDKEY_W);
        sithModernStepTest_Frame(0.02f);
        TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
        TEST_ASSERT_EQUAL_FLOAT(0.5f, sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
        sithModernSlowWalkTap_Release(STDKEY_W);
        sithModernStepTest_Frame(0.02f);
    }
}

TEST(sithModernSlowWalkTap, SidewaysTapIsOneOriginalSidestep)
{
    sithModernStepTest_ResetWorld(10.0f);
    sithModernSlowWalkTap_Press(STDKEY_A);

    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));

    // Held A keeps the original sidestep key; a released tap does not.
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithModernKeyboardTest_ReadKey(STDKEY_D, 1);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    sithModernKeyboardTest_ReadKey(STDKEY_D, 0);
}
#else
TEST(sithModernSlowWalkTap, TapStepsAreOffInNonQolBuild)
{
    sithModernStepTest_ResetWorld(10.0f);
    sithModernSlowWalkTap_Press(STDKEY_W);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
}
#endif

TEST_GROUP_RUNNER(sithModernSlowWalkTap)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernSlowWalkTap, ForwardTapTurnsThenStepsOnceAndFinishes);
    RUN_TEST_CASE(sithModernSlowWalkTap, BackwardTapFacesCameraThenStepsOnce);
    RUN_TEST_CASE(sithModernSlowWalkTap, HeldForwardGoesOverIntoSlowWalkAt040);
    RUN_TEST_CASE(sithModernSlowWalkTap, HeldBackwardGoesOverIntoBackwardWalkAt040);
    RUN_TEST_CASE(sithModernSlowWalkTap, ShiftReleasedDuringTheStepFinishesIt);
    RUN_TEST_CASE(sithModernSlowWalkTap, AlreadyMovingShiftPressStartsNoStep);
    RUN_TEST_CASE(sithModernSlowWalkTap, SidewaysTapIsOneOriginalSidestep);
#else
    RUN_TEST_CASE(sithModernSlowWalkTap, TapStepsAreOffInNonQolBuild);
#endif
}
