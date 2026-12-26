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

SithCamera* sithCamera_g_pCurCamera;
int         sithCamera_g_bExtCameraLookMode;
SithCameraState sithCamera_g_stateFlags;
int         sithPlayerControls_g_bCutsceneMode;
SithThing*  sithPlayer_g_pLocalPlayerThing;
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

TEST(sithModernCameraHold, InvertStickDefaultsOffAndResetTurnsOff)
{
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
#ifdef J3D_QOL_IMPROVEMENTS
    sithModernCamera_SetInvertStick(true, false);
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());

    sithModernCamera_SetInvertStick(false, true);
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertY());
#endif
    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_ResetGlobals();
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
}

TEST(sithModernCameraHold, BothOffMatchesAdvanceExactly)
{
    const int rawX = 20000;
    const int rawY = -10000;
    const float mouseX = 3.5f;
    const float mouseY = -2.25f;
    const float dt = 0.25f;
    const float stickX = (float)rawX / 32767.0f;
    const float stickY = (float)rawY / 32767.0f;

    sithModernCamera_SetYawPitch(30.0f, 5.0f);
    sithModernCamera_Advance(stickX, stickY, mouseX, mouseY, dt);
    float expectedYaw = sithModernCamera_GetYaw();
    float expectedPitch = sithModernCamera_GetPitch();

    sithModernCamera_SetYawPitch(30.0f, 5.0f);
    sithModernCamera_SetInvertStick(false, false);
    sithModernCamera_SetInvertMouse(false, false);
    sithModernCameraHoldTest_stickX = rawX;
    sithModernCameraHoldTest_stickY = rawY;
    sithModernCameraHoldTest_mouseX = mouseX;
    sithModernCameraHoldTest_mouseY = mouseY;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, dt));

    float actualYaw = sithModernCamera_GetYaw();
    float actualPitch = sithModernCamera_GetPitch();
    TEST_ASSERT_EQUAL_MEMORY(&expectedYaw, &actualYaw, sizeof(float));
    TEST_ASSERT_EQUAL_MEMORY(&expectedPitch, &actualPitch, sizeof(float));
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernCameraHold, InvertStickAllFourCombinations)
{
    const int rawX = 20000;
    const int rawY = -10000;
    float yaw[4];
    float pitch[4];

    for ( unsigned mask = 0; mask < 4u; ++mask )
    {
        const bool bInvertX = (mask & 1u) != 0u;
        const bool bInvertY = (mask & 2u) != 0u;
        sithModernCamera_SetYawPitch(0.0f, 0.0f);
        sithModernCamera_SetInvertStick(bInvertX, bInvertY);
        sithModernCameraHoldTest_stickX = rawX;
        sithModernCameraHoldTest_stickY = rawY;
        sithModernCameraHoldTest_mouseX = 0.0f;
        sithModernCameraHoldTest_mouseY = 0.0f;
        TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
            &sithModernCameraHoldTest_player, 0.25f));
        yaw[mask] = sithModernCamera_GetYaw();
        pitch[mask] = sithModernCamera_GetPitch();
    }

    const float baseYawDelta = stdMath_NormalizeAngleAcute(yaw[0]);
    const float basePitch = pitch[0];
    TEST_ASSERT_TRUE(fabsf(baseYawDelta) > 1.0f);
    TEST_ASSERT_TRUE(fabsf(basePitch) > 1.0f);

    for ( unsigned mask = 0; mask < 4u; ++mask )
    {
        const bool bInvertX = (mask & 1u) != 0u;
        const bool bInvertY = (mask & 2u) != 0u;
        const float expectedYaw = bInvertX ? -baseYawDelta : baseYawDelta;
        const float expectedPitch = bInvertY ? -basePitch : basePitch;
        TEST_ASSERT_FLOAT_WITHIN(0.001f, expectedYaw,
            stdMath_NormalizeAngleAcute(yaw[mask]));
        TEST_ASSERT_FLOAT_WITHIN(0.001f, expectedPitch, pitch[mask]);
    }
}

TEST(sithModernCameraHold, InvertStickLeavesMouseUnchanged)
{
    sithModernCamera_SetInvertStick(false, false);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_stickX = 0;
    sithModernCameraHoldTest_stickY = 0;
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = 5.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    const float offYaw = sithModernCamera_GetYaw();
    const float offPitch = sithModernCamera_GetPitch();

    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    const float onYaw = sithModernCamera_GetYaw();
    const float onPitch = sithModernCamera_GetPitch();
    TEST_ASSERT_EQUAL_MEMORY(&offYaw, &onYaw, sizeof(float));
    TEST_ASSERT_EQUAL_MEMORY(&offPitch, &onPitch, sizeof(float));
}

TEST(sithModernCameraHold, InvertStickLeavesLookHoldZero)
{
    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_HoldLook(true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_stickX = 32767;
    sithModernCameraHoldTest_stickY = -32767;
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = -5.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetPitch());
}

TEST(sithModernCameraHold, InvertStickLeavesTargetLockUnchanged)
{
    sithModernCameraHoldTest_bLock = true;
    sithModernCameraHoldTest_lockYaw = 90.0f;
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    const float offYaw = sithModernCamera_GetYaw();
    const float offPitch = sithModernCamera_GetPitch();

    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_stickX = 32767;
    sithModernCameraHoldTest_stickY = 32767;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    const float onYaw = sithModernCamera_GetYaw();
    const float onPitch = sithModernCamera_GetPitch();
    TEST_ASSERT_EQUAL_MEMORY(&offYaw, &onYaw, sizeof(float));
    TEST_ASSERT_EQUAL_MEMORY(&offPitch, &onPitch, sizeof(float));
}

TEST(sithModernCameraHold, InvertStickLeavesLookSnapUnchanged)
{
    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_SetInvertMouse(true, true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_focusYaw = 90.0f;
    sithModernCameraHoldTest_lookPressed = 1;
    sithModernCameraHoldTest_stickX = 32767;
    sithModernCameraHoldTest_stickY = 32767;
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = 5.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, SITHMODERNCAMERA_SNAPSECONDS * 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 45.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetPitch());
}
#endif

TEST(sithModernCameraHold, InvertMouseDefaultsOffAndResetTurnsOff)
{
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
#ifdef J3D_QOL_IMPROVEMENTS
    sithModernCamera_SetInvertMouse(true, false);
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());

    sithModernCamera_SetInvertMouse(false, true);
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_TRUE(sithModernCamera_GetInvertMouseY());
#endif
    sithModernCamera_SetInvertMouse(true, true);
    sithModernCamera_ResetGlobals();
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernCameraHold, InvertMouseAllFourCombinations)
{
    float yaw[4];
    float pitch[4];

    for ( unsigned mask = 0; mask < 4u; ++mask )
    {
        const bool bInvertX = (mask & 1u) != 0u;
        const bool bInvertY = (mask & 2u) != 0u;
        sithModernCamera_SetYawPitch(0.0f, 0.0f);
        sithModernCamera_SetInvertStick(false, false);
        sithModernCamera_SetInvertMouse(bInvertX, bInvertY);
        sithModernCameraHoldTest_stickX = 0;
        sithModernCameraHoldTest_stickY = 0;
        sithModernCameraHoldTest_mouseX = 10.0f;
        sithModernCameraHoldTest_mouseY = 5.0f;
        TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
            &sithModernCameraHoldTest_player, 0.25f));
        yaw[mask] = sithModernCamera_GetYaw();
        pitch[mask] = sithModernCamera_GetPitch();
    }

    const float baseYawDelta = stdMath_NormalizeAngleAcute(yaw[0]);
    const float basePitch = pitch[0];
    TEST_ASSERT_TRUE(fabsf(baseYawDelta) > 1.0f);
    TEST_ASSERT_TRUE(fabsf(basePitch) > 1.0f);

    for ( unsigned mask = 0; mask < 4u; ++mask )
    {
        const bool bInvertX = (mask & 1u) != 0u;
        const bool bInvertY = (mask & 2u) != 0u;
        const float expectedYaw = bInvertX ? -baseYawDelta : baseYawDelta;
        const float expectedPitch = bInvertY ? -basePitch : basePitch;
        TEST_ASSERT_FLOAT_WITHIN(0.001f, expectedYaw,
            stdMath_NormalizeAngleAcute(yaw[mask]));
        TEST_ASSERT_FLOAT_WITHIN(0.001f, expectedPitch, pitch[mask]);
    }

    // Update only reads the mouse axes; the control input itself is not negated.
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, sithControl_GetAxis(SITHCONTROL_MOUSETURN));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, sithControl_GetAxis(SITHCONTROL_PITCH));
}

TEST(sithModernCameraHold, InvertMouseSwitchesStayIndependentOfStick)
{
    // Mouse input is unchanged by the stick switches.
    sithModernCamera_SetInvertStick(false, false);
    sithModernCamera_SetInvertMouse(false, false);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_stickX = 0;
    sithModernCameraHoldTest_stickY = 0;
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = 5.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    const float mouseYaw = sithModernCamera_GetYaw();
    const float mousePitch = sithModernCamera_GetPitch();

    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    const float stickSwitchedYaw = sithModernCamera_GetYaw();
    const float stickSwitchedPitch = sithModernCamera_GetPitch();
    TEST_ASSERT_EQUAL_MEMORY(&mouseYaw, &stickSwitchedYaw, sizeof(float));
    TEST_ASSERT_EQUAL_MEMORY(&mousePitch, &stickSwitchedPitch, sizeof(float));

    // Stick input is unchanged by the mouse switches.
    sithModernCamera_SetInvertStick(false, false);
    sithModernCamera_SetInvertMouse(false, false);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_stickX = 20000;
    sithModernCameraHoldTest_stickY = -10000;
    sithModernCameraHoldTest_mouseX = 0.0f;
    sithModernCameraHoldTest_mouseY = 0.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    const float stickYaw = sithModernCamera_GetYaw();
    const float stickPitch = sithModernCamera_GetPitch();

    sithModernCamera_SetInvertMouse(true, true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    const float mouseSwitchedYaw = sithModernCamera_GetYaw();
    const float mouseSwitchedPitch = sithModernCamera_GetPitch();
    TEST_ASSERT_EQUAL_MEMORY(&stickYaw, &mouseSwitchedYaw, sizeof(float));
    TEST_ASSERT_EQUAL_MEMORY(&stickPitch, &mouseSwitchedPitch, sizeof(float));
}

TEST(sithModernCameraHold, InvertMouseLeavesLookHoldZero)
{
    sithModernCamera_SetInvertMouse(true, true);
    sithModernCamera_HoldLook(true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = -5.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetPitch());
}

TEST(sithModernCameraHold, InvertMouseLeavesTargetLockUnchanged)
{
    sithModernCameraHoldTest_bLock = true;
    sithModernCameraHoldTest_lockYaw = 90.0f;
    sithModernCamera_SetInvertMouse(true, true);
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = 5.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.25f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, sithModernCamera_GetPitch());
}
#endif

TEST(sithModernCameraHold, ClassicGamepadStyleIgnoresInvert)
{
    sithModernCamera_SetInvertStick(true, true);
    sithModernCameraHoldTest_bModernGamepadStyle = false;
    sithModernCamera_SetYawPitch(10.0f, 5.0f);
    sithModernCameraHoldTest_stickX = 32767;
    sithModernCameraHoldTest_stickY = 32767;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, 0.5f));
    TEST_ASSERT_EQUAL_FLOAT(10.0f, sithModernCamera_GetYaw());
    TEST_ASSERT_EQUAL_FLOAT(5.0f, sithModernCamera_GetPitch());
}

#ifndef J3D_QOL_IMPROVEMENTS
TEST(sithModernCameraHold, InvertSettingHasNoEffectInNonQolBuild)
{
    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_SetInvertMouse(true, true);
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertY());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseX());
    TEST_ASSERT_FALSE(sithModernCamera_GetInvertMouseY());

    const int rawX = 20000;
    const int rawY = -10000;
    const float dt = 0.25f;
    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCamera_Advance((float)rawX / 32767.0f, (float)rawY / 32767.0f,
        10.0f, 5.0f, dt);
    const float expectedYaw = sithModernCamera_GetYaw();
    const float expectedPitch = sithModernCamera_GetPitch();

    sithModernCamera_SetYawPitch(0.0f, 0.0f);
    sithModernCamera_SetInvertStick(true, true);
    sithModernCamera_SetInvertMouse(true, true);
    sithModernCameraHoldTest_stickX = rawX;
    sithModernCameraHoldTest_stickY = rawY;
    sithModernCameraHoldTest_mouseX = 10.0f;
    sithModernCameraHoldTest_mouseY = 5.0f;
    TEST_ASSERT_TRUE(sithModernCamera_Update(&sithModernCameraHoldTest_camera,
        &sithModernCameraHoldTest_player, dt));
    const float actualYaw = sithModernCamera_GetYaw();
    const float actualPitch = sithModernCamera_GetPitch();
    TEST_ASSERT_EQUAL_MEMORY(&expectedYaw, &actualYaw, sizeof(float));
    TEST_ASSERT_EQUAL_MEMORY(&expectedPitch, &actualPitch, sizeof(float));
}
#endif

TEST_GROUP_RUNNER(sithModernCameraHold)
{
    RUN_TEST_CASE(sithModernCameraHold, StickAndMouseLookReadAsZeroWhileHeld);
    RUN_TEST_CASE(sithModernCameraHold, ResetTurnsTheHoldOff);
    RUN_TEST_CASE(sithModernCameraHold, TargetLockStillTracksWhileLookIsHeld);
    RUN_TEST_CASE(sithModernCameraHold, LookSnapStillRunsWhileLookIsHeld);
    RUN_TEST_CASE(sithModernCameraHold, InvertStickDefaultsOffAndResetTurnsOff);
    RUN_TEST_CASE(sithModernCameraHold, InvertMouseDefaultsOffAndResetTurnsOff);
    RUN_TEST_CASE(sithModernCameraHold, BothOffMatchesAdvanceExactly);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernCameraHold, InvertStickAllFourCombinations);
    RUN_TEST_CASE(sithModernCameraHold, InvertStickLeavesMouseUnchanged);
    RUN_TEST_CASE(sithModernCameraHold, InvertStickLeavesLookHoldZero);
    RUN_TEST_CASE(sithModernCameraHold, InvertStickLeavesTargetLockUnchanged);
    RUN_TEST_CASE(sithModernCameraHold, InvertStickLeavesLookSnapUnchanged);
    RUN_TEST_CASE(sithModernCameraHold, InvertMouseAllFourCombinations);
    RUN_TEST_CASE(sithModernCameraHold, InvertMouseSwitchesStayIndependentOfStick);
    RUN_TEST_CASE(sithModernCameraHold, InvertMouseLeavesLookHoldZero);
    RUN_TEST_CASE(sithModernCameraHold, InvertMouseLeavesTargetLockUnchanged);
#else
    RUN_TEST_CASE(sithModernCameraHold, InvertSettingHasNoEffectInNonQolBuild);
#endif
    RUN_TEST_CASE(sithModernCameraHold, ClassicGamepadStyleIgnoresInvert);
}
