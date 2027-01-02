// Added: the Modern target lock (ADR-0029): picking a target, the lock key on foot and in vehicles,
// and the locked sidestep and backpedal.
#include <unity_fixture.h>

#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>
#include <std/Null/stdControlNull.h>

#include <rdroid/Math/rdVector.h>

#include "sithModernControlsTestSupport.h"

TEST_GROUP(sithModernLock);

// Added: a sight test that models a wall which the camera can see past but Indy cannot: only an
// eye behind Indy (negative Y) has line of sight.
static bool J3DAPI sithModernLockTest_SightFromBehindOnly(SithSector* pEyeSector, const rdVector3* pEyePos, const rdVector3* pTargetPos)
{
    (void)pEyeSector;
    (void)pTargetPos;
    return pEyePos->y < 0.0f;
}

static bool J3DAPI sithModernLockTest_SightBlocked(SithSector* pEyeSector, const rdVector3* pEyePos, const rdVector3* pTargetPos)
{
    (void)pEyeSector;
    (void)pEyePos;
    (void)pTargetPos;
    return false;
}

TEST_SETUP(sithModernLock)
{
    sithModernControlsTest_Startup();
}

TEST_TEAR_DOWN(sithModernLock)
{
    sithModernControlsTest_Shutdown();
}

TEST(sithModernLock, SelectLockTargetUsesTheCameraEyeForSight)
{
    SithThing selector;
    memset(&selector, 0, sizeof(selector));
    selector.type = SITH_THING_ACTOR;

    SithThing candidate;
    memset(&candidate, 0, sizeof(candidate));
    candidate.type  = SITH_THING_ACTOR;
    candidate.pos.y = 2.0f;

    SithThing* aCandidates[] = { &candidate };
    SithSector eyeSector;
    memset(&eyeSector, 0, sizeof(eyeSector));

    // Indy is at the origin. The fake sight only sees targets from an eye behind him, so this is
    // the "hidden from Indy, visible from the camera" case.
    rdVector3 cameraEye = { 0.0f, -2.0f, 0.0f };
    rdVector3 indyEye   = { 0.0f, 0.0f, 0.0f };

    TEST_ASSERT_EQUAL_PTR(&candidate, sithPlayerControls_SelectLockTargetEx(&selector, 0.0f,
        &eyeSector, &cameraEye, sithModernLockTest_SightFromBehindOnly,
        aCandidates, STD_ARRAYLEN(aCandidates)));

    TEST_ASSERT_NULL(sithPlayerControls_SelectLockTargetEx(&selector, 0.0f,
        &eyeSector, &indyEye, sithModernLockTest_SightFromBehindOnly,
        aCandidates, STD_ARRAYLEN(aCandidates)));
}

TEST(sithModernLock, SelectLockTargetRejectsHiddenFromCamera)
{
    SithThing selector;
    memset(&selector, 0, sizeof(selector));
    selector.type = SITH_THING_ACTOR;

    SithThing candidate;
    memset(&candidate, 0, sizeof(candidate));
    candidate.type  = SITH_THING_ACTOR;
    candidate.pos.y = 2.0f;

    SithThing* aCandidates[] = { &candidate };
    SithSector eyeSector;
    memset(&eyeSector, 0, sizeof(eyeSector));
    rdVector3 cameraEye = { 0.0f, -2.0f, 0.0f };

    TEST_ASSERT_NULL(sithPlayerControls_SelectLockTargetEx(&selector, 0.0f,
        &eyeSector, &cameraEye, sithModernLockTest_SightBlocked,
        aCandidates, STD_ARRAYLEN(aCandidates)));
}

TEST(sithModernLock, SelectLockTargetKeepsRangeFromIndy)
{
    SithThing selector;
    memset(&selector, 0, sizeof(selector));
    selector.type = SITH_THING_ACTOR;

    SithThing candidate;
    memset(&candidate, 0, sizeof(candidate));
    candidate.type  = SITH_THING_ACTOR;
    candidate.pos.y = 9.0f;

    SithThing* aCandidates[] = { &candidate };
    SithSector eyeSector;
    memset(&eyeSector, 0, sizeof(eyeSector));

    // The camera is far behind; the range is still measured from Indy, so 9 m is in range.
    rdVector3 cameraEye = { 0.0f, -100.0f, 0.0f };
    TEST_ASSERT_EQUAL_PTR(&candidate, sithPlayerControls_SelectLockTargetEx(&selector, 0.0f,
        &eyeSector, &cameraEye, sithModernLockTest_SightFromBehindOnly,
        aCandidates, STD_ARRAYLEN(aCandidates)));

    candidate.pos.y = 11.0f;
    TEST_ASSERT_NULL(sithPlayerControls_SelectLockTargetEx(&selector, 0.0f,
        &eyeSector, &cameraEye, sithModernLockTest_SightFromBehindOnly,
        aCandidates, STD_ARRAYLEN(aCandidates)));
}

TEST(sithModernLock, SelectLockTargetPrefersTheCameraDirection)
{
    SithThing selector;
    memset(&selector, 0, sizeof(selector));
    selector.type = SITH_THING_ACTOR;
    // Indy faces away from the camera's forward direction (+Y).
    selector.orient.lvec.y = -1.0f;
    selector.orient.uvec.z = 1.0f;
    selector.orient.rvec.x = 1.0f;

    // 60 degrees off the camera, 1 m away.
    SithThing offCamera60;
    memset(&offCamera60, 0, sizeof(offCamera60));
    offCamera60.type = SITH_THING_ACTOR;
    offCamera60.pos.x = -0.8660254f;
    offCamera60.pos.y = 0.5f;

    // 10 degrees off the camera and 2 m away, behind Indy's facing.
    SithThing camera10;
    memset(&camera10, 0, sizeof(camera10));
    camera10.type = SITH_THING_ACTOR;
    camera10.pos.x = 0.3472964f;
    camera10.pos.y = 1.9696155f;

    // 20 degrees off the camera but much closer: the smaller angle still wins.
    SithThing camera20Near;
    memset(&camera20Near, 0, sizeof(camera20Near));
    camera20Near.type = SITH_THING_ACTOR;
    camera20Near.pos.x = 0.1710101f;
    camera20Near.pos.y = 0.4698463f;

    SithThing dead;
    memset(&dead, 0, sizeof(dead));
    dead.type  = SITH_THING_ACTOR;
    dead.pos.y = 0.4f;
    dead.flags = SITH_TF_DYING;

    SithThing notAnActor;
    memset(&notAnActor, 0, sizeof(notAnActor));
    notAnActor.type  = SITH_THING_FREE;
    notAnActor.pos.y = 0.2f;

    SithThing* aCandidates[] = { &offCamera60, &camera20Near, &dead, &notAnActor, &camera10 };
    TEST_ASSERT_EQUAL_PTR(&camera10, sithPlayerControls_SelectLockTarget(&selector, 0.0f,
        aCandidates, STD_ARRAYLEN(aCandidates)));

    // A hostile outside the 35 degree cone is never chosen.
    TEST_ASSERT_NULL(sithPlayerControls_SelectLockTarget(&selector, 0.0f,
        &aCandidates[0], 1));
}

TEST(sithModernLock, SelectLockTargetRejectsOutsideCone)
{
    SithThing selector;
    memset(&selector, 0, sizeof(selector));
    selector.type = SITH_THING_ACTOR;

    SithThing outside;
    memset(&outside, 0, sizeof(outside));
    outside.type = SITH_THING_ACTOR;
    outside.pos.x = -0.6427876f; // 40 degrees left of the camera
    outside.pos.y = 0.7660444f;

    TEST_ASSERT_NULL(sithPlayerControls_SelectLockTarget(&selector, 0.0f, (SithThing*[]){ &outside }, 1));
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernLock, UpdateLockedBackStartsContinuousBackpedal)
{
    sithControl_SetModernControlStyle(true);

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());

    // A held backward stick while locked starts the continuous backpedal, not the back hop.
    sithModernControlsTest_ReadKey(STDKEY_DOWN, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, sithModernControlsTest_player.moveStatus);
    TEST_ASSERT_EQUAL_INT(SITH_ATTACH_SURFACE, sithModernControlsTest_player.attach.flags);
    TEST_ASSERT_TRUE(rdVector_IsZero3(&sithModernControlsTest_player.moveInfo.physics.velocity));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));

    // Releasing the stick stops it at once and returns to standing.
    sithModernControlsTest_ReadKey(STDKEY_DOWN, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, sithModernControlsTest_player.moveStatus);

    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
}

TEST(sithModernLock, UpdateLockedSidewaysHoldsSidestepKey)
{
    size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0);
    size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(0);

    sithControl_SetModernControlStyle(true);

    stdControl_RegisterAxis(axisX, -32768, 32767, 0.0f);
    stdControl_RegisterAxis(axisY, -32768, 32767, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis(axisX));
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis(axisY));
    stdControl_SetAxisState(axisX, 0);
    stdControl_SetAxisState(axisY, 0);

    // A held lock with no target still owns the camera-relative movement.
    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());

    // Stick right holds the original sidestep key for as long as it stays right.
    stdControl_SetAxisState(axisX, 32767);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));

    // The Modern layer adds no lateral thrust of its own.
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sithModernControlsTest_player.moveInfo.physics.thrust.x);

    // The other side follows the same rule.
    stdControl_SetAxisState(axisX, -32767);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));

    stdControl_SetAxisState(axisX, 0);
    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
}

TEST(sithModernLock, UpdateQuickStepRuleIsOffWhileLocked)
{
    sithControl_SetModernControlStyle(true);

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());

    // While locked the physical sidestep key keeps its original hold behavior.
    sithModernControlsTest_ReadKey(STDKEY_Q, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithControl_ReadControls();
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    // Releasing the lock puts the quick-step press-edge rule back.
    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_FALSE(sithModernControls_IsLockActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithModernControlsTest_ReadKey(STDKEY_Q, 0);
}

TEST(sithModernLock, LockedSidestepPlaysAtDoubleSpeed)
{
    sithControl_SetModernControlStyle(true);
    sithModernControls_ResetLock();

    // Unlocked quick-step and any non-local thing keep the original rate.
    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sithPlayerActions_GetSidestepPlaybackSpeed(&sithModernControlsTest_player));

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());
    TEST_ASSERT_EQUAL_FLOAT(2.0f,
        sithPlayerActions_GetSidestepPlaybackSpeed(&sithModernControlsTest_player));

    SithThing other = sithModernControlsTest_player;
    other.type = SITH_THING_ACTOR;
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sithPlayerActions_GetSidestepPlaybackSpeed(&other));

    // Releasing the lock restores the original step speed.
    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_FALSE(sithModernControls_IsLockActive());
    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sithPlayerActions_GetSidestepPlaybackSpeed(&sithModernControlsTest_player));

    // Classic never speeds the step up.
    sithControl_SetModernControlStyle(false);
    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sithPlayerActions_GetSidestepPlaybackSpeed(&sithModernControlsTest_player));
    sithModernControlsTest_ReadKey(STDKEY_F, 0);
}

TEST(sithModernLock, UpdateSnapsCameraOnceWhenLockHasNoTarget)
{
    sithControl_SetModernControlStyle(true);
    sithModernCamera_ResetGlobals();
    sithModernCamera_SetYawPitch(90.0f, 0.0f);

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_NULL(sithModernControls_GetLockedTarget());
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());

    // The press starts the snap; finishing it centers the camera behind Indy.
    sithModernCamera_Advance(0.0f, 0.0f, 0.0f, 0.0f, 0.3f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, sithModernCamera_GetYaw());

    // Holding the lock does not snap again.
    sithModernCamera_SetYawPitch(45.0f, 0.0f);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    sithModernCamera_Advance(0.0f, 0.0f, 0.0f, 0.0f, 0.3f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.0f, sithModernCamera_GetYaw());

    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_FALSE(sithModernControls_IsLockActive());
}

TEST(sithModernLock, UpdateIgnoresTargetLockWhenClassic)
{
    sithControl_SetModernControlStyle(false);
    sithModernCamera_ResetGlobals();
    sithModernCamera_SetYawPitch(90.0f, 0.0f);

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    sithModernCamera_Advance(0.0f, 0.0f, 0.0f, 0.0f, 0.3f);

    TEST_ASSERT_NULL(sithModernControls_GetLockedTarget());
    TEST_ASSERT_FALSE(sithModernControls_IsLockActive());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, sithModernCamera_GetYaw());

    sithModernControlsTest_ReadKey(STDKEY_F, 0);
}

// Added: owner report: in Jeep Trek the Modern gamepad's boost (LT) did nothing, because LT was
// rebound to target lock and the jeep boost reads ACT1. While a vehicle is boarded LT must boost,
// and the lock stays off so no target is picked and the camera is not snapped.
TEST(sithModernLock, UpdateModernVehicleTriggerBoostsWithoutLocking)
{
    sithControl_SetModernControlStyle(true);
    sithPlayerControls_SetVehicleBoardedThing(&sithModernControlsTest_player);

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_FALSE(sithModernControls_IsLockActive());
    TEST_ASSERT_NULL(sithModernControls_GetLockedTarget());

    // An airborne jeep reports the NONE status; the boost key must still be set that frame.
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_FALLING;
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_FALSE(sithModernControls_IsLockActive());
    TEST_ASSERT_NULL(sithModernControls_GetLockedTarget());

    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_STILL;
    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithPlayerControls_SetVehicleBoardedThing(NULL);
}

// Added: with LT released the jeep boost is not pressed, and the real ACT1 bindings stay alone.
TEST(sithModernLock, UpdateModernVehicleReleasedTriggerDoesNotBoost)
{
    sithControl_SetModernControlStyle(true);
    sithPlayerControls_SetVehicleBoardedThing(&sithModernControlsTest_player);

    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));
    TEST_ASSERT_FALSE(sithModernControls_IsLockActive());

    sithPlayerControls_SetVehicleBoardedThing(NULL);
}

// Added: on foot the Modern gamepad's LT stays target lock and never presses the Run function.
TEST(sithModernLock, UpdateModernOnFootTriggerStaysTargetLock)
{
    sithControl_SetModernControlStyle(true);
    sithPlayerControls_SetVehicleBoardedThing(NULL);

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
}

// Added: the Classic gamepad style keeps LT as a real key, so a boarded vehicle gets no boost.
TEST(sithModernLock, UpdateClassicVehicleTriggerDoesNotBoost)
{
    sithControl_SetModernControlStyle(true);
    sithControl_SetModernGamepadStyle(false);
    sithPlayerControls_SetVehicleBoardedThing(&sithModernControlsTest_player);

    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_ACT1, NULL));

    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithPlayerControls_SetVehicleBoardedThing(NULL);
}
#endif

TEST_GROUP_RUNNER(sithModernLock)
{
    RUN_TEST_CASE(sithModernLock, SelectLockTargetPrefersTheCameraDirection);
    RUN_TEST_CASE(sithModernLock, SelectLockTargetRejectsOutsideCone);
    RUN_TEST_CASE(sithModernLock, SelectLockTargetUsesTheCameraEyeForSight);
    RUN_TEST_CASE(sithModernLock, SelectLockTargetRejectsHiddenFromCamera);
    RUN_TEST_CASE(sithModernLock, SelectLockTargetKeepsRangeFromIndy);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernLock, UpdateLockedSidewaysHoldsSidestepKey);
    RUN_TEST_CASE(sithModernLock, UpdateQuickStepRuleIsOffWhileLocked);
    RUN_TEST_CASE(sithModernLock, LockedSidestepPlaysAtDoubleSpeed);
    RUN_TEST_CASE(sithModernLock, UpdateSnapsCameraOnceWhenLockHasNoTarget);
    RUN_TEST_CASE(sithModernLock, UpdateIgnoresTargetLockWhenClassic);
    RUN_TEST_CASE(sithModernLock, UpdateModernVehicleTriggerBoostsWithoutLocking);
    RUN_TEST_CASE(sithModernLock, UpdateModernVehicleReleasedTriggerDoesNotBoost);
    RUN_TEST_CASE(sithModernLock, UpdateModernOnFootTriggerStaysTargetLock);
    RUN_TEST_CASE(sithModernLock, UpdateClassicVehicleTriggerDoesNotBoost);
    RUN_TEST_CASE(sithModernLock, UpdateLockedBackStartsContinuousBackpedal);
#endif
}
