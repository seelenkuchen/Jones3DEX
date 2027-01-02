// Added: the Modern movement's move-status classifier (ADR-0029).
#include <unity_fixture.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerControls.h>

#include <std/General/stdUtil.h>

#include "sithModernControlsTestSupport.h"

TEST_GROUP(sithModernMode);

static SithModernControlMode sithModernModeTest_ModeForStatus(SithThingMoveStatus moveStatus)
{
    sithModernControlsTest_player.moveStatus  = moveStatus;
    sithModernControlsTest_player.attach.flags = SITH_ATTACH_SURFACE;
    return sithModernControls_GetMode(&sithModernControlsTest_player);
}

TEST_SETUP(sithModernMode)
{
    sithModernControlsTest_Startup();
}

TEST_TEAR_DOWN(sithModernMode)
{
    sithModernControlsTest_Shutdown();
}

TEST(sithModernMode, ClassifierKeepsOriginalCameraStatesRelative)
{
    static const SithThingMoveStatus aRelative[] =
    {
        SITHPLAYERMOVE_HANGING,

        SITHPLAYERMOVE_CLIMBIDLE,
        SITHPLAYERMOVE_MOUNTING_WALL,
        SITHPLAYERMOVE_CLIMBING_UP,
        SITHPLAYERMOVE_CLIMBING_DOWN,
        SITHPLAYERMOVE_CLIMBING_LEFT,
        SITHPLAYERMOVE_CLIMBING_RIGHT,
        SITHPLAYERMOVE_PULLINGUP,
        SITHPLAYERMOVE_PULLINGUP_1M,
        SITHPLAYERMOVE_CLIMB_DOWN_TO_MOUNT,
        SITHPLAYERMOVE_CLIMB_TO_HANG,

        SITHPLAYERMOVE_PUSHING,
        SITHPLAYERMOVE_PULLING,
        SITHPLAYERMOVE_PUSHPULL_READY,

        SITHPLAYERMOVE_WHIPSWINGING,
        SITHPLAYERMOVE_WHIPCLIMBIDLE,
        SITHPLAYERMOVE_WHIPCLIMB_START,
        SITHPLAYERMOVE_WHIP_UNK2,

        SITHPLAYERMOVE_JEWELFLYING,
        SITHPLAYERMOVE_JEWELFLYING_UNKN1,
        SITHPLAYERMOVE_JEWELFLYING_UNKN2,

        SITHPLAYERMOVE_JEEP_IMPACT,
        SITHPLAYERMOVE_MINECAR_IDLE,
        SITHPLAYERMOVE_MINECAR_BOARDING,
        SITHPLAYERMOVE_MINECAR_UNBOARDING_LEFT,
        SITHPLAYERMOVE_MINECAR_UNBOARDING_RIGHT,
        SITHPLAYERMOVE_MINECAR_DUCKING,
        SITHPLAYERMOVE_MINECAR_DUCKED,
        SITHPLAYERMOVE_MINECAR_GETTING_UP,
        SITHPLAYERMOVE_JEEP_IDLE,
        SITHPLAYERMOVE_JEEP_BOARDING,
        SITHPLAYERMOVE_JEEP_UNBOARDING,
        SITHPLAYERMOVE_RAFT_IDLE,
        SITHPLAYERMOVE_RAFT_PADDLE_FORWARD_LEFT,
        SITHPLAYERMOVE_RAFT_PADDLE_FORWARD_RIGHT,
        SITHPLAYERMOVE_RAFT_TURN_LEFT,
        SITHPLAYERMOVE_RAFT_TURN_RIGHT,
        SITHPLAYERMOVE_RAFT_PADDLE_BACK_LEFT,
        SITHPLAYERMOVE_RAFT_PADDLE_BACK_RIGHT,
        SITHPLAYERMOVE_RAFT_STARTPADDLE_LEFT,
        SITHPLAYERMOVE_RAFT_ENDPADDLE_LEFT,
        SITHPLAYERMOVE_RAFT_ENDPADDLE_RIGHT,
        SITHPLAYERMOVE_RAFT_STARTPADDLE_RIGHT,
        SITHPLAYERMOVE_RAFT_PADDLERIGHT_STARTPADDLE_LEFT,
        SITHPLAYERMOVE_RAFT_PADDLELEFT_STARTPADDLE_RIGHT,
        SITHPLAYERMOVE_RAFT_DOCKING,
        SITHPLAYERMOVE_RAFT_BOARDING,
        SITHPLAYERMOVE_RAFT_UNBOARDING_LEFT,
        SITHPLAYERMOVE_RAFT_UNBOARDING_RIGHT,
        SITHPLAYERMOVE_RAFT_UNBOARD_START,

        SITHPLAYERMOVE_SLIDING,
        SITHPLAYERMOVE_SLIDEDOWNFORWARD,
        SITHPLAYERMOVE_SLIDEDOWNBACK,
    };

    for ( size_t i = 0; i < STD_ARRAYLEN(aRelative); ++i )
    {
        TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_RELATIVE,
            sithModernModeTest_ModeForStatus(aRelative[i]));
    }

    // A boarded vehicle keeps the original camera and stick-relative movement in every status.
    sithModernControlsTest_player.moveStatus  = SITHPLAYERMOVE_STILL;
    sithModernControlsTest_player.attach.flags = SITH_ATTACH_SURFACE;
    sithPlayerControls_SetVehicleBoardedThing(&sithModernControlsTest_player);
    TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_RELATIVE,
        sithModernControls_GetMode(&sithModernControlsTest_player));
    sithPlayerControls_SetVehicleBoardedThing(NULL);
}

TEST(sithModernMode, ClassifierLeavesJumpAndForcedStatesToRealKeys)
{
    static const SithThingMoveStatus aNone[] =
    {
        SITHPLAYERMOVE_JUMPFWD,
        SITHPLAYERMOVE_JUMPUP,
        SITHPLAYERMOVE_JUMP_READY,
        SITHPLAYERMOVE_JUMPROLLFWD,
        SITHPLAYERMOVE_JUMPROLLBACK,
        SITHPLAYERMOVE_JUMPLEFT,
        SITHPLAYERMOVE_JUMPRIGHT,
        SITHPLAYERMOVE_JUMPBACK,
        SITHPLAYERMOVE_LEAPFWD,
        SITHPLAYERMOVE_FALLING,
        SITHPLAYERMOVE_LAND,
        SITHPLAYERMOVE_KNOCKEDOUT,
    };

    for ( size_t i = 0; i < STD_ARRAYLEN(aNone); ++i )
    {
        TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_NONE,
            sithModernModeTest_ModeForStatus(aNone[i]));
    }

    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_STILL;
    sithModernControlsTest_player.attach.flags = SITH_ATTACH_SURFACE;
    sithModernControlsTest_player.thingInfo.actorInfo.bForceMovePlay = 1;
    TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_NONE,
        sithModernControls_GetMode(&sithModernControlsTest_player));
    sithModernControlsTest_player.thingInfo.actorInfo.bForceMovePlay = 0;
}

TEST(sithModernMode, ClassifierMakesTransitionsAndUnknownsCameraRelative)
{
    static const SithThingMoveStatus aCameraRelative[] =
    {
        SITHPLAYERMOVE_STILL,
        SITHPLAYERMOVE_WALKING,
        SITHPLAYERMOVE_RUNNING,
        SITHPLAYERMOVE_CRAWLIDLE,

        SITHPLAYERMOVE_UNKNOWN_4,
        SITHPLAYERMOVE_UNKNOWN_5,
        SITHPLAYERMOVE_UNKNOWN_21,
        SITHPLAYERMOVE_UNKNOWN_46,
        SITHPLAYERMOVE_UNKNOWN_60,
        SITHPLAYERMOVE_UNKNOWN_63,
        SITHPLAYERMOVE_UNKNOWN_78,
        SITHPLAYERMOVE_UNKNOWN_80,
        SITHPLAYERMOVE_UNKNOWN_81,
        SITHPLAYERMOVE_UNKNOWN_82,
        SITHPLAYERMOVE_UNKNOWN_83,
        SITHPLAYERMOVE_UNKNOWN_84,
        SITHPLAYERMOVE_UNKNOWN_86,

        SITHPLAYERMOVE_ROLLING_LEFT,
        SITHPLAYERMOVE_ROLLING_RIGHT,
        SITHPLAYERMOVE_STRAFING_LEFT,
        SITHPLAYERMOVE_STRAFING_RIGHT,
        SITHPLAYERMOVE_ACTIVATING,
        SITHPLAYERMOVE_STAND_TO_CRAWL,
        SITHPLAYERMOVE_CRAWL_TO_STAND,

        SITHPLAYERMOVE_TURNING_LEFT,
        SITHPLAYERMOVE_TURNING_RIGHT,
        SITHPLAYERMOVE_WALK2STAND,
        SITHPLAYERMOVE_STAND2WALK,
        SITHPLAYERMOVE_STAND2RUN,

        SITHPLAYERMOVE_TURNING_LEFT_45_DEGREES,
        SITHPLAYERMOVE_TURNING_RIGHT_45_DEGREES,
        SITHPLAYERMOVE_TURNING_LEFT_90_DEGREES,
        SITHPLAYERMOVE_TURNING_RIGHT_90_DEGREES,
        SITHPLAYERMOVE_TURNING_LEFT_135_DEGREES,
        SITHPLAYERMOVE_TURNING_RIGHT_135_DEGREES,
        SITHPLAYERMOVE_TURNING_180_DEGREES,
        SITHPLAYERMOVE_RUNOVER,
    };

    for ( size_t i = 0; i < STD_ARRAYLEN(aCameraRelative); ++i )
    {
        TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_CAMERA_RELATIVE,
            sithModernModeTest_ModeForStatus(aCameraRelative[i]));
    }
}

TEST(sithModernMode, ClassifierUsesWaterAndFloorFallback)
{
    sithModernControlsTest_player.moveStatus  = SITHPLAYERMOVE_UNKNOWN_46;
    sithModernControlsTest_player.attach.flags = 0;
    sithModernControlsTest_player.pInSector    = &sithModernControlsTest_sector;

    sithModernControlsTest_sector.flags = SITH_SECTOR_UNDERWATER;
    TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM,
        sithModernControls_GetMode(&sithModernControlsTest_player));

    sithModernControlsTest_sector.flags = SITH_SECTOR_AETHERIUM;
    TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM,
        sithModernControls_GetMode(&sithModernControlsTest_player));

    // Airborne and not swimming keeps the real keys.
    sithModernControlsTest_sector.flags = 0;
    TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_NONE,
        sithModernControls_GetMode(&sithModernControlsTest_player));
}

TEST(sithModernMode, ClassifierKeepsSurfaceSwimmingCameraRelative)
{
    sithModernControlsTest_player.moveStatus  = SITHPLAYERMOVE_SWIMIDLE;
    sithModernControlsTest_player.attach.flags = 0;
    sithModernControlsTest_player.pInSector    = &sithModernControlsTest_sector;
    sithModernControlsTest_player.moveInfo.physics.flags = SITH_PF_ONWATERSURFACE;

    sithModernControlsTest_sector.flags = SITH_SECTOR_UNDERWATER;
    TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_CAMERA_RELATIVE,
        sithModernControls_GetMode(&sithModernControlsTest_player));

    // Below the surface the same state becomes 3D camera-relative.
    sithModernControlsTest_player.moveInfo.physics.flags = 0;
    TEST_ASSERT_EQUAL_INT(SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM,
        sithModernControls_GetMode(&sithModernControlsTest_player));
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernMode, ModernMoveTransitionSkipOnlyForCameraRelativeStates)
{
    sithControl_SetModernControlStyle(true);

    sithModernControlsTest_player.moveStatus  = SITHPLAYERMOVE_STILL;
    sithModernControlsTest_player.attach.flags = SITH_ATTACH_SURFACE;
    TEST_ASSERT_TRUE(sithModernControls_IsCameraRelative(&sithModernControlsTest_player));

    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_WALKING;
    TEST_ASSERT_TRUE(sithModernControls_IsCameraRelative(&sithModernControlsTest_player));

    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_RUNNING;
    TEST_ASSERT_TRUE(sithModernControls_IsCameraRelative(&sithModernControlsTest_player));

    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_JUMPFWD;
    TEST_ASSERT_FALSE(sithModernControls_IsCameraRelative(&sithModernControlsTest_player));

    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_PUSHING;
    TEST_ASSERT_FALSE(sithModernControls_IsCameraRelative(&sithModernControlsTest_player));

    // Classic always goes through the original transitions.
    sithControl_SetModernControlStyle(false);
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_STILL;
    TEST_ASSERT_FALSE(sithModernControls_IsCameraRelative(&sithModernControlsTest_player));
}
#endif

TEST_GROUP_RUNNER(sithModernMode)
{
    RUN_TEST_CASE(sithModernMode, ClassifierKeepsOriginalCameraStatesRelative);
    RUN_TEST_CASE(sithModernMode, ClassifierLeavesJumpAndForcedStatesToRealKeys);
    RUN_TEST_CASE(sithModernMode, ClassifierMakesTransitionsAndUnknownsCameraRelative);
    RUN_TEST_CASE(sithModernMode, ClassifierUsesWaterAndFloorFallback);
    RUN_TEST_CASE(sithModernMode, ClassifierKeepsSurfaceSwimmingCameraRelative);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernMode, ModernMoveTransitionSkipOnlyForCameraRelativeStates);
#endif
}
