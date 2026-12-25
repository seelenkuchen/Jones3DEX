#include "rdParticleTestHost.h"

#include <unity_fixture.h>
#include <j3dcore/Tests/j3dTest.h>

#include <rdroid/Engine/rdClip.h>
#include <rdroid/Engine/rdQClip.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdParticle.h>
#include <rdroid/Primitives/rdParticleEffect.h>
#include <rdroid/Primitives/rdParticleEffectDraw.h>
#include <rdroid/Raster/rdCache.h>

#include <sith/World/sithWorld.h>

#include <std/General/std.h>
#include <std/General/stdUtil.h>

#include <stdlib.h>
#include <string.h>

tHostServices* rdParticleTest_pHS;
rdCamera* rdParticleTest_pCamera;
rdMatrix34 rdParticleTest_cameraMatrix;
rdRoidFlags rdParticleTest_renderOptions;

SithWorld* sithWorld_g_pCurrentWorld;

TEST_GROUP(rdParticle);

typedef struct sRdParticleTestFace
{
    rdFaceFlags flags;
    rdLightMode lightingMode;
    size_t numVertices;
    rdMaterial* pMaterial;
    int32_t matCelNum;
    rdVector4 extraLight;
    rdVector4 aVertIntensities[4];
    StdVertexTL aVertices[4];
} RdParticleTestFace;

static RdParticleTestFace rdParticleTest_aProcFaces[256];
static size_t rdParticleTest_numProcFaces;
static RdParticleTestFace rdParticleTest_aAlphaFaces[256];
static size_t rdParticleTest_numAlphaFaces;
static rdCacheProcEntry rdParticleTest_scratch;
static StdVertexTL rdParticleTest_aScratchVerts[4];
static rdVector4 rdParticleTest_aScratchIntensities[4];
static bool rdParticleTest_bProcEntryNull;
static bool rdParticleTest_bFrustumInside;

static SithWorld rdParticleTest_world;
static rdCamera rdParticleTest_camera;
static rdClipFrustum rdParticleTest_frustum;

static void* J3DAPI rdParticleTest_Malloc(size_t size)
{
    return malloc(size);
}

static void J3DAPI rdParticleTest_Free(void* pData)
{
    free(pData);
}

static void* J3DAPI rdParticleTest_Realloc(void* pData, size_t size)
{
    return realloc(pData, size);
}

static void rdParticleTest_ResetFaces(void)
{
    rdParticleTest_numProcFaces  = 0;
    rdParticleTest_numAlphaFaces = 0;
    rdParticleTest_bProcEntryNull = false;
    rdParticleTest_bFrustumInside = true;
}

static rdCacheProcEntry* rdParticleTest_BeginEntry(void)
{
    if ( rdParticleTest_bProcEntryNull )
    {
        return NULL;
    }

    memset(&rdParticleTest_scratch, 0, sizeof(rdParticleTest_scratch));
    rdParticleTest_scratch.aVertices        = rdParticleTest_aScratchVerts;
    rdParticleTest_scratch.aVertIntensities = rdParticleTest_aScratchIntensities;
    return &rdParticleTest_scratch;
}

rdCacheProcEntry* rdParticleTest_GetProcEntry(void)
{
    return rdParticleTest_BeginEntry();
}

rdCacheProcEntry* rdParticleTest_GetAlphaProcEntry(void)
{
    return rdParticleTest_BeginEntry();
}

static void rdParticleTest_RecordFace(RdParticleTestFace* pDst, size_t numVertices)
{
    pDst->flags        = rdParticleTest_scratch.flags;
    pDst->lightingMode = rdParticleTest_scratch.lightingMode;
    pDst->numVertices  = numVertices;
    pDst->pMaterial    = rdParticleTest_scratch.pMaterial;
    pDst->matCelNum    = rdParticleTest_scratch.matCelNum;
    pDst->extraLight   = rdParticleTest_scratch.extraLight;
    for ( size_t i = 0; i < STD_ARRAYLEN(pDst->aVertIntensities); ++i )
    {
        pDst->aVertIntensities[i] = rdParticleTest_scratch.aVertIntensities[i];
        pDst->aVertices[i]        = rdParticleTest_scratch.aVertices[i];
    }
}

void J3DAPI rdParticleTest_AddProcFace(size_t numVertices)
{
    TEST_ASSERT_TRUE(rdParticleTest_numProcFaces < STD_ARRAYLEN(rdParticleTest_aProcFaces));
    rdParticleTest_RecordFace(&rdParticleTest_aProcFaces[rdParticleTest_numProcFaces++], numVertices);
}

void J3DAPI rdParticleTest_AddAlphaProcFace(size_t numVertices)
{
    TEST_ASSERT_TRUE(rdParticleTest_numAlphaFaces < STD_ARRAYLEN(rdParticleTest_aAlphaFaces));
    rdParticleTest_RecordFace(&rdParticleTest_aAlphaFaces[rdParticleTest_numAlphaFaces++], numVertices);
}

size_t J3DAPI rdParticleTest_VerticesInFrustrum(const rdClipFrustum* pFrustum, const rdVector3* aVertices, size_t numVertices)
{
    (void)pFrustum;
    (void)aVertices;
    return rdParticleTest_bFrustumInside ? numVertices : 0u;
}

void J3DAPI rdParticleTest_VerticesToPlane(rdCacheProcEntry* pProcFace, const rdVector3* aVerts,
    const rdVector2* aTexVerts, size_t numVerts)
{
    for ( size_t i = 0; i < numVerts && i < STD_ARRAYLEN(rdParticleTest_aScratchVerts); ++i )
    {
        pProcFace->aVertices[i].sx = aVerts[i].x;
        pProcFace->aVertices[i].sy = aVerts[i].y;
        pProcFace->aVertices[i].sz = aVerts[i].z;
        pProcFace->aVertices[i].tu = aTexVerts[i].x;
        pProcFace->aVertices[i].tv = aTexVerts[i].y;
    }
}

TEST_SETUP(rdParticle)
{
    J3DTest_Startup();
    J3DTest_BindHostServicesGlobal(rdroid_g_pHS_ADDR);
    J3DTest_BindHostServicesGlobal((uintptr_t)&std_g_pHS);

    tHostServices* pHS = J3DTest_GetHostServices();
    pHS->pMalloc  = rdParticleTest_Malloc;
    pHS->pFree    = rdParticleTest_Free;
    pHS->pRealloc = rdParticleTest_Realloc;

    memset(&rdParticleTest_world, 0, sizeof(rdParticleTest_world));
    rdParticleTest_world.fog.bEnabled = 1;
    sithWorld_g_pCurrentWorld = &rdParticleTest_world;

    memset(&rdParticleTest_frustum, 0, sizeof(rdParticleTest_frustum));
    rdParticleTest_frustum.nearPlane = 1.0f;
    rdParticleTest_frustum.farPlane  = 100.0f;

    memset(&rdParticleTest_camera, 0, sizeof(rdParticleTest_camera));
    rdParticleTest_camera.viewMatrix = (rdMatrix34){
        { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }
    };
    rdParticleTest_camera.ambientLight = (rdVector4){ 1.0f, 1.0f, 1.0f, 1.0f };
    rdParticleTest_camera.pFrustum     = &rdParticleTest_frustum;
    rdParticleTest_pCamera             = &rdParticleTest_camera;
    rdParticleTest_cameraMatrix        = rdParticleTest_camera.viewMatrix;
    rdParticleTest_renderOptions       = RDROID_USE_AMBIENT_CAMERA_LIGHT;

    rdParticleTest_ResetFaces();
}

TEST_TEAR_DOWN(rdParticle)
{
    rdParticle_SetEffectEnabled(false);
    sithWorld_g_pCurrentWorld = NULL;
    rdParticleTest_pCamera    = NULL;
    TEST_ASSERT_EQUAL_INT(0, J3DTest_GetAssertCount());
    J3DTest_Shutdown();
}

static void rdParticleTest_InitCloud(rdParticle* pCloud, size_t numVertices, rdLightMode lightingMode)
{
    memset(pCloud, 0, sizeof(*pCloud));
    TEST_ASSERT_EQUAL_INT(0, rdParticle_NewEntry(pCloud, numVertices, 2.0f, NULL, lightingMode));
    for ( size_t i = 0; i < numVertices; ++i )
    {
        pCloud->aVerticies[i] = (rdVector3){ (float)i, 0.5f * (float)i, -1.0f * (float)i };
        pCloud->aVertMatCelNums[i] = (int)i;
        pCloud->aExtraLights[i]    = (rdVector4){ 0.25f, 0.5f, 0.75f, 1.0f };
    }
    pCloud->radius = 5.0f;
}

TEST(rdParticle, EffectEnabledDefaultsOffAndRoundTrips)
{
    TEST_ASSERT_FALSE(rdParticle_IsEffectEnabled());
    rdParticle_SetEffectEnabled(true);
    TEST_ASSERT_TRUE(rdParticle_IsEffectEnabled());
    rdParticle_SetEffectEnabled(false);
    TEST_ASSERT_FALSE(rdParticle_IsEffectEnabled());
}

TEST(rdParticle, EffectIsActiveOnlyWithOptionEffectFlagAndPositiveLife)
{
    rdParticle cloud;
    memset(&cloud, 0, sizeof(cloud));
    cloud.bEffect       = true;
    cloud.secEffectLife = 1.0f;

    TEST_ASSERT_FALSE(rdParticleEffect_IsActive(NULL));

    rdParticle_SetEffectEnabled(false);
    TEST_ASSERT_FALSE(rdParticleEffect_IsActive(&cloud));

    rdParticle_SetEffectEnabled(true);
    TEST_ASSERT_TRUE(rdParticleEffect_IsActive(&cloud));

    cloud.secEffectLife = 0.0f;
    TEST_ASSERT_FALSE(rdParticleEffect_IsActive(&cloud));
    cloud.secEffectLife = -1.0f;
    TEST_ASSERT_FALSE(rdParticleEffect_IsActive(&cloud));
    cloud.secEffectLife = 1.0f;
    cloud.bEffect       = false;
    TEST_ASSERT_FALSE(rdParticleEffect_IsActive(&cloud));
}

TEST(rdParticle, DrawRadiusIsReachPlusHalfDiagonalOrCloudRadius)
{
    rdParticle cloud;
    memset(&cloud, 0, sizeof(cloud));
    cloud.radius        = 3.0f;
    cloud.size          = 1.0f;
    cloud.bEffect       = true;
    cloud.secEffectLife = 1.0f;
    cloud.secEffectAge  = 1.0f;
    cloud.effectStyle.motion      = RDPARTICLE_MOTION_DRIFT;
    cloud.effectStyle.minRadius   = 0.0f;
    cloud.effectStyle.maxRadius   = 1.0f;
    cloud.effectStyle.swayRadius  = 0.5f;
    cloud.effectStyle.minSize     = 0.5f;
    cloud.effectStyle.maxSize     = 2.0f;
    cloud.effectStyle.aSizeCurve[0] = 1.0f;
    cloud.effectStyle.aSizeCurve[1] = 2.0f;
    cloud.effectStyle.aSizeCurve[2] = 3.0f;
    cloud.effectStyle.aSizeCurve[3] = 4.0f;

    TEST_ASSERT_EQUAL_FLOAT(0.0f, rdParticleEffect_GetDrawRadius(NULL));

    // Not active: only the cloud's own radius.
    rdParticle_SetEffectEnabled(false);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, rdParticleEffect_GetDrawRadius(&cloud));
    rdParticle_SetEffectEnabled(true);
    cloud.secEffectLife = 0.0f;
    TEST_ASSERT_EQUAL_FLOAT(3.0f, rdParticleEffect_GetDrawRadius(&cloud));
    cloud.bEffect = false;
    cloud.secEffectLife = 1.0f;
    TEST_ASSERT_EQUAL_FLOAT(3.0f, rdParticleEffect_GetDrawRadius(&cloud));

    // Active: reach plus the biggest flake half diagonal.
    cloud.bEffect = true;
    const float reach = rdParticleEffect_GetReach(&cloud.effectStyle, cloud.secEffectAge);
    const float expected = reach + (cloud.size * 2.0f * 4.0f) * 0.70710678f;
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, expected, rdParticleEffect_GetDrawRadius(&cloud));
    TEST_ASSERT_TRUE(rdParticleEffect_GetDrawRadius(&cloud) > cloud.radius);

    // A cloud whose own radius is larger keeps its radius.
    cloud.radius = 100.0f;
    TEST_ASSERT_EQUAL_FLOAT(100.0f, rdParticleEffect_GetDrawRadius(&cloud));
}

TEST(rdParticle, NewEntryAndDuplicateKeepEffectFields)
{
    rdParticle cloud;
    memset(&cloud, 0xA5, sizeof(cloud));
    TEST_ASSERT_EQUAL_INT(0, rdParticle_NewEntry(&cloud, 2u, 2.0f, NULL, RD_LIGHTING_NONE));

    rdParticleStyle zeroStyle;
    memset(&zeroStyle, 0, sizeof(zeroStyle));
    TEST_ASSERT_FALSE(cloud.bEffect);
    TEST_ASSERT_EQUAL_MEMORY(&zeroStyle, &cloud.effectStyle, sizeof(zeroStyle));
    TEST_ASSERT_EQUAL_UINT32(0u, cloud.effectSeed);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, cloud.secEffectAge);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, cloud.secEffectLife);
    TEST_ASSERT_EQUAL_UINT32(0u, cloud.msecBorn);

    cloud.bEffect          = true;
    cloud.effectStyle.motion     = RDPARTICLE_MOTION_BURST;
    cloud.effectStyle.countScale = 3.0f;
    cloud.effectStyle.maxRadius  = 4.0f;
    cloud.effectSeed       = 77u;
    cloud.secEffectAge     = 1.25f;
    cloud.secEffectLife    = 2.75f;
    cloud.msecBorn         = 1234u;

    rdParticle* pCopy = rdParticle_Duplicate(&cloud);
    TEST_ASSERT_NOT_NULL(pCopy);
    TEST_ASSERT_TRUE(pCopy->bEffect);
    TEST_ASSERT_EQUAL_MEMORY(&cloud.effectStyle, &pCopy->effectStyle, sizeof(cloud.effectStyle));
    TEST_ASSERT_EQUAL_UINT32(77u, pCopy->effectSeed);
    TEST_ASSERT_EQUAL_FLOAT(1.25f, pCopy->secEffectAge);
    TEST_ASSERT_EQUAL_FLOAT(2.75f, pCopy->secEffectLife);
    TEST_ASSERT_EQUAL_UINT32(1234u, pCopy->msecBorn);

    rdParticle_Free(pCopy);
    rdParticle_FreeEntry(&cloud);
}

TEST(rdParticle, OptionOffDrawsTheClassicFacesUnchanged)
{
    rdParticle cloud;
    rdParticleTest_InitCloud(&cloud, 2u, RD_LIGHTING_GOURAUD);
    cloud.bEffect = true;
    cloud.effectStyle.countScale = 2.0f;
    cloud.effectStyle.minRadius  = 1.0f;
    cloud.effectStyle.maxRadius  = 1.0f;
    cloud.effectStyle.minLife    = 1.0f;
    cloud.effectStyle.maxLife    = 1.0f;
    cloud.effectStyle.minSize    = 1.0f;
    cloud.effectStyle.maxSize    = 1.0f;
    for ( size_t i = 0; i < 4u; ++i )
    {
        cloud.effectStyle.aSizeCurve[i] = 1.0f;
        cloud.effectStyle.aColorCurve[i] = (rdVector4){ 1.0f, 1.0f, 1.0f, 1.0f };
    }
    cloud.effectSeed    = 12u;
    cloud.secEffectAge  = 0.1f;
    cloud.secEffectLife = 1.0f;

    rdThing thing;
    memset(&thing, 0, sizeof(thing));
    thing.type            = RD_THING_PARTICLE;
    thing.data.pParticle  = &cloud;
    thing.frustumCull     = RDFRUSTUMCULL_INSIDE;

    rdMatrix34 orient = {
        { 0.0f, 1.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 2.0f, 3.0f }
    };

    rdParticle_SetEffectEnabled(false);
    rdParticleTest_ResetFaces();
    TEST_ASSERT_EQUAL_INT(1, rdParticle_Draw(&thing, &orient));
    const size_t numWithEffectFields = rdParticleTest_numProcFaces;
    TEST_ASSERT_EQUAL_size_t(2u, numWithEffectFields);
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleTest_numAlphaFaces);
    RdParticleTestFace aWithEffectFields[2];
    memcpy(aWithEffectFields, rdParticleTest_aProcFaces, sizeof(aWithEffectFields));

    cloud.bEffect = false;
    rdParticleTest_ResetFaces();
    TEST_ASSERT_EQUAL_INT(1, rdParticle_Draw(&thing, &orient));
    TEST_ASSERT_EQUAL_size_t(numWithEffectFields, rdParticleTest_numProcFaces);
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleTest_numAlphaFaces);
    TEST_ASSERT_EQUAL_MEMORY(aWithEffectFields, rdParticleTest_aProcFaces,
        numWithEffectFields * sizeof(RdParticleTestFace));

    rdParticle_FreeEntry(&cloud);
}

TEST(rdParticle, EffectDrawsCountMinusDeadWithCurveColorAndAlpha)
{
    rdParticle cloud;
    rdParticleTest_InitCloud(&cloud, 3u, RD_LIGHTING_NONE);
    cloud.aVertMatCelNums[0] = 2;
    cloud.aVertMatCelNums[1] = 5;
    cloud.aVertMatCelNums[2] = 7;

    rdParticleStyle style = { 0 };
    style.motion       = RDPARTICLE_MOTION_DRIFT;
    style.countScale   = 2.0f;
    style.minRadius    = 0.0f;
    style.maxRadius    = 1.0f;
    style.swayRadius   = 0.1f;
    style.swayRate     = 0.2f;
    style.minLife      = 0.1f;
    style.maxLife      = 0.9f;
    style.minSize      = 0.5f;
    style.maxSize      = 1.5f;
    for ( size_t i = 0; i < 4u; ++i )
    {
        style.aSizeCurve[i] = 1.0f;
    }
    style.aColorCurve[0] = (rdVector4){ 1.0f, 0.0f, 0.0f, 0.0f };
    style.aColorCurve[1] = (rdVector4){ 0.0f, 1.0f, 0.0f, 0.5f };
    style.aColorCurve[2] = (rdVector4){ 0.0f, 0.0f, 1.0f, 1.0f };
    style.aColorCurve[3] = (rdVector4){ 1.0f, 1.0f, 0.0f, 0.5f };

    cloud.bEffect       = true;
    cloud.effectStyle   = style;
    cloud.effectSeed    = 77u;
    cloud.secEffectAge  = 1.0f;
    cloud.secEffectLife = 2.0f;

    rdThing thing;
    memset(&thing, 0, sizeof(thing));
    thing.type           = RD_THING_PARTICLE;
    thing.data.pParticle = &cloud;
    thing.frustumCull    = RDFRUSTUMCULL_INSIDE;

    // A rotated placement: only its translation may offset the world-space particle positions.
    rdMatrix34 orient = {
        { 0.0f, 1.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 10.0f, 20.0f, 30.0f }
    };

    const size_t count = rdParticleEffect_GetCount(&style, cloud.numVertices);
    TEST_ASSERT_EQUAL_size_t(6u, count);

    rdParticle_SetEffectEnabled(true);
    rdParticleTest_ResetFaces();
    TEST_ASSERT_EQUAL_INT(1, rdParticle_Draw(&thing, &orient));
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleTest_numProcFaces);

    size_t faceNum = 0;
    for ( size_t index = 0; index < count; ++index )
    {
        rdParticleState state;
        if ( !rdParticleEffect_Evaluate(&style, cloud.effectSeed, index, cloud.size,
            cloud.secEffectAge, cloud.secEffectLife, &state) )
        {
            continue;
        }

        TEST_ASSERT_TRUE(faceNum < rdParticleTest_numAlphaFaces);
        const RdParticleTestFace* pFace = &rdParticleTest_aAlphaFaces[faceNum++];

        TEST_ASSERT_EQUAL_INT(RD_LIGHTING_LIT, pFace->lightingMode);
        TEST_ASSERT_EQUAL_size_t(4u, pFace->numVertices);
        TEST_ASSERT_EQUAL_INT(cloud.aVertMatCelNums[index % cloud.numVertices], pFace->matCelNum);
        TEST_ASSERT_EQUAL_HEX32(
            RD_FF_FOG_ENABLED | RD_FF_TEX_CLAMP_Y | RD_FF_TEX_CLAMP_X | RD_FF_TEX_TRANSLUCENT | RD_FF_ZWRITE_DISABLED,
            pFace->flags);

        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.red, pFace->extraLight.red);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.green, pFace->extraLight.green);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.blue, pFace->extraLight.blue);
        for ( size_t vertexNum = 0; vertexNum < 4u; ++vertexNum )
        {
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.alpha, pFace->aVertIntensities[vertexNum].alpha);
        }

        const float cx = orient.dvec.x + state.pos.x;
        const float cy = orient.dvec.y + state.pos.y;
        const float cz = orient.dvec.z + state.pos.z;
        const float half = state.size * 0.5f;
        const rdVector3 aExpected[4] = {
            { cx - half, cy, cz - half },
            { cx + half, cy, cz - half },
            { cx + half, cy, cz + half },
            { cx - half, cy, cz + half },
        };
        const rdVector2 aExpectedTex[4] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
        for ( size_t vertexNum = 0; vertexNum < 4u; ++vertexNum )
        {
            TEST_ASSERT_FLOAT_WITHIN(1e-4f, aExpected[vertexNum].x, pFace->aVertices[vertexNum].sx);
            TEST_ASSERT_FLOAT_WITHIN(1e-4f, aExpected[vertexNum].y, pFace->aVertices[vertexNum].sy);
            TEST_ASSERT_FLOAT_WITHIN(1e-4f, aExpected[vertexNum].z, pFace->aVertices[vertexNum].sz);
            TEST_ASSERT_FLOAT_WITHIN(1e-6f, aExpectedTex[vertexNum].x, pFace->aVertices[vertexNum].tu);
            TEST_ASSERT_FLOAT_WITHIN(1e-6f, aExpectedTex[vertexNum].y, pFace->aVertices[vertexNum].tv);
        }
    }

    TEST_ASSERT_TRUE(faceNum > 0u);
    TEST_ASSERT_TRUE(faceNum < count);
    TEST_ASSERT_EQUAL_size_t(faceNum, rdParticleTest_numAlphaFaces);

    // With fog disabled the face drops the fog flag.
    rdParticleTest_world.fog.bEnabled = 0;
    rdParticleTest_ResetFaces();
    TEST_ASSERT_EQUAL_INT(1, rdParticle_Draw(&thing, &orient));
    TEST_ASSERT_EQUAL_size_t(faceNum, rdParticleTest_numAlphaFaces);
    TEST_ASSERT_EQUAL_HEX32(0u, rdParticleTest_aAlphaFaces[0].flags & RD_FF_FOG_ENABLED);

    // A non-NONE cloud mode multiplies the flake colour by the camera ambient light, not alpha.
    cloud.lightningMode = RD_LIGHTING_GOURAUD;
    rdParticleTest_camera.ambientLight = (rdVector4){ 0.5f, 0.25f, 0.75f, 0.9f };
    rdParticleTest_ResetFaces();
    TEST_ASSERT_EQUAL_INT(1, rdParticle_Draw(&thing, &orient));
    TEST_ASSERT_EQUAL_size_t(faceNum, rdParticleTest_numAlphaFaces);
    for ( size_t index = 0, outIndex = 0; index < count; ++index )
    {
        rdParticleState state;
        if ( !rdParticleEffect_Evaluate(&style, cloud.effectSeed, index, cloud.size,
            cloud.secEffectAge, cloud.secEffectLife, &state) )
        {
            continue;
        }

        const RdParticleTestFace* pFace = &rdParticleTest_aAlphaFaces[outIndex++];
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.red * 0.5f, pFace->extraLight.red);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.green * 0.25f, pFace->extraLight.green);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.blue * 0.75f, pFace->extraLight.blue);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.alpha, pFace->aVertIntensities[0].alpha);
    }
    cloud.lightningMode = RD_LIGHTING_NONE;

    // A particle rejected by the all-corners frustum test is skipped.
    rdParticleTest_ResetFaces();
    rdParticleTest_bFrustumInside = false;
    TEST_ASSERT_EQUAL_INT(1, rdParticle_Draw(&thing, &orient));
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleTest_numAlphaFaces);

    // A full cache stops the draw with 0, like the classic path.
    rdParticleTest_world.fog.bEnabled = 1;
    rdParticleTest_ResetFaces();
    rdParticleTest_bProcEntryNull = true;
    TEST_ASSERT_EQUAL_INT(0, rdParticle_Draw(&thing, &orient));
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleTest_numAlphaFaces);

    rdParticle_FreeEntry(&cloud);
}

TEST(rdParticle, NearBoxWrapsFlakesAroundCameraKeepsEveryFourthAndAppliesAlpha)
{
    rdParticle cloud;
    rdParticleTest_InitCloud(&cloud, 1u, RD_LIGHTING_NONE);

    rdParticleStyle style = { 0 };
    style.motion       = RDPARTICLE_MOTION_DRIFT;
    style.countScale   = 32.0f;
    style.minRadius    = 0.0f;
    style.maxRadius    = 9.5f;
    style.swayRadius   = 0.0f;
    style.swayRate     = 0.0f;
    style.minLife      = 1.0f;
    style.maxLife      = 1.0f;
    style.minSize      = 1.0f;
    style.maxSize      = 1.0f;
    style.nearBox      = 2.0f;
    for ( size_t i = 0; i < 4u; ++i )
    {
        style.aSizeCurve[i] = 1.0f;
        style.aColorCurve[i] = (rdVector4){ 1.0f, 1.0f, 1.0f, 1.0f };
    }

    cloud.bEffect       = true;
    cloud.effectStyle   = style;
    cloud.effectSeed    = 1234u;
    cloud.secEffectAge  = 0.5f;
    cloud.secEffectLife = 1.0f;
    cloud.size          = 1.0f;

    rdThing thing;
    memset(&thing, 0, sizeof(thing));
    thing.type           = RD_THING_PARTICLE;
    thing.data.pParticle = &cloud;
    thing.frustumCull    = RDFRUSTUMCULL_INSIDE;

    rdMatrix34 orient = {
        { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }
    };

    // Camera at world (10, 0, 0): its view translation is the negative of that.
    const rdVector3 cameraPos = { 10.0f, 0.0f, 0.0f };
    rdParticleTest_camera.viewMatrix = (rdMatrix34){
        { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { -10.0f, 0.0f, 0.0f }
    };
    rdParticleTest_cameraMatrix = rdParticleTest_camera.viewMatrix;

    rdParticle_SetEffectEnabled(true);
    rdParticleTest_ResetFaces();
    TEST_ASSERT_EQUAL_INT(1, rdParticle_Draw(&thing, &orient));

    const size_t count = rdParticleEffect_GetCount(&style, cloud.numVertices);
    TEST_ASSERT_EQUAL_size_t(32u, count);

    size_t faceNum = 0;
    bool bSawWrappedMove = false;
    bool bSawSkipped = false;
    bool bSawKept = false;
    for ( size_t index = 0; index < count; ++index )
    {
        rdParticleState state;
        if ( !rdParticleEffect_Evaluate(&style, cloud.effectSeed, index, cloud.size,
            cloud.secEffectAge, cloud.secEffectLife, &state) )
        {
            continue;
        }

        rdVector3 drawnPos = state.pos;
        float nearAlpha = 1.0f;
        if ( index % 4u != 0u )
        {
            const float boxSize = style.nearBox;
            float relX = state.pos.x - cameraPos.x;
            float relY = state.pos.y - cameraPos.y;
            float relZ = state.pos.z - cameraPos.z;
            relX -= boxSize * floorf(relX / boxSize + 0.5f);
            relY -= boxSize * floorf(relY / boxSize + 0.5f);
            relZ -= boxSize * floorf(relZ / boxSize + 0.5f);
            drawnPos.x = cameraPos.x + relX;
            drawnPos.y = cameraPos.y + relY;
            drawnPos.z = cameraPos.z + relZ;
            if ( fabsf(drawnPos.x - state.pos.x) > 1e-4f
                || fabsf(drawnPos.y - state.pos.y) > 1e-4f
                || fabsf(drawnPos.z - state.pos.z) > 1e-4f )
            {
                bSawWrappedMove = true;
            }

            const float distX = drawnPos.x;
            const float distY = drawnPos.y;
            const float distZ = drawnPos.z;
            if ( sqrtf(distX * distX + distY * distY + distZ * distZ) > style.maxRadius )
            {
                bSawSkipped = true;
                continue;
            }

            const float halfBox = boxSize * 0.5f;
            float edge = fmaxf(fabsf(relX) / halfBox, fmaxf(fabsf(relY) / halfBox, fabsf(relZ) / halfBox));
            if ( edge > 1.0f )
            {
                edge = 1.0f;
            }
            nearAlpha = (1.0f - edge) * 4.0f;
            if ( nearAlpha > 1.0f )
            {
                nearAlpha = 1.0f;
            }
            else if ( nearAlpha < 0.0f )
            {
                nearAlpha = 0.0f;
            }
            if ( nearAlpha <= 0.0f )
            {
                bSawSkipped = true;
                continue;
            }
        }
        else
        {
            bSawKept = true;
        }

        TEST_ASSERT_TRUE(faceNum < rdParticleTest_numAlphaFaces);
        const RdParticleTestFace* pFace = &rdParticleTest_aAlphaFaces[faceNum++];
        const float half = state.size * 0.5f;
        // The face vertices are in view space; this test's view matrix only translates x by -10.
        const float viewX = drawnPos.x - cameraPos.x;
        const rdVector3 aExpected[4] = {
            { viewX - half, drawnPos.y, drawnPos.z - half },
            { viewX + half, drawnPos.y, drawnPos.z - half },
            { viewX + half, drawnPos.y, drawnPos.z + half },
            { viewX - half, drawnPos.y, drawnPos.z + half },
        };
        for ( size_t vertexNum = 0; vertexNum < 4u; ++vertexNum )
        {
            TEST_ASSERT_FLOAT_WITHIN(1e-4f, aExpected[vertexNum].x, pFace->aVertices[vertexNum].sx);
            TEST_ASSERT_FLOAT_WITHIN(1e-4f, aExpected[vertexNum].y, pFace->aVertices[vertexNum].sy);
            TEST_ASSERT_FLOAT_WITHIN(1e-4f, aExpected[vertexNum].z, pFace->aVertices[vertexNum].sz);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.alpha * nearAlpha,
                pFace->aVertIntensities[vertexNum].alpha);
        }
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.red, pFace->extraLight.red);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.green, pFace->extraLight.green);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, state.color.blue, pFace->extraLight.blue);
    }

    TEST_ASSERT_EQUAL_size_t(faceNum, rdParticleTest_numAlphaFaces);
    TEST_ASSERT_EQUAL_size_t(0u, rdParticleTest_numProcFaces);
    TEST_ASSERT_TRUE(bSawWrappedMove);
    TEST_ASSERT_TRUE(bSawSkipped);
    TEST_ASSERT_TRUE(bSawKept);

    rdParticle_FreeEntry(&cloud);
}

TEST_GROUP_RUNNER(rdParticle)
{
    RUN_TEST_CASE(rdParticle, EffectEnabledDefaultsOffAndRoundTrips);
    RUN_TEST_CASE(rdParticle, EffectIsActiveOnlyWithOptionEffectFlagAndPositiveLife);
    RUN_TEST_CASE(rdParticle, DrawRadiusIsReachPlusHalfDiagonalOrCloudRadius);
    RUN_TEST_CASE(rdParticle, NewEntryAndDuplicateKeepEffectFields);
    RUN_TEST_CASE(rdParticle, OptionOffDrawsTheClassicFacesUnchanged);
    RUN_TEST_CASE(rdParticle, EffectDrawsCountMinusDeadWithCurveColorAndAlpha);
    RUN_TEST_CASE(rdParticle, NearBoxWrapsFlakesAroundCameraKeepsEveryFourthAndAppliesAlpha);
}

static void rdParticleTest_RunAll(void)
{
    RUN_TEST_GROUP(rdParticle);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, rdParticleTest_RunAll);
}
