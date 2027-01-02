// Added: the Modern control style's camera-relative move translation (ADR-0029). The Update cases
// drive the virtual key layer with a stubbed camera and player.
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdMemory.h>
#include <std/Null/stdControlNull.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include "sithModernControlsTestSupport.h"

TEST_GROUP(sithModernControls);

TEST_SETUP(sithModernControls)
{
    sithModernControlsTest_Startup();
}

TEST_TEAR_DOWN(sithModernControls)
{
    sithModernControlsTest_Shutdown();
}

TEST(sithModernControls, LockedSidestepDropsFinishedStepForChaining)
{
    SithThing thing;
    memset(&thing, 0, sizeof(thing));
    memset(&sithModernControlsTest_puppetState, 0, sizeof(sithModernControlsTest_puppetState));

    rdPuppet puppet;
    memset(&puppet, 0, sizeof(puppet));

    SithPuppetTrack* pTrack = (SithPuppetTrack*)STDMALLOC(sizeof(*pTrack));
    TEST_ASSERT_NOT_NULL(pTrack);
    memset(pTrack, 0, sizeof(*pTrack));
    pTrack->trackNum = 3;
    pTrack->submode  = SITHPUPPETSUBMODE_STRAFELEFT;

    sithModernControlsTest_puppetState.pFirstTrack = pTrack;
    thing.pPuppetState        = &sithModernControlsTest_puppetState;
    thing.renderData.pPuppet  = &puppet;

    // The rdPuppet track is still playing, so the step must not be dropped.
    puppet.aTracks[3].pKFTrack = (rdKeyframe*)pTrack;
    puppet.aTracks[3].status   = RDPUPPET_TRACK_PLAYING;
    sithPuppet_DropFinishedMode(&thing, SITHPUPPETSUBMODE_STRAFELEFT);
    TEST_ASSERT_EQUAL_PTR(pTrack, sithModernControlsTest_puppetState.pFirstTrack);

    // Once the rdPuppet track finished, dropping it lets the held key start the next step at
    // once instead of waiting for the next puppet update.
    puppet.aTracks[3].pKFTrack = NULL;
    puppet.aTracks[3].status   = 0;
    sithPuppet_DropFinishedMode(&thing, SITHPUPPETSUBMODE_STRAFELEFT);
    TEST_ASSERT_NULL(sithModernControlsTest_puppetState.pFirstTrack);
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernControls, UpdateKeyboardModernTurnsASideStepIntoCameraRelativeMove)
{
    int pressed = -1;

    sithControl_SetModernKeyboardStyle(true);
    sithControl_SetModernGamepadStyle(false);
    // Running keeps the pre-slow-walk camera-relative translation for a lateral key.
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControlsTest_ReadKey(STDKEY_A, 1);

    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    // A is lateral movement into the Modern layer and never reaches the original sidestep.
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_LEFT, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));

    sithModernControlsTest_ReadKey(STDKEY_A, 0);
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 0);
}

TEST(sithModernControls, UpdateKeyboardClassicKeepsTheTranslatorButNotAD)
{
    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(true);
    TEST_ASSERT_TRUE(sithControl_IsModernMovementEnabled());

    // The keys the translator read before the option existed still move Indy camera-relative.
    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_FLOAT(0.5f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    sithModernControlsTest_ReadKey(STDKEY_UP, 0);

    // A is not one of those keys, so the Classic sidestep stays the real key.
    sithModernControlsTest_ReadKey(STDKEY_A, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_LEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));

    sithModernControlsTest_ReadKey(STDKEY_A, 0);
}

TEST(sithModernControls, UpdateAppliesOverridesWhenModern)
{
    int pressed = -1;

    sithControl_SetModernControlStyle(true);
    sithModernControlsTest_ReadKey(STDKEY_UP, 1);

    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);
    TEST_ASSERT_EQUAL_FLOAT(0.5f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));

    // A real BACK press while running becomes a forward move toward the camera and never a
    // backpedal (walking down uses the slow-walk back step).
    sithModernControlsTest_ReadKey(STDKEY_UP, 0);
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControlsTest_ReadKey(STDKEY_DOWN, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));

    sithModernControlsTest_ReadKey(STDKEY_DOWN, 0);
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 0);
}

TEST(sithModernControls, UpdateSwimUsesCameraPitchAndSwimForward)
{
    sithControl_SetModernControlStyle(true);
    sithModernCamera_ResetGlobals();
    sithModernCamera_SetYawPitch(0.0f, -30.0f);
    sithModernControlsTest_camera.type = SITHCAMERA_EXTERNAL;
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_SWIMIDLE;

    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    for ( int i = 0; i < 200; ++i )
    {
        sithModernControls_Update(&sithModernControlsTest_player, 0.02f);
    }

    // The original forward/turn keys are suppressed and the JUMP override swims.
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));

    // Stick up with the camera looking 30 degrees down settles at that dive, without overshoot.
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, sithModernControlsTest_PlayerYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.1f, -30.0f, sithModernControlsTest_PlayerPitch());
    TEST_ASSERT_TRUE(sithModernControlsTest_PlayerPitch() >= -30.0f - 0.1f);

    sithModernControlsTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithModernControls, UpdateSwimRespectsTheOriginalPitchClamp)
{
    sithControl_SetModernControlStyle(true);

    // The original camera (not the free one) looks 80 degrees down; the swim limit keeps Indy
    // from following it past 75.
    rdVector3 cameraPYR = { -80.0f, 0.0f, 0.0f };
    sithModernControlsTest_camera.type = SITHCAMERA_INTERNAL;
    rdMatrix_BuildRotate34(&sithModernControlsTest_camera.orient, &cameraPYR);
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_SWIMIDLE;

    sithModernControlsTest_ReadKey(STDKEY_UP, 1);

    float lowestPitch = 0.0f;
    for ( int i = 0; i < 200; ++i )
    {
        sithModernControls_Update(&sithModernControlsTest_player, 0.02f);
        float pitch = sithModernControlsTest_PlayerPitch();
        if ( pitch < lowestPitch )
        {
            lowestPitch = pitch;
        }
    }

    TEST_ASSERT_TRUE(lowestPitch >= -75.0f - 0.01f);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, -75.0f, sithModernControlsTest_PlayerPitch());

    sithModernControlsTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithModernControls, UpdateSwimNeutralLeavesRealKeys)
{
    sithControl_SetModernControlStyle(true);
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_SWIMIDLE;

    // With no movement input the real JUMP and RUN keys reach the original swim code unchanged.
    sithModernControlsTest_ReadKey(STDKEY_X, 1);
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sithModernControlsTest_PlayerPitch());

    sithModernControlsTest_ReadKey(STDKEY_X, 0);
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 0);
}

TEST(sithModernControls, UpdateSurfaceSwimKeepsJumpForTheLedgeGrab)
{
    sithControl_SetModernControlStyle(true);
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_SWIMIDLE;
    sithModernControlsTest_player.moveInfo.physics.flags = SITH_PF_ONWATERSURFACE;

    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));

    sithModernControlsTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithModernControls, UpdateSwimLeavesClassicUnchanged)
{
    int pressed = -1;

    sithControl_SetModernControlStyle(false);
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_SWIMIDLE;

    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.05f);

    // Classic keeps the real forward key and never presses JUMP or turns Indy itself.
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sithModernControlsTest_PlayerPitch());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernControlsTest_PlayerYaw());

    sithModernControlsTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithModernControls, UpdateStartSnapsFacingAtOnce)
{
    int pressed = -1;

    sithControl_SetModernControlStyle(true);
    // Running down keeps the camera-relative turn; walking down is the slow-walk back step.
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 1);
    sithModernControlsTest_ReadKey(STDKEY_DOWN, 1);

    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));

    // From standing the 180-degree change snaps in this one update.
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 180.0f, fabsf(sithModernControlsTest_PlayerYaw()));

    sithModernControlsTest_ReadKey(STDKEY_DOWN, 0);
    sithModernControlsTest_ReadKey(STDKEY_LSHIFT, 0);
}

// Added: the inventory and the pause menu pause the game; the Modern layer then neither turns Indy
// nor produces movement keys, as the original player controls stop on the pause.
TEST(sithModernControls, UpdateDoesNothingWhileThePauseHolds)
{
    sithControl_SetModernControlStyle(true);
    sithModernControlsTest_ReadKey(STDKEY_DOWN, 1);

    sithTime_Pause();
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    sithTime_Resume();

    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, fabsf(sithModernControlsTest_PlayerYaw()));

    sithModernControlsTest_ReadKey(STDKEY_DOWN, 0);
}

TEST(sithModernControls, UpdateRotatesSmallChangesAt1080)
{
    size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0);
    size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(0);

    sithControl_SetModernControlStyle(true);
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_RUNNING;

    stdControl_RegisterAxis(axisX, -32768, 32767, 0.0f);
    stdControl_RegisterAxis(axisY, -32768, 32767, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis(axisX));
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis(axisY));

    // A full stick 60 degrees to the left. Y is down positive, so forward is -Y.
    stdControl_SetAxisState(axisX, (int)(-0.8660254f * 32767.0f));
    stdControl_SetAxisState(axisY, (int)(-0.5f * 32767.0f));

    sithModernControls_Update(&sithModernControlsTest_player, 0.05f);

    // 0.05 s at 1080 deg/s covers 54 of the 60 degrees; standing alone snaps.
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 54.0f, sithModernControlsTest_PlayerYaw());

    stdControl_SetAxisState(axisX, 0);
    stdControl_SetAxisState(axisY, 0);
}

TEST(sithModernControls, UpdateLeavesRealKeysWhenClassic)
{
    int pressed = -1;

    sithControl_SetModernControlStyle(false);
    sithModernControlsTest_ReadKey(STDKEY_UP, 1);

    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);

    // Without a Modern override the key binding contributes no axis value.
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));

    sithModernControlsTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithModernControls, UpdateQuickStepCountsOnlyThePressEdge)
{
    int pressed = -1;

    sithControl_SetModernControlStyle(true);
    sithModernControlsTest_ReadKey(STDKEY_Q, 1);

    // The press edge reaches the original sidestep code once.
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);

    // A held key is suppressed on the next frame, so the step does not repeat.
    sithControl_ReadControls();
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    // Releasing and pressing again is a new edge.
    sithModernControlsTest_ReadKey(STDKEY_Q, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    sithModernControlsTest_ReadKey(STDKEY_Q, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);
    sithModernControlsTest_ReadKey(STDKEY_Q, 0);

    // The right step follows the same rule.
    sithModernControlsTest_ReadKey(STDKEY_E, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    sithControl_ReadControls();
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    sithModernControlsTest_ReadKey(STDKEY_E, 0);
}

TEST(sithModernControls, UpdateQuickStepModifierTakesOneStepPerPress)
{
    int pressed = -1;

    sithControl_SetModernControlStyle(true);

    // A floor-less test world keeps the original step action from touching real sector data;
    // the quick-step key edge is what this case observes.
    static SithWorld testWorld;
    memset(&testWorld, 0, sizeof(testWorld));
    SithSector testSector;
    memset(&testSector, 0, sizeof(testSector));
    testSector.flags = SITH_SECTOR_HASCOLLIDEBOX;
    testSector.collideBox.v0 = (rdVector3){ -100.0f, -100.0f, -100.0f };
    testSector.collideBox.v1 = (rdVector3){ 100.0f, 100.0f, 100.0f };
    sithWorld_g_pCurrentWorld = &testWorld;
    sithModernControlsTest_player.pInSector = &testSector;

    // Left Alt plus a direction is the Modern quick-step. A left direction resolves to Indy's
    // left and reaches the original sidestep key once.
    sithModernControlsTest_ReadKey(STDKEY_LMENU, 1);
    sithModernControlsTest_ReadKey(STDKEY_LEFT, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));

    // The held modifier and direction do not start another step.
    sithControl_ReadControls();
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    // Returning the direction below the re-arm magnitude allows a new step to the other side.
    sithModernControlsTest_ReadKey(STDKEY_LEFT, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    sithModernControlsTest_ReadKey(STDKEY_RIGHT, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, &pressed));
    TEST_ASSERT_TRUE(pressed != 0);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithModernControlsTest_ReadKey(STDKEY_RIGHT, 0);
    sithModernControlsTest_ReadKey(STDKEY_LMENU, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    sithModernControlsTest_player.pInSector = NULL;
    sithWorld_g_pCurrentWorld = NULL;
}

TEST(sithModernControls, UpdateQuickStepModifierSuppressesMovementWithoutADirection)
{
    sithControl_SetModernControlStyle(true);

    // A held modifier alone walks or runs nowhere.
    sithModernControlsTest_ReadKey(STDKEY_LMENU, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));

    sithModernControlsTest_ReadKey(STDKEY_LMENU, 0);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
}

TEST(sithModernControls, UpdateQuickStepBackStartsTheTimedStep)
{
    sithControl_SetModernControlStyle(true);

    SithSurface surface;
    memset(&surface, 0, sizeof(surface));
    sithModernControlsTest_player.attach.attachedToStructure.pSurfaceAttached = &surface;

    // Down plus the modifier resolves to a backward step that never leaves the ground.
    sithModernControlsTest_ReadKey(STDKEY_LMENU, 1);
    sithModernControlsTest_ReadKey(STDKEY_DOWN, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);

    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, sithModernControlsTest_player.moveStatus);
    TEST_ASSERT_EQUAL_INT(SITH_ATTACH_SURFACE, sithModernControlsTest_player.attach.flags);
    TEST_ASSERT_TRUE(rdVector_IsZero3(&sithModernControlsTest_player.moveInfo.physics.velocity));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));

    // The held modifier and direction cannot start another step until this one finishes.
    sithControl_ReadControls();
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    sithPlayerActions_StopTimedStep(&sithModernControlsTest_player);
    sithModernControlsTest_ReadKey(STDKEY_DOWN, 0);
    sithModernControlsTest_ReadKey(STDKEY_LMENU, 0);
}

TEST(sithModernControls, UpdateLeavesQuickStepHoldInClassic)
{
    sithControl_SetModernControlStyle(false);
    sithModernControlsTest_ReadKey(STDKEY_Q, 1);

    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    // Classic keeps the original hold behavior.
    sithControl_ReadControls();
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithModernControlsTest_ReadKey(STDKEY_Q, 0);
}

TEST(sithModernControls, UpdateAppliesStickDeadzone)
{
    size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0);
    size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(0);

    sithControl_SetModernControlStyle(true);

    stdControl_RegisterAxis(axisX, -32768, 32767, 0.0f);
    stdControl_RegisterAxis(axisY, -32768, 32767, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis(axisX));
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis(axisY));

    // Y is down positive, so -4000 is a small push forward, inside the 0.2 radial dead zone.
    stdControl_SetAxisState(axisX, 0);
    stdControl_SetAxisState(axisY, -4000);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));

    // -10000 is just outside the dead zone and walks forward.
    stdControl_SetAxisState(axisY, -10000);
    sithModernControls_Update(&sithModernControlsTest_player, 0.01f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_RUNFWD, NULL));

    stdControl_SetAxisState(axisY, 0);
}

TEST(sithModernControls, StartModernMoveSkipsTransitionStatus)
{
    SithThing thing;
    memset(&thing, 0, sizeof(thing));
    memset(&sithModernControlsTest_puppetState, 0, sizeof(sithModernControlsTest_puppetState));

    thing.type         = SITH_THING_PLAYER;
    thing.moveType     = SITH_MT_PHYSICS;
    thing.moveStatus   = SITHPLAYERMOVE_STILL;
    thing.pPuppetState = &sithModernControlsTest_puppetState;
    thing.thingInfo.actorInfo.maxThrust = 1.0f;

    TEST_ASSERT_TRUE(sithPlayerControls_StartModernMove(&thing, true, 2.5f));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_RUNNING, thing.moveStatus);
    TEST_ASSERT_EQUAL_INT(0, thing.thingInfo.actorInfo.bControlsDisabled);
    TEST_ASSERT_EQUAL_INT(0, thing.thingInfo.actorInfo.bForceMovePlay);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.25f, thing.moveInfo.physics.thrust.y);

    TEST_ASSERT_TRUE(sithPlayerControls_StartModernMove(&thing, false, 1.0f));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, thing.moveStatus);
    TEST_ASSERT_EQUAL_INT(0, thing.thingInfo.actorInfo.bControlsDisabled);
    TEST_ASSERT_EQUAL_INT(0, thing.thingInfo.actorInfo.bForceMovePlay);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.9f, thing.moveInfo.physics.thrust.y);
}

TEST(sithModernControls, StopModernMoveSkipsTransitionStatus)
{
    SithThing thing;
    memset(&thing, 0, sizeof(thing));
    memset(&sithModernControlsTest_puppetState, 0, sizeof(sithModernControlsTest_puppetState));

    thing.type         = SITH_THING_PLAYER;
    thing.moveType     = SITH_MT_PHYSICS;
    thing.moveStatus   = SITHPLAYERMOVE_RUNNING;
    thing.pPuppetState = &sithModernControlsTest_puppetState;
    thing.thingInfo.actorInfo.bControlsDisabled = 1;
    thing.moveInfo.physics.velocity = (rdVector3){ 1.0f, 2.0f, 3.0f };

    sithPlayerControls_StopModernMove(&thing);

    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, thing.moveStatus);
    TEST_ASSERT_EQUAL_INT(0, thing.thingInfo.actorInfo.bControlsDisabled);
    TEST_ASSERT_EQUAL_INT(0, thing.thingInfo.actorInfo.bForceMovePlay);
    TEST_ASSERT_TRUE(rdVector_IsZero3(&thing.moveInfo.physics.velocity));
}

TEST(sithModernControls, UpdateTurnsHorizontalMomentumWithTheFacing)
{
    sithControl_SetModernControlStyle(true);
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_WALKING;
    sithModernControlsTest_player.orient.lvec = (rdVector3){ 1.0f, 0.0f, 0.0f };
    sithModernControlsTest_player.orient.rvec = (rdVector3){ 0.0f, -1.0f, 0.0f };
    sithModernControlsTest_player.orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    sithModernControlsTest_player.moveInfo.physics.velocity = (rdVector3){ 1.0f, 0.0f, 3.0f };

    // The camera faces +Y, so a forward press turns the +X facing to +Y over this update.
    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    sithModernControls_Update(&sithModernControlsTest_player, 0.1f);
    sithModernControlsTest_ReadKey(STDKEY_UP, 0);

    const rdVector3* pVelocity = &sithModernControlsTest_player.moveInfo.physics.velocity;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pVelocity->x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, pVelocity->y);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, pVelocity->z);
}

TEST(sithModernControls, ApplyGroundAccelerationUsesTheOriginalSurfaceTarget)
{
    sithControl_SetModernControlStyle(true);

    SithThing* pPlayer = &sithModernControlsTest_player;
    pPlayer->moveStatus = SITHPLAYERMOVE_WALKING;
    pPlayer->moveInfo.physics.thrust.y = 0.9f;
    pPlayer->moveInfo.physics.velocity = (rdVector3){ 0 };

    // Attached surface drag without crouch: 0.9 / 2.
    pPlayer->attach.flags = SITH_ATTACH_SURFACE;
    pPlayer->moveInfo.physics.surfDrag = 2.0f;
    sithModernControls_ApplyGroundAcceleration(pPlayer, 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.45f, pPlayer->moveInfo.physics.velocity.y);

    // Crawling uses the original crouch thrust scale: 0.9 * 0.8 / 2.
    pPlayer->moveInfo.physics.flags |= SITH_PF_CROUCHING;
    pPlayer->moveInfo.physics.velocity = (rdVector3){ 0 };
    sithModernControls_ApplyGroundAcceleration(pPlayer, 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.36f, pPlayer->moveInfo.physics.velocity.y);

    // A detached thing uses the player physics' air drag and ground thrust scale.
    pPlayer->attach.flags = 0;
    pPlayer->moveInfo.physics.flags &= ~SITH_PF_CROUCHING;
    pPlayer->moveInfo.physics.airDrag = 5.0f;
    pPlayer->moveInfo.physics.velocity = (rdVector3){ 0 };
    sithModernControls_ApplyGroundAcceleration(pPlayer, 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.054f, pPlayer->moveInfo.physics.velocity.y);
}

TEST(sithModernControls, MomentumAndAccelerationLeaveClassicAndWaterAndAirAlone)
{
    SithThing* pPlayer = &sithModernControlsTest_player;
    pPlayer->orient.lvec = (rdVector3){ 1.0f, 0.0f, 0.0f };
    pPlayer->orient.rvec = (rdVector3){ 0.0f, -1.0f, 0.0f };
    pPlayer->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    pPlayer->moveInfo.physics.airDrag = 5.0f;
    pPlayer->moveInfo.physics.thrust.y = 0.9f;

    const rdVector3 velocity = { 1.0f, 0.0f, 3.0f };

    // Classic never runs the Modern facing or acceleration code.
    sithControl_SetModernControlStyle(false);
    pPlayer->moveStatus = SITHPLAYERMOVE_WALKING;
    pPlayer->moveInfo.physics.velocity = velocity;

    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    sithModernControls_Update(pPlayer, 0.1f);
    sithModernControls_ApplyGroundAcceleration(pPlayer, 0.02f);
    sithModernControlsTest_ReadKey(STDKEY_UP, 0);

    TEST_ASSERT_EQUAL_FLOAT(velocity.x, pPlayer->moveInfo.physics.velocity.x);
    TEST_ASSERT_EQUAL_FLOAT(velocity.y, pPlayer->moveInfo.physics.velocity.y);
    TEST_ASSERT_EQUAL_FLOAT(velocity.z, pPlayer->moveInfo.physics.velocity.z);

    // Swimming turns the camera-relative facing but keeps the water momentum.
    sithControl_SetModernControlStyle(true);
    pPlayer->moveStatus = SITHPLAYERMOVE_SWIMIDLE;
    pPlayer->moveInfo.physics.velocity = velocity;

    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    sithModernControls_Update(pPlayer, 0.1f);
    sithModernControls_ApplyGroundAcceleration(pPlayer, 0.02f);
    sithModernControlsTest_ReadKey(STDKEY_UP, 0);

    TEST_ASSERT_EQUAL_FLOAT(velocity.x, pPlayer->moveInfo.physics.velocity.x);
    TEST_ASSERT_EQUAL_FLOAT(velocity.y, pPlayer->moveInfo.physics.velocity.y);
    TEST_ASSERT_EQUAL_FLOAT(velocity.z, pPlayer->moveInfo.physics.velocity.z);

    // Airborne states keep the real keys and their momentum.
    pPlayer->moveStatus = SITHPLAYERMOVE_FALLING;
    pPlayer->moveInfo.physics.velocity = velocity;

    sithModernControlsTest_ReadKey(STDKEY_UP, 1);
    sithModernControls_Update(pPlayer, 0.1f);
    sithModernControls_ApplyGroundAcceleration(pPlayer, 0.02f);
    sithModernControlsTest_ReadKey(STDKEY_UP, 0);

    TEST_ASSERT_EQUAL_FLOAT(velocity.x, pPlayer->moveInfo.physics.velocity.x);
    TEST_ASSERT_EQUAL_FLOAT(velocity.y, pPlayer->moveInfo.physics.velocity.y);
    TEST_ASSERT_EQUAL_FLOAT(velocity.z, pPlayer->moveInfo.physics.velocity.z);
}
#endif

TEST_GROUP_RUNNER(sithModernControls)
{
    RUN_TEST_CASE(sithModernControls, LockedSidestepDropsFinishedStepForChaining);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernControls, UpdateKeyboardModernTurnsASideStepIntoCameraRelativeMove);
    RUN_TEST_CASE(sithModernControls, UpdateKeyboardClassicKeepsTheTranslatorButNotAD);
    RUN_TEST_CASE(sithModernControls, UpdateAppliesOverridesWhenModern);
    RUN_TEST_CASE(sithModernControls, UpdateSwimUsesCameraPitchAndSwimForward);
    RUN_TEST_CASE(sithModernControls, UpdateSwimRespectsTheOriginalPitchClamp);
    RUN_TEST_CASE(sithModernControls, UpdateSwimNeutralLeavesRealKeys);
    RUN_TEST_CASE(sithModernControls, UpdateSurfaceSwimKeepsJumpForTheLedgeGrab);
    RUN_TEST_CASE(sithModernControls, UpdateSwimLeavesClassicUnchanged);
    RUN_TEST_CASE(sithModernControls, UpdateStartSnapsFacingAtOnce);
    RUN_TEST_CASE(sithModernControls, UpdateDoesNothingWhileThePauseHolds);
    RUN_TEST_CASE(sithModernControls, UpdateRotatesSmallChangesAt1080);
    RUN_TEST_CASE(sithModernControls, UpdateLeavesRealKeysWhenClassic);
    RUN_TEST_CASE(sithModernControls, UpdateQuickStepCountsOnlyThePressEdge);
    RUN_TEST_CASE(sithModernControls, UpdateQuickStepModifierTakesOneStepPerPress);
    RUN_TEST_CASE(sithModernControls, UpdateQuickStepModifierSuppressesMovementWithoutADirection);
    RUN_TEST_CASE(sithModernControls, UpdateLeavesQuickStepHoldInClassic);
    RUN_TEST_CASE(sithModernControls, UpdateAppliesStickDeadzone);
    RUN_TEST_CASE(sithModernControls, StartModernMoveSkipsTransitionStatus);
    RUN_TEST_CASE(sithModernControls, StopModernMoveSkipsTransitionStatus);
    RUN_TEST_CASE(sithModernControls, UpdateTurnsHorizontalMomentumWithTheFacing);
    RUN_TEST_CASE(sithModernControls, ApplyGroundAccelerationUsesTheOriginalSurfaceTarget);
    RUN_TEST_CASE(sithModernControls, MomentumAndAccelerationLeaveClassicAndWaterAndAirAlone);
    RUN_TEST_CASE(sithModernControls, UpdateQuickStepBackStartsTheTimedStep);
#endif
}
