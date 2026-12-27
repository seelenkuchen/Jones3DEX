// Added: the Default to Run bit does not change the gamepad's climb rate on a wall (ADR-0029,
// amendment 2026-12-27).
#include <unity_fixture.h>

#include <string.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>

#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include "sithModernKeyboardTestSupport.h"

TEST_GROUP(sithModernClimbRun);

static rdPuppet sithModernClimbRunTest_puppet;
static rdThing sithModernClimbRunTest_rdThing;
static rdModel3 sithModernClimbRunTest_model;
static SithPuppetState sithModernClimbRunTest_puppetState;
static SithPuppetClass sithModernClimbRunTest_puppetClass;
static rdKeyframe sithModernClimbRunTest_climbKf;

static void sithModernClimbRunTest_SetupPlayer(SithThing* pPlayer)
{
    memset(&sithModernClimbRunTest_puppet, 0, sizeof(sithModernClimbRunTest_puppet));
    memset(&sithModernClimbRunTest_rdThing, 0, sizeof(sithModernClimbRunTest_rdThing));
    memset(&sithModernClimbRunTest_model, 0, sizeof(sithModernClimbRunTest_model));
    memset(&sithModernClimbRunTest_puppetState, 0, sizeof(sithModernClimbRunTest_puppetState));
    memset(&sithModernClimbRunTest_puppetClass, 0, sizeof(sithModernClimbRunTest_puppetClass));
    memset(&sithModernClimbRunTest_climbKf, 0, sizeof(sithModernClimbRunTest_climbKf));

    sithModernClimbRunTest_puppetClass.aModes[0][SITHPUPPETSUBMODE_CLIMBWALLUP].pKeyframe = &sithModernClimbRunTest_climbKf;
    sithModernClimbRunTest_rdThing.data.pModel3 = &sithModernClimbRunTest_model;
    sithModernClimbRunTest_rdThing.pThing = pPlayer;
    sithModernClimbRunTest_puppet.pThing = &sithModernClimbRunTest_rdThing;
    sithModernClimbRunTest_puppet.aTracks[0].pKFTrack = &sithModernClimbRunTest_climbKf;

    pPlayer->pPuppetClass = &sithModernClimbRunTest_puppetClass;
    pPlayer->pPuppetState = &sithModernClimbRunTest_puppetState;
    pPlayer->renderData.pPuppet = &sithModernClimbRunTest_puppet;
    pPlayer->moveStatus = SITHPLAYERMOVE_CLIMBING_UP;
    pPlayer->thingInfo.actorInfo.bControlsDisabled = 1;
}

TEST_SETUP(sithModernClimbRun)
{
    sithModernKeyboardTest_Startup();
}

TEST_TEAR_DOWN(sithModernClimbRun)
{
    sithModernKeyboardTest_ResetStick();
    sithModernKeyboardTest_Shutdown();
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernClimbRun, SmallStickPushClimbsNormallyFullPushFastWithRunBitOn)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithModernClimbRunTest_SetupPlayer(pPlayer);
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = 0x06;

    // A small stick push walks, so ACT1 reads held and the climb stays at normal speed.
    sithModernKeyboardTest_SetStick(0.0f, -0.35f);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    sithPlayerControls_ProcessClimbMoveForTest(pPlayer, 0.01f);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, sithModernClimbRunTest_puppet.aTracks[0].playbackSpeed);

    // A full push runs, so ACT1 reads released and the climb plays fast.
    sithModernKeyboardTest_SetStick(0.0f, -1.0f);
    sithModernControls_Update(pPlayer, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    sithPlayerControls_ProcessClimbMoveForTest(pPlayer, 0.01f);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.6f, sithModernClimbRunTest_puppet.aTracks[0].playbackSpeed);
}
#else
TEST(sithModernClimbRun, ClimbSpeedIsNotChangedInNonQolBuild)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithModernClimbRunTest_SetupPlayer(pPlayer);
    sithModernClimbRunTest_puppet.aTracks[0].playbackSpeed = 0.5f;
    sithControl_SetModernKeyboardStyle(true);
    sithControl_g_controlOptions = 0x06;

    sithModernKeyboardTest_SetStick(0.0f, -1.0f);
    sithModernControls_Update(pPlayer, 0.01f);
    sithPlayerControls_ProcessClimbMoveForTest(pPlayer, 0.01f);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f, sithModernClimbRunTest_puppet.aTracks[0].playbackSpeed);
}
#endif

TEST_GROUP_RUNNER(sithModernClimbRun)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernClimbRun, SmallStickPushClimbsNormallyFullPushFastWithRunBitOn);
#else
    RUN_TEST_CASE(sithModernClimbRun, ClimbSpeedIsNotChangedInNonQolBuild);
#endif
}
