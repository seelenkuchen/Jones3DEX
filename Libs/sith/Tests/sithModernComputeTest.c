// Added: the Modern movement's pure computation (ADR-0029): keys, heading, swim direction, quick-step
// direction and the locked movement.
#include <unity_fixture.h>

#include <math.h>

#include <sith/Gameplay/sithModernControls.h>

#include "sithModernControlsTestSupport.h"

TEST_GROUP(sithModernCompute);

static SithModernOutput sithModernComputeTest_Compute(float x, float y, float cameraYaw,
    float playerYaw, SithModernControlMode mode, bool bRunKey)
{
    SithModernInput in = { 0 };
    in.x          = x;
    in.y          = y;
    in.cameraYaw  = cameraYaw;
    in.playerYaw  = playerYaw;
    in.mode       = mode;
    in.bRunKey    = bRunKey;

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    return out;
}

static SithModernOutput sithModernComputeTest_ComputeLock(float x, float y, float cameraYaw,
    float playerYaw, bool bHasTarget, float targetYaw)
{
    SithModernInput in = { 0 };
    in.x             = x;
    in.y             = y;
    in.cameraYaw     = cameraYaw;
    in.playerYaw     = playerYaw;
    in.mode          = SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
    in.bLocked       = true;
    in.bHasLockTarget = bHasTarget;
    in.lockTargetYaw = targetYaw;

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    return out;
}

static SithModernOutput sithModernComputeTest_ComputeQuickStep(float x, float y,
    float cameraYaw, float playerYaw, bool bAllowed)
{
    SithModernInput in = { 0 };
    in.x                = x;
    in.y                = y;
    in.cameraYaw        = cameraYaw;
    in.playerYaw        = playerYaw;
    in.mode             = SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
    in.bQuickStepHeld   = true;
    in.bQuickStepAllowed = bAllowed;

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    return out;
}

static SithModernOutput sithModernComputeTest_ComputeQuickStepLocked(float x, float y)
{
    SithModernInput in = { 0 };
    in.x                 = x;
    in.y                 = y;
    in.mode              = SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
    in.bLocked           = true;
    in.bHasLockTarget    = true;
    in.lockTargetYaw     = 0.0f;
    in.bQuickStepHeld    = true;
    in.bQuickStepAllowed = true;

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    return out;
}

static SithModernOutput sithModernComputeTest_ComputeSwim(float x, float y, float cameraYaw, float cameraPitch)
{
    SithModernInput in = { 0 };
    in.x           = x;
    in.y           = y;
    in.cameraYaw   = cameraYaw;
    in.cameraPitch = cameraPitch;
    in.mode        = SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM;

    SithModernOutput out;
    sithModernControls_Compute(&in, &out);
    return out;
}

TEST_SETUP(sithModernCompute)
{
    sithModernControlsTest_Startup();
}

TEST_TEAR_DOWN(sithModernCompute)
{
    sithModernControlsTest_Shutdown();
}

TEST(sithModernCompute, ComputeCameraBehindPressingUpMovesForward)
{
    SithModernOutput out = sithModernComputeTest_Compute(0.0f, 1.0f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, out.forward.amount);
    TEST_ASSERT_FALSE(out.back.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_TRUE(out.run.bPressed);
}

TEST(sithModernCompute, ComputePressingBackFacesBackAndMovesForward)
{
    SithModernOutput out = sithModernComputeTest_Compute(0.0f, -1.0f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, out.forward.amount);
    TEST_ASSERT_FALSE(out.back.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 180.0f, fabsf(out.targetYaw));
}

TEST(sithModernCompute, ComputePressingRightFacesRightAndMovesForward)
{
    SithModernOutput out = sithModernComputeTest_Compute(1.0f, 0.0f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -90.0f, out.targetYaw);

    // Facing +X, the same stick input now points along Indy's facing.
    out = sithModernComputeTest_Compute(1.0f, 0.0f, 0.0f, -90.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -90.0f, out.targetYaw);
}

TEST(sithModernCompute, ComputeCameraYawRotatesWorldDirection)
{
    SithModernOutput out = sithModernComputeTest_Compute(0.0f, 1.0f, 90.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    // A camera yawed 90 degrees makes stick up point to world -X, which is Indy's left.
    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, out.targetYaw);

    out = sithModernComputeTest_Compute(0.0f, 1.0f, 90.0f, 90.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, out.targetYaw);
}

TEST(sithModernCompute, ComputeUsesHeadingForAnyStickAngle)
{
    // A target 30 degrees to the left still moves forward and faces that heading.
    SithModernOutput out = sithModernComputeTest_Compute(-0.5f, 0.8660254f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, out.targetYaw);
    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);

    // A target 10 degrees to the right keeps the same rule.
    out = sithModernComputeTest_Compute(0.1736482f, 0.9848078f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -10.0f, out.targetYaw);
    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
}

TEST(sithModernCompute, ComputeWalkAndRunFromMagnitude)
{
    SithModernOutput out = sithModernComputeTest_Compute(0.0f, 0.5f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, out.forward.amount);
    TEST_ASSERT_FALSE(out.run.bPressed);

    out = sithModernComputeTest_Compute(0.0f, 1.0f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_CAMERA_RELATIVE, false);

    TEST_ASSERT_TRUE(out.run.bPressed);
}

TEST(sithModernCompute, ComputeSwimUsesCameraPitchAndSwimForward)
{
    // The camera looks 30 degrees down, so stick up dives 30 degrees, not straight ahead.
    SithModernOutput out = sithModernComputeTest_ComputeSwim(0.0f, 1.0f, 0.0f, -30.0f);

    TEST_ASSERT_TRUE(out.swimForward.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, out.swimForward.amount);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 0.0f, out.targetYaw);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, -30.0f, out.targetPitch);
    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.back.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_FALSE(out.run.bPressed);

    // Stick right stays horizontal: it uses the camera's right vector and no pitch.
    out = sithModernComputeTest_ComputeSwim(1.0f, 0.0f, 0.0f, -30.0f);
    TEST_ASSERT_TRUE(out.swimForward.bPressed);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, -90.0f, out.targetYaw);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 0.0f, out.targetPitch);

    // The camera yaw rotates the whole direction; camera pitch -30 still dives 30.
    out = sithModernComputeTest_ComputeSwim(0.0f, 1.0f, 90.0f, -30.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 90.0f, out.targetYaw);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, -30.0f, out.targetPitch);
}

TEST(sithModernCompute, ComputeSwimClampsPitchToTheSwimLimit)
{
    SithModernOutput out = sithModernComputeTest_ComputeSwim(0.0f, 1.0f, 0.0f, -89.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, -75.0f, out.targetPitch);
    TEST_ASSERT_TRUE(out.swimForward.bPressed);

    out = sithModernComputeTest_ComputeSwim(0.0f, 1.0f, 0.0f, 89.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 75.0f, out.targetPitch);
}

TEST(sithModernCompute, ComputeSwimNeutralSetsNothing)
{
    SithModernOutput out = sithModernComputeTest_ComputeSwim(0.0f, 0.0f, 0.0f, -30.0f);

    TEST_ASSERT_FALSE(out.swimForward.bPressed);
    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.back.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_FALSE(out.run.bPressed);
    TEST_ASSERT_FALSE(out.bTurnTowardTarget);
}

TEST(sithModernCompute, ComputeRelativeModeMapsAxesLikeClassic)
{
    SithModernOutput out = sithModernComputeTest_Compute(0.5f, 0.8f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_RELATIVE, false);

    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(0.8f, out.forward.amount);
    TEST_ASSERT_TRUE(out.turnRight.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, out.turnRight.amount);
    TEST_ASSERT_FALSE(out.back.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);

    out = sithModernComputeTest_Compute(-0.5f, -0.8f, 0.0f, 0.0f,
        SITHMODERNCONTROL_MODE_RELATIVE, false);

    TEST_ASSERT_TRUE(out.back.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(0.8f, out.back.amount);
    TEST_ASSERT_TRUE(out.turnLeft.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, out.turnLeft.amount);
    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
}

TEST(sithModernCompute, ComputeNoneSetsNothing)
{
    SithModernOutput out = sithModernComputeTest_Compute(1.0f, 1.0f, 45.0f, 30.0f,
        SITHMODERNCONTROL_MODE_NONE, true);

    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.back.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_FALSE(out.run.bPressed);
}

TEST(sithModernCompute, ComputeQuickStepMapsFourDirections)
{
    SithModernOutput out = sithModernComputeTest_ComputeQuickStep(0.0f, 1.0f, 0.0f, 0.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_FORWARD, out.quickStep);
    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.run.bPressed);

    out = sithModernComputeTest_ComputeQuickStep(0.0f, -1.0f, 0.0f, 0.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_BACK, out.quickStep);
    TEST_ASSERT_FALSE(out.back.bPressed);

    out = sithModernComputeTest_ComputeQuickStep(-1.0f, 0.0f, 0.0f, 0.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_LEFT, out.quickStep);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);

    out = sithModernComputeTest_ComputeQuickStep(1.0f, 0.0f, 0.0f, 0.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_RIGHT, out.quickStep);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
}

TEST(sithModernCompute, ComputeQuickStepRotatesWithTheCamera)
{
    // A camera turned 90 degrees makes stick up Indy's left, and stick right his forward.
    SithModernOutput out = sithModernComputeTest_ComputeQuickStep(0.0f, 1.0f, 90.0f, 0.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_LEFT, out.quickStep);

    out = sithModernComputeTest_ComputeQuickStep(1.0f, 0.0f, 90.0f, 0.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_FORWARD, out.quickStep);

    // Yaw grows to the left, so at -90 Indy faces the camera's right. Away from the camera is then
    // on his left hand.
    out = sithModernComputeTest_ComputeQuickStep(0.0f, 1.0f, 0.0f, -90.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_LEFT, out.quickStep);
}

TEST(sithModernCompute, ComputeQuickStepNeedsThresholdAndTheEdge)
{
    SithModernOutput out = sithModernComputeTest_ComputeQuickStep(0.4f, 0.0f, 0.0f, 0.0f, true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_NONE, out.quickStep);

    // Another step waits until the press edge re-arms.
    out = sithModernComputeTest_ComputeQuickStep(1.0f, 0.0f, 0.0f, 0.0f, false);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_NONE, out.quickStep);
}

TEST(sithModernCompute, ComputeQuickStepLockedUsesIndysFacing)
{
    SithModernOutput out = sithModernComputeTest_ComputeQuickStepLocked(0.0f, 1.0f);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_FORWARD, out.quickStep);

    out = sithModernComputeTest_ComputeQuickStepLocked(1.0f, 0.0f);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_RIGHT, out.quickStep);

    out = sithModernComputeTest_ComputeQuickStepLocked(0.0f, -1.0f);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEP_BACK, out.quickStep);
    TEST_ASSERT_FALSE(out.back.bPressed);
}

TEST(sithModernCompute, ComputeLockedBackWalksBack)
{
    SithModernOutput out = sithModernComputeTest_ComputeLock(0.0f, -1.0f, 0.0f, 0.0f, true, 0.0f);

    TEST_ASSERT_TRUE(out.back.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, out.back.amount);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);

    // Any held backward stick walks back; there is no back hop.
    out = sithModernComputeTest_ComputeLock(0.0f, -0.4f, 0.0f, 0.0f, true, 0.0f);
    TEST_ASSERT_TRUE(out.back.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(0.4f, out.back.amount);
}

TEST(sithModernCompute, ComputeLockFacesTargetWithoutTurnKeys)
{
    SithModernOutput out = sithModernComputeTest_ComputeLock(0.0f, 0.0f, 0.0f, 0.0f, true, 30.0f);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, out.targetYaw);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.back.bPressed);

    out = sithModernComputeTest_ComputeLock(0.0f, 0.0f, 0.0f, 0.0f, true, -30.0f);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -30.0f, out.targetYaw);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);

    out = sithModernComputeTest_ComputeLock(0.0f, 0.0f, 0.0f, 0.0f, true, 2.0f);
    TEST_ASSERT_TRUE(out.bTurnTowardTarget);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.0f, out.targetYaw);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
}

TEST(sithModernCompute, ComputeLockHoldsSidestepKeys)
{
    // A clear backward stick walks back instead of hopping.
    SithModernOutput out = sithModernComputeTest_ComputeLock(0.0f, -1.0f, 0.0f, 0.0f, true, 0.0f);
    TEST_ASSERT_TRUE(out.back.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, out.back.amount);
    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.strafeLeft.bPressed);
    TEST_ASSERT_FALSE(out.strafeRight.bPressed);

    out = sithModernComputeTest_ComputeLock(1.0f, 0.0f, 0.0f, 0.0f, true, 0.0f);
    TEST_ASSERT_TRUE(out.strafeRight.bPressed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, out.strafeRight.amount);
    TEST_ASSERT_FALSE(out.strafeLeft.bPressed);
    TEST_ASSERT_FALSE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);

    out = sithModernComputeTest_ComputeLock(-1.0f, 0.0f, 0.0f, 0.0f, true, 0.0f);
    TEST_ASSERT_TRUE(out.strafeLeft.bPressed);

    // A small diagonal that is not sideways still walks back.
    out = sithModernComputeTest_ComputeLock(0.2f, -0.4f, 0.0f, 0.0f, true, 0.0f);
    TEST_ASSERT_FALSE(out.strafeLeft.bPressed);
    TEST_ASSERT_FALSE(out.strafeRight.bPressed);
    TEST_ASSERT_TRUE(out.back.bPressed);
}

TEST(sithModernCompute, ComputeLockWithoutTargetUsesIndyFacing)
{
    SithModernOutput out = sithModernComputeTest_ComputeLock(0.0f, 1.0f, 90.0f, 0.0f, false, 0.0f);
    TEST_ASSERT_TRUE(out.forward.bPressed);
    TEST_ASSERT_FALSE(out.strafeLeft.bPressed);
    TEST_ASSERT_FALSE(out.strafeRight.bPressed);
    TEST_ASSERT_FALSE(out.turnLeft.bPressed);
    TEST_ASSERT_FALSE(out.turnRight.bPressed);
    TEST_ASSERT_FALSE(out.bTurnTowardTarget);
}

TEST_GROUP_RUNNER(sithModernCompute)
{
    RUN_TEST_CASE(sithModernCompute, ComputeCameraBehindPressingUpMovesForward);
    RUN_TEST_CASE(sithModernCompute, ComputePressingBackFacesBackAndMovesForward);
    RUN_TEST_CASE(sithModernCompute, ComputePressingRightFacesRightAndMovesForward);
    RUN_TEST_CASE(sithModernCompute, ComputeCameraYawRotatesWorldDirection);
    RUN_TEST_CASE(sithModernCompute, ComputeUsesHeadingForAnyStickAngle);
    RUN_TEST_CASE(sithModernCompute, ComputeWalkAndRunFromMagnitude);
    RUN_TEST_CASE(sithModernCompute, ComputeSwimUsesCameraPitchAndSwimForward);
    RUN_TEST_CASE(sithModernCompute, ComputeSwimClampsPitchToTheSwimLimit);
    RUN_TEST_CASE(sithModernCompute, ComputeSwimNeutralSetsNothing);
    RUN_TEST_CASE(sithModernCompute, ComputeRelativeModeMapsAxesLikeClassic);
    RUN_TEST_CASE(sithModernCompute, ComputeNoneSetsNothing);
    RUN_TEST_CASE(sithModernCompute, ComputeQuickStepRotatesWithTheCamera);
    RUN_TEST_CASE(sithModernCompute, ComputeQuickStepNeedsThresholdAndTheEdge);
    RUN_TEST_CASE(sithModernCompute, ComputeQuickStepLockedUsesIndysFacing);
    RUN_TEST_CASE(sithModernCompute, ComputeLockFacesTargetWithoutTurnKeys);
    RUN_TEST_CASE(sithModernCompute, ComputeLockHoldsSidestepKeys);
    RUN_TEST_CASE(sithModernCompute, ComputeLockedBackWalksBack);
    RUN_TEST_CASE(sithModernCompute, ComputeLockWithoutTargetUsesIndyFacing);
}
