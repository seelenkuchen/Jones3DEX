// Added: the Modern keyboard slow-walk steps in the movement update (ADR-0029, amendment
// 2026-12-27).
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithModernSlowWalk.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>

#include <std/General/stdKeys.h>
#include <std/General/stdMath.h>
#include <std/General/stdUtil.h>

#include "sithModernKeyboardTestSupport.h"

TEST_GROUP(sithModernSlowWalkUpdate);

#define SITHMODERNSLOWWALK_TEST_OPTION_OFF 0x04
#define SITHMODERNSLOWWALK_TEST_OPTION_ON  0x06

static void sithModernSlowWalkUpdate_FaceBackwards(SithThing* pPlayer)
{
    pPlayer->orient.lvec = (rdVector3){ 0.0f, -1.0f, 0.0f };
    pPlayer->orient.rvec = (rdVector3){ -1.0f, 0.0f, 0.0f };
    pPlayer->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
}

static void sithModernSlowWalkUpdate_RunFrames(SithThing* pPlayer, int frames, float secDeltaTime)
{
    for ( int i = 0; i < frames; ++i )
    {
        sithModernControls_Update(pPlayer, secDeltaTime);
        sithPlayerActions_UpdateTimedStep(pPlayer, secDeltaTime);
    }
}

static void sithModernSlowWalkUpdate_StartBackWalk(SithThing* pPlayer)
{
    sithModernSlowWalkUpdate_FaceBackwards(pPlayer);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    for ( int i = 0; i < 60 && !sithPlayerActions_IsBackpedalActive(); ++i )
    {
        sithModernControls_Update(pPlayer, 0.02f);
        sithPlayerActions_UpdateTimedStep(pPlayer, 0.02f);
    }
}

TEST_SETUP(sithModernSlowWalkUpdate)
{
    sithModernKeyboardTest_Startup();
    sithModernCamera_ResetGlobals();
}

TEST_TEAR_DOWN(sithModernSlowWalkUpdate)
{
    sithModernKeyboardTest_ResetStick();
    sithModernKeyboardTest_Shutdown();
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernSlowWalkUpdate, SidewaysFacesCameraAndHoldsSidestepAtNormalRate)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;
    sithModernSlowWalkUpdate_FaceBackwards(pPlayer);

    // A and Shift resolve to walking: face the camera and hold the original left sidestep.
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sithPlayerActions_GetSidestepPlaybackSpeed(pPlayer));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.25f, sithPlayerActions_GetTimedStepSpeed(pPlayer));

    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_D, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());

    sithModernKeyboardTest_ReadKey(STDKEY_D, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}

TEST(sithModernSlowWalkUpdate, ForwardPartKeepsTheCameraRelativeWalk)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;

    // A W tap is one quick-step first; held past the step it goes over into the slow walk.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));

    sithModernSlowWalkUpdate_RunFrames(pPlayer, 21, 0.02f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_FLOAT(0.5f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());

    // W+A still walks and turns toward the diagonal heading while walking.
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);
    sithModernSlowWalkUpdate_RunFrames(pPlayer, 1, 0.1f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FLOAT_WITHIN(0.2f, 45.0f, sithModernKeyboardTest_GetPlayerYaw());

    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}

TEST(sithModernSlowWalkUpdate, BackFacesCameraAndStartsWalkBackAtWalkSpeed)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;
    sithModernSlowWalkUpdate_FaceBackwards(pPlayer);

    // S is a backward tap step first; held past the step it goes over into the backward walk.
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);

    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(1, pPlayer->thingInfo.actorInfo.bControlsDisabled);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sithPlayerActions_GetSidestepPlaybackSpeed(pPlayer));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.25f, sithPlayerActions_GetTimedStepSpeed(pPlayer));
    TEST_ASSERT_TRUE(rdVector_IsZero3(&pPlayer->moveInfo.physics.velocity));

    sithModernSlowWalkUpdate_RunFrames(pPlayer, 21, 0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));

    // S with either sideways key is still a backward walk.
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernControls_Update(pPlayer, 0.01f);
    sithModernSlowWalkUpdate_FaceBackwards(pPlayer);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    sithModernSlowWalkUpdate_RunFrames(pPlayer, 21, 0.02f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());

    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}

TEST(sithModernSlowWalkUpdate, BackStopsAtOnceOnReleaseShiftAndSidewaysChange)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;

    // Release stops the continuous backward walk at once.
    sithModernSlowWalkUpdate_StartBackWalk(pPlayer);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());

    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pPlayer->moveStatus);
    TEST_ASSERT_EQUAL_INT(0, pPlayer->thingInfo.actorInfo.bControlsDisabled);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));

    // Releasing Shift while S stays down turns him around and runs in the same frame.
    sithModernSlowWalkUpdate_StartBackWalk(pPlayer);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());

    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 180.0f, fabsf(sithModernKeyboardTest_GetPlayerYaw()));

    // Changing to a sideways direction ends the backward walk and sidesteps in the same frame.
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
    sithModernSlowWalkUpdate_StartBackWalk(pPlayer);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());

    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_D, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());

    sithModernKeyboardTest_ReadKey(STDKEY_D, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}

TEST(sithModernSlowWalkUpdate, OpposingForwardKeyStopsBackAtOnce)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;
    sithModernSlowWalkUpdate_StartBackWalk(pPlayer);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());

    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));

    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}

TEST(sithModernSlowWalkUpdate, OptionOffAppliesStepsOnlyWhenNotRunning)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_OFF;

    // With the option off, S without Shift is the keyboard's normal walking pace.
    sithModernSlowWalkUpdate_FaceBackwards(pPlayer);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));

    // With Shift held the keys run, so the backward step rule stays off.
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 180.0f, fabsf(sithModernKeyboardTest_GetPlayerYaw()));

    // With the option on, S alone runs and S with Shift walks back.
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());

    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 180.0f, fabsf(sithModernKeyboardTest_GetPlayerYaw()));

    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernKeyboardTest_GetPlayerYaw());

    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}

TEST(sithModernSlowWalkUpdate, StickClassicAndCrawlDoNotUseSlowWalkSteps)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;

    // A small stick push walks camera-relative; its direction is not the keys' direction.
    sithModernKeyboardTest_SetStick(0.0f, 0.35f);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 180.0f, fabsf(sithModernKeyboardTest_GetPlayerYaw()));
    sithModernKeyboardTest_ResetStick();

    // Classic keyboard style keeps the pre-option translation for the same keys.
    sithModernKeyboardTest_ResetWorld();
    pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(false);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;
    sithModernSlowWalkUpdate_FaceBackwards(pPlayer);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 180.0f, fabsf(sithModernKeyboardTest_GetPlayerYaw()));
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);

    // Crawling is grounded and camera-relative but keeps its own crawl move.
    sithModernKeyboardTest_ResetWorld();
    pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;
    pPlayer->moveStatus = SITHPLAYERMOVE_CRAWLIDLE;
    sithModernKeyboardTest_ReadKey(STDKEY_A, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    sithModernKeyboardTest_ReadKey(STDKEY_A, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}
#else
TEST(sithModernSlowWalkUpdate, SlowWalkStepsAreOffInNonQolBuild)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = SITHMODERNSLOWWALK_TEST_OPTION_ON;
    sithModernSlowWalkUpdate_FaceBackwards(pPlayer);

    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithModernKeyboardTest_ReadKey(STDKEY_LSHIFT, 0);
    sithModernControls_Update(pPlayer, 0.01f);
}
#endif

TEST_GROUP_RUNNER(sithModernSlowWalkUpdate)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernSlowWalkUpdate, SidewaysFacesCameraAndHoldsSidestepAtNormalRate);
    RUN_TEST_CASE(sithModernSlowWalkUpdate, ForwardPartKeepsTheCameraRelativeWalk);
    RUN_TEST_CASE(sithModernSlowWalkUpdate, BackFacesCameraAndStartsWalkBackAtWalkSpeed);
    RUN_TEST_CASE(sithModernSlowWalkUpdate, BackStopsAtOnceOnReleaseShiftAndSidewaysChange);
    RUN_TEST_CASE(sithModernSlowWalkUpdate, OpposingForwardKeyStopsBackAtOnce);
    RUN_TEST_CASE(sithModernSlowWalkUpdate, OptionOffAppliesStepsOnlyWhenNotRunning);
    RUN_TEST_CASE(sithModernSlowWalkUpdate, StickClassicAndCrawlDoNotUseSlowWalkSteps);
#else
    RUN_TEST_CASE(sithModernSlowWalkUpdate, SlowWalkStepsAreOffInNonQolBuild);
#endif
}
