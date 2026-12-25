// Added: the Modern camera's hold-look switch. The test compiles sithModernCamera.c with stubs
// for the control and camera dependencies, so stick, mouse, target lock and Look snap inputs
// are exact and need no platform device.
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>

#include <std/General/stdControl.h>

TEST_GROUP(sithModernCameraHold);

static SithCamera* sithCamera_g_pCurCamera;
static int         sithCamera_g_bExtCameraLookMode;
static SithCameraState sithCamera_g_stateFlags;
static int         sithPlayerControls_g_bCutsceneMode;
static SithThing*  sithPlayer_g_pLocalPlayerThing;
tHostServices*     std_g_pHS;

static bool  sithModernCameraHoldTest_bModernControlStyle;
static bool  sithModernCameraHoldTest_bModernGamepadStyle;
static int   sithModernCameraHoldTest_stickX;
static int   sithModernCameraHoldTest_stickY;
static float sithModernCameraHoldTest_mouseX;
static float sithModernCameraHoldTest_mouseY;
static int   sithModernCameraHoldTest_lookPressed;
static bool  sithModernCameraHoldTest_bLock;
static float sithModernCameraHoldTest_lockYaw;
static float sithModernCameraHoldTest_focusYaw;

static SithCamera sithModernCameraHoldTest_camera;
static SithThing  sithModernCameraHoldTest_player;

void J3DAPI rdMatrix_ExtractAngles34(const rdMatrix34* mat, rdVector3* pyr)
{
    (void)mat;
    if ( pyr )
    {
        pyr->x = 0.0f;
        pyr->y = sithModernCameraHoldTest_focusYaw;
        pyr->z = 0.0f;
    }
}

void J3DAPI rdMatrix_BuildRotate34(rdMatrix34* mat, const rdVector3* pyr)
{
    (void)mat;
    (void)pyr;
}

void J3DAPI rdMatrix_PreTranslate34(rdMatrix34* mat, const rdVector3* vec)
{
    (void)mat;
    (void)vec;
}

float J3DAPI stdMath_NormalizeAngle(float angle)
{
    float out = fmodf(angle, 360.0f);
    if ( out < 0.0f )
    {
        out += 360.0f;
    }
    return out;
}

float J3DAPI stdMath_NormalizeAngleAcute(float angle)
{
    float out = stdMath_NormalizeAngle(angle);
    if ( out >= 180.0f )
    {
        out -= 360.0f;
    }
    return out;
}

size_t stdControl_GetNumJoysticks(void)
{
    return 1u;
}

int J3DAPI stdControl_ReadAxisRaw(size_t axis)
{
    if ( axis == STDCONTROL_GET_JOYSTICK_AXIS_RX(0) )
    {
        return sithModernCameraHoldTest_stickX;
    }
    if ( axis == STDCONTROL_GET_JOYSTICK_AXIS_RY(0) )
    {
        return sithModernCameraHoldTest_stickY;
    }
    return 0;
}

int stdControl_EnableAxis(int axisID)
{
    (void)axisID;
    return 1;
}

bool J3DAPI sithControl_IsModernControlStyle(void)
{
    return sithModernCameraHoldTest_bModernControlStyle;
}

bool J3DAPI sithControl_IsModernGamepadStyle(void)
{
    return sithModernCameraHoldTest_bModernGamepadStyle;
}

float J3DAPI sithControl_GetAxis(SithControlFunction axisId)
{
    if ( axisId == SITHCONTROL_MOUSETURN )
    {
        return sithModernCameraHoldTest_mouseX;
    }
    if ( axisId == SITHCONTROL_PITCH )
    {
        return sithModernCameraHoldTest_mouseY;
    }
    return 0.0f;
}

int J3DAPI sithControl_GetKey(SithControlFunction keyId, int* pState)
{
    if ( keyId != SITHCONTROL_LOOK )
    {
        if ( pState )
        {
            *pState = 0;
        }
        return 0;
    }

    if ( pState )
    {
        *pState = sithModernCameraHoldTest_lookPressed;
    }
    return sithModernCameraHoldTest_lookPressed;
}

SithModernControlMode J3DAPI sithModernControls_GetMode(const SithThing* pPlayer)
{
    (void)pPlayer;
    return SITHMODERNCONTROL_MODE_CAMERA_RELATIVE;
}

bool J3DAPI sithModernControls_GetLockCameraYaw(float* pYaw)
{
    if ( !sithModernCameraHoldTest_bLock )
    {
        return false;
    }

    if ( pYaw )
    {
        *pYaw = sithModernCameraHoldTest_lockYaw;
    }
    return true;
}

static void sithModernCameraHoldTest_MakeActive(void)
{
    memset(&sithModernCameraHoldTest_camera, 0, sizeof(sithModernCameraHoldTest_camera));
    memset(&sithModernCameraHoldTest_player, 0, sizeof(sithModernCameraHoldTest_player));

    sithModernCameraHoldTest_camera.type               = SITHCAMERA_EXTERNAL;
    sithModernCameraHoldTest_camera.pPrimaryFocusThing = &sithModernCameraHoldTest_player;
    sithModernCameraHoldTest_player.type               = SITH_THING_PLAYER;

    sithCamera_g_pCurCamera             = &sithModernCameraHoldTest_camera;
    sithPlayer_g_pLocalPlayerThing      = &sithModernCameraHoldTest_player;
    sithPlayerControls_g_bCutsceneMode  = 0;
    sithCamera_g_bExtCameraLookMode     = 0;
    sithCamera_g_stateFlags             = (SithCameraState)0;

    sithModernCameraHoldTest_bModernControlStyle = true;
    sithModernCameraHoldTest_bModernGamepadStyle = true;
    sithModernCameraHoldTest_stickX              = 0;
    sithModernCameraHoldTest_stickY              = 0;
    sithModernCameraHoldTest_mouseX              = 0.0f;
    sithModernCameraHoldTest_mouseY              = 0.0f;
    sithModernCameraHoldTest_lookPressed         = 0;
    sithModernCameraHoldTest_bLock               = false;
    sithModernCameraHoldTest_lockYaw             = 0.0f;
    sithModernCameraHoldTest_focusYaw            = 0.0f;

    sithModernCamera_ResetGlobals();
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
}

TEST_SETUP(sithModernCameraHold)
{
    sithCamera_g_pCurCamera            = NULL;
    sithPlayer_g_pLocalPlayerThing     = NULL;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithCamera_g_bExtCameraLookMode    = 0;
    sithCamera_g_stateFlags            = (SithCameraState)0;

    sithModernCameraHoldTest_MakeActive();
}

TEST_TEAR_DOWN(sithModernCameraHold)
{
    sithModernCamera_ResetGlobals();
    sithModernCamera_HoldLook(false);
    sithCamera_g_pCurCamera        = NULL;
    sithPlayer_g_pLocalPlayerThing = NULL;
}

TEST(sithModernCameraHold, StickAndMouseLookReadAsZeroWhileHeld)
{
    sithModernCameraHoldTest_stickX = 32767;
    sithModernCameraHoldTest_stickY = 0;
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = 5.0f;

    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 320.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -25.0f, sithModernCamera_GetPitch());

    // With look held, neither the stick nor the mouse moves the orbit.
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCamera_HoldLook(true);
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetPitch());

    // Releasing the hold lets the same inputs move it again.
    sithModernCamera_HoldLook(false);
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 320.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -25.0f, sithModernCamera_GetPitch());
}

TEST(sithModernCameraHold, ResetTurnsTheHoldOff)
{
    sithModernCameraHoldTest_stickX = 32767;
    sithModernCamera_HoldLook(true);
    sithModernCamera_ResetGlobals();
    sithModernCamera_SetYawPitch(0.0f, 0.0f);

    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 270.0f, sithModernCamera_GetYaw());
}

TEST(sithModernCameraHold, TargetLockStillTracksWhileLookIsHeld)
{
    sithModernCameraHoldTest_bLock        = true;
    sithModernCameraHoldTest_lockYaw      = 90.0f;
    sithModernCameraHoldTest_stickX       = 32767;
    sithModernCameraHoldTest_mouseX       = 10.0f;
    sithModernCamera_HoldLook(true);

    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    // TrackYaw turns 240 degrees per second toward the lock, independent of the held look.
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetPitch());
}

TEST(sithModernCameraHold, LookSnapStillRunsWhileLookIsHeld)
{
    sithModernCameraHoldTest_focusYaw    = 90.0f;
    sithModernCameraHoldTest_lookPressed = 1;
    sithModernCameraHoldTest_stickX      = 32767;
    sithModernCameraHoldTest_mouseX      = 10.0f;
    sithModernCamera_HoldLook(true);

    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, SITHMODERNCAMERA_SNAPSECONDS * 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetPitch());

    sithModernCameraHoldTest_lookPressed = 0;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, SITHMODERNCAMERA_SNAPSECONDS * 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, sithModernCamera_GetYaw());
}

TEST_GROUP_RUNNER(sithModernCameraHold)
{
    RUN_TEST_CASE(sithModernCameraHold, StickAndMouseLookReadAsZeroWhileHeld);
    RUN_TEST_CASE(sithModernCameraHold, ResetTurnsTheHoldOff);
    RUN_TEST_CASE(sithModernCameraHold, TargetLockStillTracksWhileLookIsHeld);
    RUN_TEST_CASE(sithModernCameraHold, LookSnapStillRunsWhileLookIsHeld);
}
