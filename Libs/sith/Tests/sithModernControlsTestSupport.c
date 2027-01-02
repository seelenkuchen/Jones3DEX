// Added: shared fixture for the Modern movement tests.
#include "sithModernControlsTestSupport.h"

#include <unity_fixture.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithModernHeldStep.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Main/sithMain.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdMath.h>
#include <std/Null/stdControlNull.h>

#include <rdroid/Math/rdMatrix.h>

static tHostServices sithModernControlsTest_hostServices;
static size_t sithModernControlsTest_assertCount;

SithThing sithModernControlsTest_player;
SithCamera sithModernControlsTest_camera;
SithSector sithModernControlsTest_sector;
SithPuppetState sithModernControlsTest_puppetState;

static int J3DAPI sithModernControlsTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithModernControlsTest_Assert(const char* pCondition, const char* pFile, int line)
{
    (void)pCondition;
    (void)pFile;
    (void)line;
    ++sithModernControlsTest_assertCount;
}

static void* J3DAPI sithModernControlsTest_Malloc(size_t size)
{
    return malloc(size ? size : 1u);
}

static void J3DAPI sithModernControlsTest_Free(void* pMemory)
{
    free(pMemory);
}

void sithModernControlsTest_ReadKey(int keyId, int keyDown)
{
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(keyId, keyDown));
    sithControl_ReadControls();
}

static void sithModernControlsTest_ResetWorld(void)
{
    memset(&sithModernControlsTest_sector, 0, sizeof(sithModernControlsTest_sector));

    memset(&sithModernControlsTest_player, 0, sizeof(sithModernControlsTest_player));
    sithModernControlsTest_player.type       = SITH_THING_PLAYER;
    sithModernControlsTest_player.moveType   = SITH_MT_PHYSICS;
    sithModernControlsTest_player.moveStatus = SITHPLAYERMOVE_STILL;
    sithModernControlsTest_player.attach.flags = SITH_ATTACH_SURFACE;
    sithModernControlsTest_player.orient.lvec  = (rdVector3){ { 0.0f }, { 1.0f }, { 0.0f } };
    sithModernControlsTest_player.orient.rvec  = (rdVector3){ { 1.0f }, { 0.0f }, { 0.0f } };
    sithModernControlsTest_player.orient.uvec  = (rdVector3){ { 0.0f }, { 0.0f }, { 1.0f } };

    memset(&sithModernControlsTest_camera, 0, sizeof(sithModernControlsTest_camera));
    sithModernControlsTest_camera.orient.lvec = (rdVector3){ { 0.0f }, { 1.0f }, { 0.0f } };

    sithPlayer_g_pLocalPlayerThing = &sithModernControlsTest_player;
    sithCamera_g_pCurCamera        = &sithModernControlsTest_camera;
    sithPlayerControls_SetVehicleBoardedThing(NULL);
    sithModernHeldStep_Reset();
}

float sithModernControlsTest_PlayerYaw(void)
{
    const rdVector3* pLvec = &sithModernControlsTest_player.orient.lvec;
    return STDMATH_TODEGREESF(atan2f(-pLvec->x, pLvec->y));
}

float sithModernControlsTest_PlayerPitch(void)
{
    rdVector3 pyr;
    rdMatrix_ExtractAngles34(&sithModernControlsTest_player.orient, &pyr);
    return pyr.pitch;
}

void sithModernControlsTest_Startup(void)
{
    memset(&sithModernControlsTest_hostServices, 0, sizeof(sithModernControlsTest_hostServices));
    sithModernControlsTest_hostServices.pAssert       = sithModernControlsTest_Assert;
    sithModernControlsTest_hostServices.pStatusPrint  = sithModernControlsTest_Print;
    sithModernControlsTest_hostServices.pMessagePrint = sithModernControlsTest_Print;
    sithModernControlsTest_hostServices.pWarningPrint = sithModernControlsTest_Print;
    sithModernControlsTest_hostServices.pErrorPrint   = sithModernControlsTest_Print;
    sithModernControlsTest_hostServices.pDebugPrint   = sithModernControlsTest_Print;
    sithModernControlsTest_hostServices.pMalloc       = sithModernControlsTest_Malloc;
    sithModernControlsTest_hostServices.pFree         = sithModernControlsTest_Free;
    sith_g_pHS  = &sithModernControlsTest_hostServices;
    std_g_pHS   = &sithModernControlsTest_hostServices;
    sithModernControlsTest_assertCount = 0;

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();

    TEST_ASSERT_EQUAL_INT(0, sithControl_Startup(0));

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

    TEST_ASSERT_EQUAL_INT(1, sithControl_Open());

    sithControl_g_controlOptions = 0x04;

    sithControl_BindControl(SITHCONTROL_FORWARD, STDKEY_UP, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_BACK, STDKEY_DOWN, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_TURNLEFT, STDKEY_LEFT, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_TURNRIGHT, STDKEY_RIGHT, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_LEFT, STDKEY_A, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_RIGHT, STDKEY_D, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_JUMP, STDKEY_X, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_RUNFWD, STDKEY_LSHIFT, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_ACT1, STDKEY_SPACE, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_TARGETLOCK, STDKEY_F, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_STPLEFT, STDKEY_Q, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_STPRIGHT, STDKEY_E, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_QUICKSTEP, STDKEY_LMENU, (SithControlBindFlag)0);

    sithModernControlsTest_ResetWorld();
}

void sithModernControlsTest_Shutdown(void)
{
    sithControl_ClearKeyOverrides();

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();
    sithModernControls_ResetLock();
    sithModernCamera_ResetGlobals();
    sithControl_SetModernControlStyle(J3D_QOL_VALUE(true, false));

    sithPlayer_g_pLocalPlayerThing = NULL;
    sithCamera_g_pCurCamera        = NULL;
    sithPlayerControls_SetVehicleBoardedThing(NULL);

    sith_g_pHS = NULL;
    std_g_pHS  = NULL;
}
