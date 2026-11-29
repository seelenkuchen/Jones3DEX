#include <unity_fixture.h>

#include <sith/Cog/sithCog.h>
#include <sith/Cog/sithCogExec.h>
#include <sith/Engine/sithAnimate.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWorld.h>
#include <std/General/stdUtil.h>

// Added: registered through sithCogFunctionThing.c's function table, so it has no header prototype.
void J3DAPI sithCogFunctionThing_ResetCameraFOV(SithCog* pCog);

#define SITHCAMERA_TEST_PRIMARY_X 10.0f
#define SITHCAMERA_TEST_PRIMARY_Y 20.0f
#define SITHCAMERA_TEST_PRIMARY_Z 30.0f
#define SITHCAMERA_TEST_START_X   7.0f
#define SITHCAMERA_TEST_START_Y   8.0f
#define SITHCAMERA_TEST_START_Z   9.0f

static tHostServices sithCameraTest_hostServices;
static SithWorld sithCameraTest_world;
static SithSector sithCameraTest_sector;
static SithThing sithCameraTest_aThings[2];
static SithCamera sithCameraTest_camera;
static SithCog sithCameraTest_cog;

static tHostServices* sithCameraTest_pSavedHostServices;
static SithWorld* sithCameraTest_pSavedWorld;

static int sithCameraTest_numAsserts;

TEST_GROUP(sithCamera);

static int J3DAPI sithCameraTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithCameraTest_RecordAssert(const char* pText, const char* pFile, int line)
{
    (void)pText;
    (void)pFile;
    (void)line;
    ++sithCameraTest_numAsserts;
}

static void sithCameraTest_InitCamera(SithThing* pPrimary, SithThing* pSecondary)
{
    STD_ZEROMEM(&sithCameraTest_camera, sizeof(sithCameraTest_camera));
    sithCameraTest_camera.type              = SITHCAMERA_CINEMATIC;
    sithCameraTest_camera.interpSpeed       = 1.0f;
    sithCameraTest_camera.pPrimaryFocusThing   = pPrimary;
    sithCameraTest_camera.pSecondaryFocusThing = pSecondary;
    sithCameraTest_camera.pos.x             = SITHCAMERA_TEST_START_X;
    sithCameraTest_camera.pos.y             = SITHCAMERA_TEST_START_Y;
    sithCameraTest_camera.pos.z             = SITHCAMERA_TEST_START_Z;
}

TEST_SETUP(sithCamera)
{
    STD_ZEROMEM(&sithCameraTest_hostServices, sizeof(sithCameraTest_hostServices));
    sithCameraTest_hostServices.pStatusPrint  = sithCameraTest_Print;
    sithCameraTest_hostServices.pMessagePrint = sithCameraTest_Print;
    sithCameraTest_hostServices.pWarningPrint = sithCameraTest_Print;
    sithCameraTest_hostServices.pErrorPrint   = sithCameraTest_Print;
    sithCameraTest_hostServices.pDebugPrint   = sithCameraTest_Print;
    sithCameraTest_hostServices.pAssert       = sithCameraTest_RecordAssert;

    sithCameraTest_pSavedHostServices = sith_g_pHS;
    sithCameraTest_pSavedWorld        = sithWorld_g_pCurrentWorld;
    sith_g_pHS                        = &sithCameraTest_hostServices;
    sithCameraTest_numAsserts         = 0;

    sithCamera_ResetGlobals();
    sithTime_g_frameTimeFlex = 1.0f / 15.0f;

    STD_ZEROMEM(&sithCameraTest_cog, sizeof(sithCameraTest_cog));
    STD_STRCPY(sithCameraTest_cog.aName, "cameraTest.cog");

    STD_ZEROMEM(&sithCameraTest_world, sizeof(sithCameraTest_world));
    STD_ZEROMEM(&sithCameraTest_sector, sizeof(sithCameraTest_sector));
    STD_ZEROMEM(sithCameraTest_aThings, sizeof(sithCameraTest_aThings));

    sithCameraTest_world.aThings    = sithCameraTest_aThings;
    sithCameraTest_world.numThings  = STD_ARRAYLEN(sithCameraTest_aThings);
    sithCameraTest_world.aSectors   = &sithCameraTest_sector;
    sithCameraTest_world.numSectors = 1;
    sithWorld_g_pCurrentWorld       = &sithCameraTest_world;

    for ( size_t i = 0; i < STD_ARRAYLEN(sithCameraTest_aThings); ++i )
    {
        sithCameraTest_aThings[i].idx       = (int)i;
        sithCameraTest_aThings[i].pInSector = &sithCameraTest_sector;
    }

    sithCameraTest_aThings[0].pos.x = SITHCAMERA_TEST_PRIMARY_X;
    sithCameraTest_aThings[0].pos.y = SITHCAMERA_TEST_PRIMARY_Y;
    sithCameraTest_aThings[0].pos.z = SITHCAMERA_TEST_PRIMARY_Z;
}

TEST_TEAR_DOWN(sithCamera)
{
    sithCamera_ResetGlobals();
    sithWorld_g_pCurrentWorld = sithCameraTest_pSavedWorld;
    sith_g_pHS                = sithCameraTest_pSavedHostServices;
}

TEST(sithCamera, TestCinematicWithoutSecondaryFocusKeepsPosition)
{
    sithCameraTest_InitCamera(&sithCameraTest_aThings[0], NULL);

    sithCamera_Update(&sithCameraTest_camera);

    TEST_ASSERT_EQUAL_INT(0, sithCameraTest_numAsserts);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_TEST_START_X, sithCameraTest_camera.pos.x);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_TEST_START_Y, sithCameraTest_camera.pos.y);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_TEST_START_Z, sithCameraTest_camera.pos.z);
}

TEST(sithCamera, TestCinematicWithBothFocusesUpdatesPosition)
{
    sithCameraTest_InitCamera(&sithCameraTest_aThings[0], &sithCameraTest_aThings[1]);

    sithCamera_Update(&sithCameraTest_camera);

    TEST_ASSERT_EQUAL_INT(0, sithCameraTest_numAsserts);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_TEST_PRIMARY_X, sithCameraTest_camera.pos.x);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_TEST_PRIMARY_Y, sithCameraTest_camera.pos.y);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_TEST_PRIMARY_Z, sithCameraTest_camera.pos.z);
}

// Added: the Field of view option drives the two normal gameplay cameras and leaves the
// cutscene camera, an authored FOV and the global range alone.
TEST(sithCamera, TestGameplayFOVAppliesToGameplayCamerasOnly)
{
    sithCamera_g_aCameras[SITHCAMERA_INTCAMERANUM].type    = SITHCAMERA_INTERNAL;
    sithCamera_g_aCameras[SITHCAMERA_EXTCAMERANUM].type    = SITHCAMERA_EXTERNAL;
    sithCamera_g_aCameras[SITHCAMERA_CINEMACAMERANUM].type = SITHCAMERA_CINEMATIC;
    sithCamera_g_aCameras[SITHCAMERA_CINEMACAMERANUM].fov  = SITHCAMERA_FOVDEFAULT;

    // ResetAllCameras applies the option to the gameplay cameras and flags them.
    sithCamera_ResetAllCameras();
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT,
        sithCamera_g_aCameras[SITHCAMERA_INTCAMERANUM].fov);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT,
        sithCamera_g_aCameras[SITHCAMERA_EXTCAMERANUM].fov);

    sithCamera_SetGameplayFOV(110.0f);
    TEST_ASSERT_EQUAL_FLOAT(110.0f, sithCamera_g_aCameras[SITHCAMERA_INTCAMERANUM].fov);
    TEST_ASSERT_EQUAL_FLOAT(110.0f, sithCamera_g_aCameras[SITHCAMERA_EXTCAMERANUM].fov);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT,
        sithCamera_g_aCameras[SITHCAMERA_CINEMACAMERANUM].fov);
    TEST_ASSERT_TRUE(sithCamera_IsGameplayFOV(&sithCamera_g_aCameras[SITHCAMERA_EXTCAMERANUM]));
    TEST_ASSERT_FALSE(sithCamera_IsGameplayFOV(&sithCamera_g_aCameras[SITHCAMERA_CINEMACAMERANUM]));

    // A COG-set (authored) FOV keeps priority on the camera it changes.
    sithCamera_SetCameraFOV(&sithCamera_g_aCameras[SITHCAMERA_CINEMACAMERANUM], 70.0f);
    sithCamera_SetGameplayFOV(60.0f);
    TEST_ASSERT_EQUAL_FLOAT(70.0f, sithCamera_g_aCameras[SITHCAMERA_CINEMACAMERANUM].fov);
    TEST_ASSERT_EQUAL_FLOAT(60.0f, sithCamera_g_aCameras[SITHCAMERA_EXTCAMERANUM].fov);

    // 0 means the default, and the option stays inside its own range.
    sithCamera_SetGameplayFOV(200.0f);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_GAMEPLAYFOVMAX, sithCamera_GetGameplayFOV());
    sithCamera_SetGameplayFOV(10.0f);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_GAMEPLAYFOVMIN, sithCamera_GetGameplayFOV());
    sithCamera_SetGameplayFOV(0.0f);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT, sithCamera_GetGameplayFOV());
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT,
        sithCamera_g_aCameras[SITHCAMERA_EXTCAMERANUM].fov);
}

// Added: a running COG camera zoom owns the current camera's FOV.
TEST(sithCamera, TestCameraZoomActiveTracksRunningZoom)
{
    sithCameraTest_InitCamera(&sithCameraTest_aThings[0], NULL);
    sithCameraTest_camera.fov = 45.0f;
    sithCamera_g_pCurCamera   = &sithCameraTest_camera;

    sithAnimate_Startup();
    TEST_ASSERT_FALSE(sithAnimate_IsCameraZoomActive());

    SithAnimationSlot* pAnim = sithAnimate_CameraZoom(sithCamera_g_pCurCamera, 90.0f, 4.0f);
    TEST_ASSERT_NOT_NULL(pAnim);
    TEST_ASSERT_TRUE(sithAnimate_IsCameraZoomActive());

    sithAnimate_Stop(pAnim);
    TEST_ASSERT_FALSE(sithAnimate_IsCameraZoomActive());
}

// Added: the fix keeps VOL_Funicular.cog's reset from overwriting the volcano opening's running zoom.
TEST(sithCamera, TestInstantResetCameraFOVLeavesRunningZoomAlone)
{
    sithCameraTest_InitCamera(&sithCameraTest_aThings[0], NULL);
    sithCameraTest_camera.fov = 45.0f;
    sithCamera_g_pCurCamera   = &sithCameraTest_camera;

    sithAnimate_Startup();

    // No zoom running, so the instant reset still applies the default.
    sithCogExec_PushInt(&sithCameraTest_cog, 0);     // bInterp
    sithCogExec_PushFlex(&sithCameraTest_cog, 0.0f); // time
    sithCogFunctionThing_ResetCameraFOV(&sithCameraTest_cog);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT, sithCameraTest_camera.fov);

    // The same instant reset during a running zoom leaves the current FOV alone.
    sithCameraTest_camera.fov = 45.0f;
    SithAnimationSlot* pAnim = sithAnimate_CameraZoom(sithCamera_g_pCurCamera, 90.0f, 4.0f);
    TEST_ASSERT_NOT_NULL(pAnim);

    sithCogExec_PushInt(&sithCameraTest_cog, 0);
    sithCogExec_PushFlex(&sithCameraTest_cog, 0.0f);
    sithCogFunctionThing_ResetCameraFOV(&sithCameraTest_cog);
#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_EQUAL_FLOAT(45.0f, sithCameraTest_camera.fov);
#else
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT, sithCameraTest_camera.fov);
#endif

    // Once the zoom stops, the instant reset takes effect again.
    sithAnimate_Stop(pAnim);
    sithCogExec_PushInt(&sithCameraTest_cog, 0);
    sithCogExec_PushFlex(&sithCameraTest_cog, 0.0f);
    sithCogFunctionThing_ResetCameraFOV(&sithCameraTest_cog);
    TEST_ASSERT_EQUAL_FLOAT(SITHCAMERA_FOVDEFAULT, sithCameraTest_camera.fov);
}

// Added: after a level load or restore the first drawn frame can arrive before a tick gives the
// current camera a sector of the new world. Rendering it dereferenced the NULL sector and crashed;
// the camera must skip the frame instead.
TEST(sithCamera, TestRenderSceneSkipsCameraWithoutSector)
{
    sithCameraTest_InitCamera(&sithCameraTest_aThings[0], &sithCameraTest_aThings[1]);
    sithCameraTest_camera.pSector = NULL;
    sithCamera_g_pCurCamera       = &sithCameraTest_camera;

    // The test cannot observe the renderer itself; reaching the next line proves the no-sector
    // frame is skipped instead of dereferencing the NULL sector.
    sithCamera_RenderScene();

    TEST_ASSERT_NULL(sithCameraTest_camera.pSector);
}

TEST_GROUP_RUNNER(sithCamera)
{
    RUN_TEST_CASE(sithCamera, TestCinematicWithoutSecondaryFocusKeepsPosition);
    RUN_TEST_CASE(sithCamera, TestCinematicWithBothFocusesUpdatesPosition);
    RUN_TEST_CASE(sithCamera, TestGameplayFOVAppliesToGameplayCamerasOnly);
    RUN_TEST_CASE(sithCamera, TestCameraZoomActiveTracksRunningZoom);
    RUN_TEST_CASE(sithCamera, TestInstantResetCameraFOVLeavesRunningZoomAlone);
    RUN_TEST_CASE(sithCamera, TestRenderSceneSkipsCameraWithoutSector);
}
