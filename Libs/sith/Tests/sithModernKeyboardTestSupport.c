// Added: shared fixture for the Modern keyboard movement tests in this directory.
#include "sithModernKeyboardTestSupport.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <rdroid/Math/rdMatrix.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithModernHeldStep.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdControl.h>
#include <std/General/stdMath.h>
#include <std/General/stdUtil.h>
#include <std/Null/stdControlNull.h>

static tHostServices sithModernKeyboardTest_hostServices;
static SithThing sithModernKeyboardTest_player;
static SithCamera sithModernKeyboardTest_camera;
static size_t sithModernKeyboardTest_assertCount;

static int J3DAPI sithModernKeyboardTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithModernKeyboardTest_Assert(const char* pCondition, const char* pFile, int line)
{
    (void)pCondition;
    (void)pFile;
    (void)line;
    ++sithModernKeyboardTest_assertCount;
}

static void* J3DAPI sithModernKeyboardTest_Malloc(size_t size)
{
    return malloc(size ? size : 1u);
}

static void J3DAPI sithModernKeyboardTest_Free(void* pMemory)
{
    free(pMemory);
}

void sithModernKeyboardTest_Startup(void)
{
    memset(&sithModernKeyboardTest_hostServices, 0, sizeof(sithModernKeyboardTest_hostServices));
    sithModernKeyboardTest_hostServices.pAssert       = sithModernKeyboardTest_Assert;
    sithModernKeyboardTest_hostServices.pStatusPrint  = sithModernKeyboardTest_Print;
    sithModernKeyboardTest_hostServices.pMessagePrint = sithModernKeyboardTest_Print;
    sithModernKeyboardTest_hostServices.pWarningPrint = sithModernKeyboardTest_Print;
    sithModernKeyboardTest_hostServices.pErrorPrint   = sithModernKeyboardTest_Print;
    sithModernKeyboardTest_hostServices.pDebugPrint   = sithModernKeyboardTest_Print;
    sithModernKeyboardTest_hostServices.pMalloc       = sithModernKeyboardTest_Malloc;
    sithModernKeyboardTest_hostServices.pFree         = sithModernKeyboardTest_Free;
    sith_g_pHS = &sithModernKeyboardTest_hostServices;
    std_g_pHS  = &sithModernKeyboardTest_hostServices;
    sithModernKeyboardTest_assertCount = 0;

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();

    // Added: keys left down by another test's fixture must not leak into this one.
    for ( size_t keyId = 0; keyId < STDCONTROL_MAX_KEYBOARD_BUTTONS; ++keyId )
    {
        stdControl_QueueKeyEvent((int)keyId, 0);
    }
    for ( size_t button = 0; button < STDCONTROL_MAX_MOUSE_BUTTONS; ++button )
    {
        stdControl_QueueKeyEvent(STDCONTROL_KID_MOUSE_LBUTTON + (int)button, 0);
    }

    sithControl_Startup(0);

    sithControl_RegisterAxisFunction(SITHCONTROL_FORWARD, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_BACK, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_TURNLEFT, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_TURNRIGHT, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_LEFT, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_RIGHT, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_JUMP, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_RUNFWD, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_ACT1, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_TARGETLOCK, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_STPLEFT, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_STPRIGHT, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_QUICKSTEP, SITHCONTROLFUNCTION_KEY);

    sithControl_Open();
    sithControl_g_controlOptions = 0x04;

    // Added: the Modern keyboard scheme's keys.
    sithControl_BindControl(SITHCONTROL_FORWARD, STDKEY_W, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_BACK, STDKEY_S, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_LEFT, STDKEY_A, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_RIGHT, STDKEY_D, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_TURNLEFT, STDKEY_LEFT, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_TURNRIGHT, STDKEY_RIGHT, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_JUMP, STDKEY_SPACE, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_ACT1, STDKEY_LSHIFT, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_TARGETLOCK, STDKEY_F, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_STPLEFT, STDKEY_Q, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_STPRIGHT, STDKEY_E, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_QUICKSTEP, STDKEY_LMENU, (SithControlBindFlag)0);

    sithModernKeyboardTest_ResetWorld();
}

void sithModernKeyboardTest_Shutdown(void)
{
    sithPlayerActions_CancelTimedStep();
    sithControl_ClearKeyOverrides();

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();
    sithModernControls_ResetLock();
    sithControl_SetModernControlStyle(J3D_QOL_VALUE(true, false));

    sithPlayer_g_pLocalPlayerThing = NULL;
    sithCamera_g_pCurCamera        = NULL;
    sithPlayerControls_SetVehicleBoardedThing(NULL);

    sith_g_pHS = NULL;
    std_g_pHS  = NULL;
}

void sithModernKeyboardTest_ResetWorld(void)
{
    memset(&sithModernKeyboardTest_player, 0, sizeof(sithModernKeyboardTest_player));
    sithModernKeyboardTest_player.type         = SITH_THING_PLAYER;
    sithModernKeyboardTest_player.moveType     = SITH_MT_PHYSICS;
    sithModernKeyboardTest_player.moveStatus   = SITHPLAYERMOVE_STILL;
    sithModernKeyboardTest_player.attach.flags = SITH_ATTACH_SURFACE;
    sithModernKeyboardTest_player.moveInfo.physics.height = 0.09f;
    sithModernKeyboardTest_player.orient.lvec  = (rdVector3){ 0.0f, 1.0f, 0.0f };
    sithModernKeyboardTest_player.orient.rvec  = (rdVector3){ 1.0f, 0.0f, 0.0f };
    sithModernKeyboardTest_player.orient.uvec  = (rdVector3){ 0.0f, 0.0f, 1.0f };

    memset(&sithModernKeyboardTest_camera, 0, sizeof(sithModernKeyboardTest_camera));
    sithModernKeyboardTest_camera.orient.lvec = (rdVector3){ 0.0f, 1.0f, 0.0f };

    sithPlayer_g_pLocalPlayerThing = &sithModernKeyboardTest_player;
    sithCamera_g_pCurCamera        = &sithModernKeyboardTest_camera;
    sithPlayerControls_SetVehicleBoardedThing(NULL);
    sithModernControls_ResetLock();
    sithPlayerActions_CancelTimedStep();
    sithModernHeldStep_Reset();
    sithControl_g_controlOptions = 0x04;
    sithControl_SetModernControlStyle(J3D_QOL_VALUE(true, false));
}

void sithModernKeyboardTest_ReadKey(int keyId, int keyDown)
{
    stdControl_QueueKeyEvent(keyId, keyDown);
    sithControl_ReadControls();
}

void sithModernKeyboardTest_SetStick(float x, float y)
{
    const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0);
    const size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(0);

    stdControl_RegisterAxis(axisX, -32768, 32767, 0.0f);
    stdControl_RegisterAxis(axisY, -32768, 32767, 0.0f);
    stdControl_EnableAxis(axisX);
    stdControl_EnableAxis(axisY);
    stdControl_SetAxisState(axisX, (int)(x * 32767.0f));
    stdControl_SetAxisState(axisY, (int)(y * 32767.0f));
}

void sithModernKeyboardTest_ResetStick(void)
{
    const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0);
    const size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(0);
    stdControl_SetAxisState(axisX, 0);
    stdControl_SetAxisState(axisY, 0);
}

SithThing* sithModernKeyboardTest_GetPlayer(void)
{
    return &sithModernKeyboardTest_player;
}

float sithModernKeyboardTest_GetPlayerYaw(void)
{
    const rdVector3* pLvec = &sithModernKeyboardTest_player.orient.lvec;
    return STDMATH_TODEGREESF(atan2f(-pLvec->x, pLvec->y));
}
