// Added: tests of the widescreen fade-plate refit. The cases use the Canyon opening's measured camera
// and plates (measured 2026-11-30 from the scene's fade plate things), with the model's mesh bounds
// and no game assets: name matching, a plate that covers 4:3 but not 16:9, one below the view, one
// behind the camera and one turned so its back side faces the camera.
#include <unity_fixture.h>

#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <sith/Engine/sithRenderFadePlate.h>
#include <std/General/stdMath.h>

#include <float.h>
#include <string.h>

static void sithRenderFadePlateTest_SetupCamera(rdMatrix34* pCameraOrient)
{
    pCameraOrient->dvec = (rdVector3){ -1.733f, 0.787f, 5.111f };
    pCameraOrient->rvec = (rdVector3){ 0.625f, -0.781f, 0.0f };
    pCameraOrient->lvec = (rdVector3){ 0.662f, 0.530f, 0.530f };
    rdVector_Cross3(&pCameraOrient->uvec, &pCameraOrient->rvec, &pCameraOrient->lvec);
    rdVector_Normalize3Acc(&pCameraOrient->uvec);
}

static void sithRenderFadePlateTest_SetupPlate(
    rdMatrix34* pPlateOrient,
    const rdVector3* pPos,
    const rdVector3* pLVec,
    const rdVector3* pRVec)
{
    pPlateOrient->dvec = *pPos;
    pPlateOrient->lvec = *pLVec;
    pPlateOrient->rvec = *pRVec;
    rdVector_Cross3(&pPlateOrient->uvec, pRVec, pLVec);
    rdVector_Normalize3Acc(&pPlateOrient->uvec);
}

static void sithRenderFadePlateTest_SetupCanyonPlate(rdMatrix34* pPlateOrient)
{
    static const rdVector3 pos  = { -1.2967f, 1.1076f, 5.4722f };
    static const rdVector3 lvec = { -0.6143f, -0.5693f, -0.5458f };
    static const rdVector3 rvec = { -0.6772f, 0.7355f, -0.0050f };
    sithRenderFadePlateTest_SetupPlate(pPlateOrient, &pos, &lvec, &rvec);
}

static void sithRenderFadePlateTest_SetupMeshBounds(rdVector3* pMeshMin, rdVector3* pMeshMax)
{
    *pMeshMin = (rdVector3){ -0.2f, -0.0018f, -0.15f };
    *pMeshMax = (rdVector3){  0.2f,  0.0f,     0.15f };
}

// Project a placement's four quad corners at a canvas aspect the way rdCamera_PerspProject does:
// normalized screen x and y (y up) span -1..1. False when a corner is behind the camera.
static bool sithRenderFadePlateTest_ProjectBounds(
    const rdMatrix34* pPlacement,
    const rdVector3* pMeshMin,
    const rdVector3* pMeshMax,
    const rdMatrix34* pCameraOrient,
    float fovDeg,
    float canvasAspect,
    float* pOutMinX,
    float* pOutMaxX,
    float* pOutMinY,
    float* pOutMaxY)
{
    float minX = FLT_MAX;
    float maxX = -FLT_MAX;
    float minY = FLT_MAX;
    float maxY = -FLT_MAX;

    float tanHalf = stdMath_Tan(fovDeg * 0.5f);
    float meshY   = (pMeshMin->y + pMeshMax->y) * 0.5f;
    for ( int i = 0; i < 4; ++i )
    {
        rdVector3 local;
        local.x = ( i & 1 ) ? pMeshMax->x : pMeshMin->x;
        local.y = meshY;
        local.z = ( i & 2 ) ? pMeshMax->z : pMeshMin->z;

        rdVector3 corner;
        rdMatrix_TransformPoint34(&corner, &local, pPlacement);

        rdVector3 rel;
        rdVector_Sub3(&rel, &corner, &pCameraOrient->dvec);

        float viewX = rdVector_Dot3(&rel, &pCameraOrient->rvec);
        float viewY = rdVector_Dot3(&rel, &pCameraOrient->lvec);
        float viewZ = rdVector_Dot3(&rel, &pCameraOrient->uvec);
        if ( viewY <= 0.0f )
        {
            return false;
        }

        float denom = tanHalf * viewY;
        float x     = (RD_REF_APECTRATIO / canvasAspect) * viewX / denom;
        float y     = RD_REF_APECTRATIO * viewZ / denom;

        minX = J3DMIN(minX, x);
        maxX = J3DMAX(maxX, x);
        minY = J3DMIN(minY, y);
        maxY = J3DMAX(maxY, y);
    }

    *pOutMinX = minX;
    *pOutMaxX = maxX;
    *pOutMinY = minY;
    *pOutMaxY = maxY;
    return true;
}

TEST_GROUP(sithRenderFadePlate);

TEST_SETUP(sithRenderFadePlate)
{
}

TEST_TEAR_DOWN(sithRenderFadePlate)
{
}

TEST(sithRenderFadePlate, IsFadePlateModelMatchesOnlyTheFadePlateName)
{
    TEST_ASSERT_TRUE(sithRenderFadePlate_IsFadePlateModel("gen_fadeplate.3do"));
    TEST_ASSERT_TRUE(sithRenderFadePlate_IsFadePlateModel("GEN_FADEPLATE.3DO"));
    TEST_ASSERT_FALSE(sithRenderFadePlate_IsFadePlateModel("gen_fadeplate_b.3do"));
    TEST_ASSERT_FALSE(sithRenderFadePlate_IsFadePlateModel("cyn_plate_ij.3do"));
    TEST_ASSERT_FALSE(sithRenderFadePlate_IsFadePlateModel(""));
    TEST_ASSERT_FALSE(sithRenderFadePlate_IsFadePlateModel(NULL));
}

TEST(sithRenderFadePlate, CanyonPlateRefitsAndCoversTheWidescreenView)
{
    rdMatrix34 cameraOrient;
    rdMatrix34 plateOrient;
    rdVector3 meshMin, meshMax;
    sithRenderFadePlateTest_SetupCamera(&cameraOrient);
    sithRenderFadePlateTest_SetupCanyonPlate(&plateOrient);
    sithRenderFadePlateTest_SetupMeshBounds(&meshMin, &meshMax);

    rdMatrix34 placement;
    TEST_ASSERT_TRUE(sithRenderFadePlate_FitToView(&plateOrient, &meshMin, &meshMax, &cameraOrient,
        25.0f, 16.0f / 9.0f, 1.0f / 64.0f, &placement));

    // The plate sits 1.5 near planes in front of the camera; its mesh centre is the origin.
    float distance = 1.5f / 64.0f;
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, cameraOrient.dvec.x + cameraOrient.lvec.x * distance, placement.dvec.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, cameraOrient.dvec.y + cameraOrient.lvec.y * distance, placement.dvec.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, cameraOrient.dvec.z + cameraOrient.lvec.z * distance, placement.dvec.z);

    // The plate faced the camera, so the fitted one keeps lvec pointing at it.
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, -cameraOrient.lvec.x, placement.lvec.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, -cameraOrient.lvec.y, placement.lvec.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, -cameraOrient.lvec.z, placement.lvec.z);

    float minX, maxX, minY, maxY;
    TEST_ASSERT_TRUE(sithRenderFadePlateTest_ProjectBounds(&placement, &meshMin, &meshMax, &cameraOrient,
        25.0f, 16.0f / 9.0f, &minX, &maxX, &minY, &maxY));
    TEST_ASSERT_TRUE(minX <= -1.2f);
    TEST_ASSERT_TRUE(maxX >= 1.2f);
    TEST_ASSERT_TRUE(minY <= -1.2f);
    TEST_ASSERT_TRUE(maxY >= 1.2f);
}

TEST(sithRenderFadePlate, AFourThreeCanvasLeavesThePlateAlone)
{
    rdMatrix34 cameraOrient;
    rdMatrix34 plateOrient;
    rdVector3 meshMin, meshMax;
    sithRenderFadePlateTest_SetupCamera(&cameraOrient);
    sithRenderFadePlateTest_SetupCanyonPlate(&plateOrient);
    sithRenderFadePlateTest_SetupMeshBounds(&meshMin, &meshMax);

    rdMatrix34 sentinel;
    memset(&sentinel, 0x5A, sizeof(sentinel));
    rdMatrix34 placement = sentinel;
    TEST_ASSERT_FALSE(sithRenderFadePlate_FitToView(&plateOrient, &meshMin, &meshMax, &cameraOrient,
        25.0f, 4.0f / 3.0f, 1.0f / 64.0f, &placement));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &placement, sizeof(placement));
}

TEST(sithRenderFadePlate, APlateBelowTheViewDoesNotRefit)
{
    static const rdVector3 pos  = { -1.2367f, 1.1633f, 5.1966f };
    static const rdVector3 lvec = { -0.7333f, -0.6796f, 0.0f };
    static const rdVector3 rvec = { -0.6796f, 0.7333f, -0.0059f };

    rdMatrix34 cameraOrient;
    rdMatrix34 plateOrient;
    rdVector3 meshMin, meshMax;
    sithRenderFadePlateTest_SetupCamera(&cameraOrient);
    sithRenderFadePlateTest_SetupPlate(&plateOrient, &pos, &lvec, &rvec);
    sithRenderFadePlateTest_SetupMeshBounds(&meshMin, &meshMax);

    rdMatrix34 placement;
    TEST_ASSERT_FALSE(sithRenderFadePlate_FitToView(&plateOrient, &meshMin, &meshMax, &cameraOrient,
        25.0f, 16.0f / 9.0f, 1.0f / 64.0f, &placement));
}

TEST(sithRenderFadePlate, APlateBehindTheCameraDoesNotRefit)
{
    rdMatrix34 cameraOrient;
    rdMatrix34 plateOrient;
    rdVector3 meshMin, meshMax;
    sithRenderFadePlateTest_SetupCamera(&cameraOrient);
    sithRenderFadePlateTest_SetupCanyonPlate(&plateOrient);
    sithRenderFadePlateTest_SetupMeshBounds(&meshMin, &meshMax);

    plateOrient.dvec.x = cameraOrient.dvec.x - cameraOrient.lvec.x * 0.65f;
    plateOrient.dvec.y = cameraOrient.dvec.y - cameraOrient.lvec.y * 0.65f;
    plateOrient.dvec.z = cameraOrient.dvec.z - cameraOrient.lvec.z * 0.65f;

    rdMatrix34 placement;
    TEST_ASSERT_FALSE(sithRenderFadePlate_FitToView(&plateOrient, &meshMin, &meshMax, &cameraOrient,
        25.0f, 16.0f / 9.0f, 1.0f / 64.0f, &placement));
}

TEST(sithRenderFadePlate, ABackSidePlateKeepsItsSideTowardTheCamera)
{
    static const rdVector3 pos     = { -1.2967f, 1.1076f, 5.4722f };
    static const rdVector3 lvec    = { 0.6143f, 0.5693f, 0.5458f };
    static const rdVector3 rvec    = { -0.6772f, 0.7355f, -0.0050f };

    rdMatrix34 cameraOrient;
    rdMatrix34 plateOrient;
    rdVector3 meshMin, meshMax;
    sithRenderFadePlateTest_SetupCamera(&cameraOrient);
    sithRenderFadePlateTest_SetupPlate(&plateOrient, &pos, &lvec, &rvec);
    sithRenderFadePlateTest_SetupMeshBounds(&meshMin, &meshMax);

    rdMatrix34 placement;
    TEST_ASSERT_TRUE(sithRenderFadePlate_FitToView(&plateOrient, &meshMin, &meshMax, &cameraOrient,
        25.0f, 16.0f / 9.0f, 1.0f / 64.0f, &placement));

    // lvec pointed away from the camera, so the fitted plate still faces away.
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, cameraOrient.lvec.x, placement.lvec.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, cameraOrient.lvec.y, placement.lvec.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, cameraOrient.lvec.z, placement.lvec.z);
}

TEST_GROUP_RUNNER(sithRenderFadePlate)
{
    RUN_TEST_CASE(sithRenderFadePlate, IsFadePlateModelMatchesOnlyTheFadePlateName);
    RUN_TEST_CASE(sithRenderFadePlate, CanyonPlateRefitsAndCoversTheWidescreenView);
    RUN_TEST_CASE(sithRenderFadePlate, AFourThreeCanvasLeavesThePlateAlone);
    RUN_TEST_CASE(sithRenderFadePlate, APlateBelowTheViewDoesNotRefit);
    RUN_TEST_CASE(sithRenderFadePlate, APlateBehindTheCameraDoesNotRefit);
    RUN_TEST_CASE(sithRenderFadePlate, ABackSidePlateKeepsItsSideTowardTheCamera);
}
