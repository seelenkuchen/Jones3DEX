// Added: the held Modern quick-step repeats after the hold (ADR-0029, amendment 2026-12-27).
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>

#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include "sithModernKeyboardTestSupport.h"
#include "sithModernStepTestSupport.h"

TEST_GROUP(sithModernQuickStepRepeat);

#define SITHMODERNREPEAT_TEST_OPTION_ON 0x06
// Measured in the running game on 2026-12-27: a free original sidestep travels 0.0465 units.
#define SITHMODERNREPEAT_TEST_SIDESTEP_DISTANCE 0.0465f

static SithThing* sithModernQuickStepRepeat_HoldForward(void)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    return pPlayer;
}

static void sithModernQuickStepRepeat_Release(void)
{
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 0);
}

static void sithModernQuickStepRepeat_RunUntilInactive(SithThing* pPlayer, float secDeltaTime)
{
    for ( int frame = 0; frame < 200 && sithPlayerActions_IsTimedStepActive(); ++frame )
    {
        sithModernStepTest_Frame(secDeltaTime);
    }
    (void)pPlayer;
}

TEST_SETUP(sithModernQuickStepRepeat)
{
    sithModernStepTest_Startup();
}

TEST_TEAR_DOWN(sithModernQuickStepRepeat)
{
    sithModernQuickStepRepeat_Release();
    sithTime_Resume();
    sithModernStepTest_Shutdown();
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernQuickStepRepeat, TapTakesOnePreciseStepAndStops)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 5; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    sithModernQuickStepRepeat_Release();
    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.02f);

    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pPlayer->pos.x);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pPlayer->moveStatus);

    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pPlayer->pos.y);
}

TEST(sithModernQuickStepRepeat, HeldPushRepeatsAtTheHoldTimes)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, pPlayer->pos.y);

    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, pPlayer->pos.y);

    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.3f, pPlayer->pos.y);

    sithModernQuickStepRepeat_Release();
    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.02f);
    float finalY = pPlayer->pos.y;
    TEST_ASSERT_FLOAT_WITHIN(0.01f, roundf(finalY / 0.1f) * 0.1f, finalY);
}

TEST(sithModernQuickStepRepeat, ReleaseDuringStepTwoFinishesItAndStops)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    int frames = 0;
    while ( pPlayer->pos.y < 0.105f && frames < 100 )
    {
        sithModernStepTest_Frame(0.02f);
        ++frames;
    }
    TEST_ASSERT_TRUE(frames < 100);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    sithModernQuickStepRepeat_Release();
    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.02f);
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.2f, pPlayer->pos.y);

    for ( int i = 0; i < 30; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.2f, pPlayer->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, ReleaseAt039NeverStartsASecondStep)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 39; ++i )
    {
        sithModernStepTest_Frame(0.01f);
    }
    sithModernQuickStepRepeat_Release();
    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.01f);

    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pPlayer->pos.y);
    for ( int i = 0; i < 60; ++i )
    {
        sithModernStepTest_Frame(0.01f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pPlayer->pos.y);
}

TEST(sithModernQuickStepRepeat, ChangingDirectionWhileHeldStepsTheNewWay)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    float maxY = 0.0f;
    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
        if ( pPlayer->pos.y > maxY )
        {
            maxY = pPlayer->pos.y;
        }
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, pPlayer->pos.y);

    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.015f, 0.0f, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, maxY);
}

TEST(sithModernQuickStepRepeat, ModifierReleasedFirstStopsTheRepeat)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 5; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 0);

    for ( int i = 0; i < 40 && sithPlayerActions_IsTimedStepActive(); ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));

    // Releasing the direction ends the normal walking that followed the step.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
}

TEST(sithModernQuickStepRepeat, HeldStickRepeatsWithoutLock)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_SetStick(0.0f, -1.0f);

    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, pPlayer->pos.y);
    for ( int i = 0; i < 20; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, pPlayer->pos.y);

    sithModernKeyboardTest_SetStick(0.0f, 0.0f);
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 0);
}

TEST(sithModernQuickStepRepeat, HeldKeysRepeatWithTargetLock)
{
    sithModernStepTest_ResetWorld(10.0f);
    sithModernStepTest_SetTarget(true);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;

    sithModernKeyboardTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());

    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    // Locked steps run at 2x speed: the first 0.1 finishes by 0.2 s and the next starts at 0.4 s.
    for ( int i = 0; i < 9; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, pPlayer->pos.y);
    for ( int i = 0; i < 10; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_GREATER_THAN_FLOAT(0.101f, pPlayer->pos.y);

    sithModernQuickStepRepeat_Release();
    sithModernKeyboardTest_ReadKey(STDKEY_F, 0);
}

TEST(sithModernQuickStepRepeat, BlockedAtALedgeDoesNotRetryOrClimbDown)
{
    sithModernStepTest_ResetWorld(0.06f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 60; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, pPlayer->pos.y);
    TEST_ASSERT_LESS_THAN_FLOAT(0.06f, pPlayer->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_NOT_EQUAL(SITHPLAYERMOVE_HANGING, pPlayer->moveStatus);
    TEST_ASSERT_NOT_EQUAL(SITHPLAYERMOVE_CLIMBIDLE, pPlayer->moveStatus);

    float stoppedY = pPlayer->pos.y;
    for ( int i = 0; i < 60; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, stoppedY, pPlayer->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, BlockedAtAWallDoesNotRetryEveryFrame)
{
    sithModernStepTest_ResetWorld(10.0f);
    sithModernStepTest_AddWall(0.06f, 10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 40; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    float firstY = pPlayer->pos.y;
    TEST_ASSERT_LESS_THAN_FLOAT(0.1f, firstY);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());

    for ( int i = 0; i < 60; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, firstY, pPlayer->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, PauseEndsTheRepeat)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 10; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.05f, pPlayer->pos.y);

    sithTime_Pause();
    sithModernControls_Update(pPlayer, 0.02f);
    sithTime_Resume();

    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.02f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, pPlayer->pos.y);
    for ( int i = 0; i < 40; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.1f, pPlayer->pos.y);
}

TEST(sithModernQuickStepRepeat, WeaponInHandStillRepeats)
{
    sithModernStepTest_ResetWorld(10.0f);
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    pPlayer->thingInfo.actorInfo.pPlayer->curWeaponID = SITHWEAPON_PISTOL;
    pPlayer->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
    pPlayer->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_PISTOL;
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);

    for ( int i = 0; i < 40; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, pPlayer->pos.y);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
}


TEST(sithModernQuickStepRepeat, FreeForwardAndBackStepsRepeatOnSlope)
{
    const float cos30 = 0.8660254f;

    sithModernStepTest_ResetWorld(10.0f);
    sithModernStepTest_SetSlope(30.0f, 0.0f, 1.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();
    float startZ = pPlayer->pos.z;
    for ( int i = 0; i < 40; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f * cos30, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.015f, 0.1f, pPlayer->pos.z - startZ);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    sithModernQuickStepRepeat_Release();
    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.02f);

    sithModernStepTest_ResetWorld(10.0f);
    sithModernStepTest_SetSlope(30.0f, 0.0f, 1.0f);
    pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    startZ = pPlayer->pos.z;
    for ( int i = 0; i < 40; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -0.2f * cos30, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.015f, -0.1f, pPlayer->pos.z - startZ);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, FreeSidewaysStepsRepeatOnSlope)
{
    const float cos30 = 0.8660254f;
    sithModernStepTest_ResetWorld(10.0f);
    sithModernStepTest_SetSlope(30.0f, 1.0f, 0.0f);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);

    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(pPlayer->thingInfo.actorInfo.bForceMovePlay);

    for ( int step = 1; step < 5; ++step )
    {
        for ( int i = 0; i < 21; ++i )
        {
            sithModernControls_Update(pPlayer, 0.02f);
        }

        sithModernStepTest_MoveOnSlope(-1.0f, 0.0f, SITHMODERNREPEAT_TEST_SIDESTEP_DISTANCE);
        pPlayer->thingInfo.actorInfo.bForceMovePlay = 0;
        pPlayer->moveStatus = SITHPLAYERMOVE_STILL;
        sithModernControls_Update(pPlayer, 0.01f);

        TEST_ASSERT_TRUE(pPlayer->thingInfo.actorInfo.bForceMovePlay);
        TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STRAFING_LEFT, pPlayer->moveStatus);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f,
        -4.0f * SITHMODERNREPEAT_TEST_SIDESTEP_DISTANCE * cos30, pPlayer->pos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.02f, -4.0f * SITHMODERNREPEAT_TEST_SIDESTEP_DISTANCE * 0.5f,
        pPlayer->pos.z - 0.09f);
}

TEST(sithModernQuickStepRepeat, TimedStepCoveringSixtyPercentRepeats)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();
    sithModernControls_Update(pPlayer, 0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    for ( int i = 0; i < 20; ++i )
    {
        sithModernControls_Update(pPlayer, 0.02f);
        sithPlayerActions_UpdateTimedStep(pPlayer, 0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepFinishing());

    // The timed step's 0.1 ground travel covered only 0.06, still above half.
    pPlayer->pos.y = 0.06f;
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, FiveRepeatsInARowOnFlatAndSlope)
{
    const float cos30 = 0.8660254f;

    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();
    for ( int i = 0; i < 120; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.6f, pPlayer->pos.y);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    sithModernQuickStepRepeat_Release();
    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.02f);

    sithModernStepTest_ResetWorld(10.0f);
    sithModernStepTest_SetSlope(30.0f, 0.0f, 1.0f);
    pPlayer = sithModernQuickStepRepeat_HoldForward();
    float startZ = pPlayer->pos.z;
    for ( int i = 0; i < 120; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.6f * cos30, pPlayer->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.3f, pPlayer->pos.z - startZ);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, JumpStateEndsTheRepeat)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 5; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    pPlayer->moveStatus = SITHPLAYERMOVE_JUMPFWD;
    sithModernControls_Update(pPlayer, 0.02f);
    sithPlayerActions_UpdateTimedStep(pPlayer, 0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());

    pPlayer->moveStatus = SITHPLAYERMOVE_STILL;
    float landedY = pPlayer->pos.y;
    for ( int i = 0; i < 40; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, landedY, pPlayer->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
}


TEST(sithModernQuickStepRepeat, LeftRightHoldRepeatsTheOriginalSidestep)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);

    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(pPlayer->thingInfo.actorInfo.bForceMovePlay);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STRAFING_LEFT, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    // Five repeats of the measured 0.0465-unit original sidestep.
    for ( int repeat = 0; repeat < 5; ++repeat )
    {
        for ( int i = 0; i < 21; ++i )
        {
            sithModernControls_Update(pPlayer, 0.02f);
        }

        pPlayer->pos.x -= SITHMODERNREPEAT_TEST_SIDESTEP_DISTANCE;
        pPlayer->thingInfo.actorInfo.bForceMovePlay = 0;
        pPlayer->moveStatus = SITHPLAYERMOVE_STILL;
        sithModernControls_Update(pPlayer, 0.01f);
        TEST_ASSERT_TRUE(pPlayer->thingInfo.actorInfo.bForceMovePlay);
        TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STRAFING_LEFT, pPlayer->moveStatus);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f,
        -5.0f * SITHMODERNREPEAT_TEST_SIDESTEP_DISTANCE, pPlayer->pos.x);

    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 0);
    pPlayer->thingInfo.actorInfo.bForceMovePlay = 0;
    pPlayer->moveStatus = SITHPLAYERMOVE_STILL;
    sithModernControls_Update(pPlayer, 0.01f);
}

TEST(sithModernQuickStepRepeat, SidestepAtWallDistanceDoesNotRepeat)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNREPEAT_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_LMENU, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);

    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(pPlayer->thingInfo.actorInfo.bForceMovePlay);
    for ( int i = 0; i < 21; ++i )
    {
        sithModernControls_Update(pPlayer, 0.02f);
    }

    // A step of 0.005 (wall) stays blocked and does not start another one.
    pPlayer->pos.x -= 0.005f;
    pPlayer->thingInfo.actorInfo.bForceMovePlay = 0;
    pPlayer->moveStatus = SITHPLAYERMOVE_STILL;
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(pPlayer->thingInfo.actorInfo.bForceMovePlay);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pPlayer->moveStatus);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(pPlayer->thingInfo.actorInfo.bForceMovePlay);
}

TEST(sithModernQuickStepRepeat, CutsceneEndsTheRepeat)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();
    for ( int i = 0; i < 5; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    sithPlayerControls_g_bCutsceneMode = 1;
    sithModernControls_Update(pPlayer, 0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    sithPlayerControls_g_bCutsceneMode = 0;

    float cutsceneY = pPlayer->pos.y;
    for ( int i = 0; i < 30; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.001f, cutsceneY, pPlayer->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());

    // Releasing and pushing again after the cutscene takes a fresh step.
    sithModernQuickStepRepeat_Release();
    sithModernStepTest_Frame(0.02f);
    pPlayer = sithModernQuickStepRepeat_HoldForward();
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, HeldQuickStepKeepsWholeStepsWithLongAnimation)
{
    sithModernStepTest_ResetWorld(10.0f);
    sithModernStepTest_SetStepTime(1.1f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    // At 1.0 s the first 1.1 s step is still running; no second step has started at 0.4 s.
    for ( int i = 0; i < 50; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.006f, 0.1f * (1.0f / 1.1f), pPlayer->pos.y);
    TEST_ASSERT_LESS_THAN_FLOAT(0.1f, pPlayer->pos.y);

    // The next whole step starts only after the first ended.
    int extraFrames = 0;
    while ( pPlayer->pos.y <= 0.1005f && extraFrames < 20 )
    {
        sithModernStepTest_Frame(0.02f);
        ++extraFrames;
    }
    TEST_ASSERT_GREATER_OR_EQUAL_INT(5, extraFrames);
    TEST_ASSERT_LESS_OR_EQUAL_INT(7, extraFrames);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
}

TEST(sithModernQuickStepRepeat, SaveAndLevelChangeClearTheState)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();

    for ( int i = 0; i < 25; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    sithPlayerActions_StopTimedStep(NULL);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    sithModernQuickStepRepeat_Release();
    sithModernStepTest_Frame(0.02f);

    // A fresh push after the save takes one step again.
    sithModernStepTest_ResetWorld(10.0f);
    pPlayer = sithModernQuickStepRepeat_HoldForward();
    sithModernStepTest_Frame(0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    sithModernQuickStepRepeat_Release();
    sithModernQuickStepRepeat_RunUntilInactive(pPlayer, 0.02f);
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pPlayer->pos.y);

    // A level reset clears a held repeat too.
    sithModernStepTest_ResetWorld(10.0f);
    pPlayer = sithModernQuickStepRepeat_HoldForward();
    for ( int i = 0; i < 25; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    sithPlayerControls_Reset();
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    sithModernQuickStepRepeat_Release();
}
#else
TEST(sithModernQuickStepRepeat, RepeatIsOffInNonQolBuild)
{
    sithModernStepTest_ResetWorld(10.0f);
    SithThing* pPlayer = sithModernQuickStepRepeat_HoldForward();
    for ( int i = 0; i < 30; ++i )
    {
        sithModernStepTest_Frame(0.02f);
    }
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    (void)pPlayer;
}
#endif

TEST_GROUP_RUNNER(sithModernQuickStepRepeat)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernQuickStepRepeat, TapTakesOnePreciseStepAndStops);
    RUN_TEST_CASE(sithModernQuickStepRepeat, HeldPushRepeatsAtTheHoldTimes);
    RUN_TEST_CASE(sithModernQuickStepRepeat, ReleaseDuringStepTwoFinishesItAndStops);
    RUN_TEST_CASE(sithModernQuickStepRepeat, ReleaseAt039NeverStartsASecondStep);
    RUN_TEST_CASE(sithModernQuickStepRepeat, ChangingDirectionWhileHeldStepsTheNewWay);
    RUN_TEST_CASE(sithModernQuickStepRepeat, ModifierReleasedFirstStopsTheRepeat);
    RUN_TEST_CASE(sithModernQuickStepRepeat, HeldStickRepeatsWithoutLock);
    RUN_TEST_CASE(sithModernQuickStepRepeat, HeldKeysRepeatWithTargetLock);
    RUN_TEST_CASE(sithModernQuickStepRepeat, BlockedAtALedgeDoesNotRetryOrClimbDown);
    RUN_TEST_CASE(sithModernQuickStepRepeat, BlockedAtAWallDoesNotRetryEveryFrame);
    RUN_TEST_CASE(sithModernQuickStepRepeat, PauseEndsTheRepeat);
    RUN_TEST_CASE(sithModernQuickStepRepeat, WeaponInHandStillRepeats);
    RUN_TEST_CASE(sithModernQuickStepRepeat, JumpStateEndsTheRepeat);
    RUN_TEST_CASE(sithModernQuickStepRepeat, FreeForwardAndBackStepsRepeatOnSlope);
    RUN_TEST_CASE(sithModernQuickStepRepeat, FreeSidewaysStepsRepeatOnSlope);
    RUN_TEST_CASE(sithModernQuickStepRepeat, TimedStepCoveringSixtyPercentRepeats);
    RUN_TEST_CASE(sithModernQuickStepRepeat, FiveRepeatsInARowOnFlatAndSlope);
    RUN_TEST_CASE(sithModernQuickStepRepeat, LeftRightHoldRepeatsTheOriginalSidestep);
    RUN_TEST_CASE(sithModernQuickStepRepeat, SidestepAtWallDistanceDoesNotRepeat);
    RUN_TEST_CASE(sithModernQuickStepRepeat, CutsceneEndsTheRepeat);
    RUN_TEST_CASE(sithModernQuickStepRepeat, HeldQuickStepKeepsWholeStepsWithLongAnimation);
    RUN_TEST_CASE(sithModernQuickStepRepeat, SaveAndLevelChangeClearTheState);
#else
    RUN_TEST_CASE(sithModernQuickStepRepeat, RepeatIsOffInNonQolBuild);
#endif
}
