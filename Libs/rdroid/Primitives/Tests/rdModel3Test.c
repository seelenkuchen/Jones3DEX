#include "rdModel3TestHost.h"

#include <unity_fixture.h>
#include <j3dcore/Tests/j3dTest.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdModel3.h>
#include <rdroid/Primitives/rdModel3Flame.h>
#include <rdroid/Primitives/rdSprite.h>
#include <rdroid/Raster/rdCache.h>
#include <rdroid/Engine/rdClip.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

extern rdMatrix34 rdSprite_aView;

// Added: rdroid's sprites, particles and polylines read sith's current world; this executable does
// not link sith, and the model draws here never reach them.
struct sSithWorld* sithWorld_g_pCurrentWorld = NULL;

tHostServices* rdModel3Test_pHS;
rdCamera* rdModel3Test_pCamera;
rdMatrix34 rdModel3Test_cameraMatrix;
rdMatrix34 rdModel3Test_identity = { {1,0,0}, {0,1,0}, {0,0,1}, {0,0,0} };
rdRoidFlags rdModel3Test_renderOptions;
rdLightMode rdModel3Test_lightingMode;
int rdModel3Test_numDrawnFaces;
int rdModel3Test_numDrawnAlphaFaces;

static rdCamera rdModel3Test_camera;
static rdModel3Mesh rdModel3Test_mesh;
static rdFace rdModel3Test_aFaces[6];
static rdVector3 rdModel3Test_aVertices[8];
static rdVector3 rdModel3Test_aBigVertices[RDMODEL3_MAX_VERTICES + 1];
static int rdModel3Test_aIndices[6][4] = {
    {1,3,7,5}, {0,4,6,2}, {2,6,7,3}, {0,1,5,4}, {4,5,7,6}, {0,2,3,1}
};
static const rdVector3 rdModel3Test_aNormals[6] = {
    {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}
};
static rdModel3DrawFaceFunc rdModel3Test_pfPreviousDraw;
static rdCacheProcEntry rdModel3Test_aQueuedFaces[64];
static rdVector4 rdModel3Test_aQueuedLights[64][4];
static StdVertexTL rdModel3Test_aQueuedVertices[64][4]; // Altered: the fork's vertex type, was D3DTLVERTEX
static size_t rdModel3Test_numQueuedFaces;
static int rdModel3Test_bClipFace;
static rdModel3 rdModel3Test_model;
static rdModel3HNode rdModel3Test_node;
static rdThing rdModel3Test_thing;
static rdMatrix34 rdModel3Test_joint;
static rdCanvas rdModel3Test_canvas;
static tVBuffer rdModel3Test_buffer;
static int rdModel3Test_bNestedDraw;
static int rdModel3Test_bDidNestedDraw;
static size_t rdModel3Test_numNestedFaces;
static int rdModel3Test_bProcEntryNull;

// Added: M10.2 model-lighting split inputs (vertex colors, intensities, normals and camera lights).
static rdVector4 rdModel3Test_aVertexColors[8];
static rdVector4 rdModel3Test_aLightIntensities[8];
static rdVector3 rdModel3Test_aVertexNormals[8];
static rdLight rdModel3Test_aLights[2];
static bool rdModel3Test_bSavedPerPixelLighting;

TEST_GROUP(rdModel3);

rdCacheProcEntry* rdModel3Test_GetProcEntry(void)
{
    if ( rdModel3Test_bProcEntryNull )
    {
        return NULL;
    }

    TEST_ASSERT_TRUE(rdModel3Test_numQueuedFaces < STD_ARRAYLEN(rdModel3Test_aQueuedFaces));
    rdCacheProcEntry* pEntry = &rdModel3Test_aQueuedFaces[rdModel3Test_numQueuedFaces];
    *pEntry = (rdCacheProcEntry){ 0 };
    pEntry->aVertIntensities = rdModel3Test_aQueuedLights[rdModel3Test_numQueuedFaces];
    pEntry->aVertices = rdModel3Test_aQueuedVertices[rdModel3Test_numQueuedFaces];
    return pEntry;
}

rdCacheProcEntry* rdModel3Test_GetAlphaProcEntry(void)
{
    return rdModel3Test_GetProcEntry();
}

void J3DAPI rdModel3Test_AddProcFace(size_t numVertices)
{
    rdModel3Test_aQueuedFaces[rdModel3Test_numQueuedFaces].numVertices = numVertices;
    ++rdModel3Test_numQueuedFaces;
}

void J3DAPI rdModel3Test_AddAlphaProcFace(size_t numVertices)
{
    rdModel3Test_AddProcFace(numVertices);
}

int J3DAPI rdModel3Test_ClipFaceToPlane(const rdClipFrustum* pFrustum, rdCacheProcEntry* pEntry, const rdFace* pFace,
    const rdVector3* aVertices, const rdVector2* aTexVertices, const rdVector4* aLightColors, const rdVector4* aVertColors)
{
    J3D_UNUSED(pFrustum);
    J3D_UNUSED(aVertices);
    J3D_UNUSED(aTexVertices);
    J3D_UNUSED(aLightColors);
    J3D_UNUSED(aVertColors);
    TEST_ASSERT_TRUE(pFace->numVertices <= 4u);
    if ( !rdModel3Test_bClipFace )
    {
        return 0;
    }
    for ( size_t i = 0; i < pFace->numVertices; ++i )
    {
        pEntry->aVertIntensities[i] = (rdVector4){ 0,0,0,1 };
    }
    return 1;
}

static void rdModel3Test_InitCube(float radius)
{
    float halfExtent = radius / sqrtf(3.0f);
    for ( size_t i = 0; i < STD_ARRAYLEN(rdModel3Test_aVertices); ++i )
    {
        rdModel3Test_aVertices[i] = (rdVector3){
            (i & 1u) ? halfExtent : -halfExtent,
            (i & 2u) ? halfExtent : -halfExtent,
            (i & 4u) ? halfExtent : -halfExtent
        };
    }
    for ( size_t i = 0; i < STD_ARRAYLEN(rdModel3Test_aFaces); ++i )
    {
        rdModel3Test_aFaces[i] = (rdFace){ 0 };
        rdModel3Test_aFaces[i].num = i;
        rdModel3Test_aFaces[i].normal = rdModel3Test_aNormals[i];
        rdModel3Test_aFaces[i].numVertices = 4;
        rdModel3Test_aFaces[i].aVertices = rdModel3Test_aIndices[i];
    }
    rdModel3Test_mesh = (rdModel3Mesh){ 0 };
    rdModel3Test_mesh.geoMode = RD_GEOMETRY_FULL;
    rdModel3Test_mesh.lightMode = RD_LIGHTING_NONE;
    rdModel3Test_mesh.apVertices = rdModel3Test_aVertices;
    rdModel3Test_mesh.numVertices = STD_ARRAYLEN(rdModel3Test_aVertices);
    rdModel3Test_mesh.aFaces = rdModel3Test_aFaces;
    rdModel3Test_mesh.numFaces = STD_ARRAYLEN(rdModel3Test_aFaces);
    rdModel3Test_mesh.meshColor = (rdVector4){ 1,1,1,1 };
    rdModel3Test_mesh.radius = radius;
}

TEST_SETUP(rdModel3)
{
    J3DTest_Startup();
    J3DTest_BindHostServicesGlobal(rdroid_g_pHS_ADDR);
    J3DTest_BindHostServicesGlobal((uintptr_t)&std_g_pHS);
    rdModel3Test_camera = (rdCamera){ 0 };
    rdModel3Test_pCamera = &rdModel3Test_camera;
    rdModel3Test_renderOptions = RDROID_BACKFACE_CULLING_ENABLED;
    rdModel3Test_lightingMode = RD_LIGHTING_NONE;
    rdVector3 cameraPyr = { -17.700001f, 0, 0 };
    rdVector3 cameraPos = { 0, -2, 0.64999998f };
    rdMatrix_Build34(&rdModel3Test_cameraMatrix, &cameraPyr, &cameraPos);
    rdMatrix_InvertOrtho34(&rdModel3Test_camera.viewMatrix, &rdModel3Test_cameraMatrix);
    rdModel3Test_InitCube(0.03f);
    rdModel3Test_numQueuedFaces = 0;
    rdModel3Test_bClipFace = 1;
    rdModel3Test_bNestedDraw = 0;
    rdModel3Test_bDidNestedDraw = 0;
    rdModel3Test_numNestedFaces = 0;
    rdModel3Test_bProcEntryNull = 0;
    rdModel3_EnableFogRendering(0);
    rdModel3_SetNextDrawFaceFlags(0);
    rdModel3Flame_SetPose(NULL);
    rdSprite_SetDrawScale(1.0f);
    rdModel3Test_pfPreviousDraw = rdModel3_RegisterFaceDraw(rdModel3_DrawFace);
    rdModel3Test_bSavedPerPixelLighting = rdGetPerPixelLighting();
    rdModel3_SetSectorLightNum(-1);
}

TEST_TEAR_DOWN(rdModel3)
{
    rdModel3_RegisterFaceDraw(rdModel3Test_pfPreviousDraw);
    rdModel3_EnableFogRendering(0);
    rdModel3_SetNextDrawFaceFlags(0);
    rdModel3Flame_SetPose(NULL);
    rdSprite_SetDrawScale(1.0f);
    rdSetPerPixelLighting(rdModel3Test_bSavedPerPixelLighting);
    rdModel3_SetSectorLightNum(-1);
    TEST_ASSERT_EQUAL_INT(0, J3DTest_GetAssertCount());
    rdModel3Test_pCamera = NULL;
    J3DTest_Shutdown();
}

static void rdModel3Test_InitQueuedDraw(void)
{
    rdModel3Test_model = (rdModel3){ 0 };
    rdModel3Test_node = (rdModel3HNode){ 0 };
    rdModel3Test_thing = (rdThing){ 0 };
    rdModel3Test_canvas = (rdCanvas){ 0 };
    rdModel3Test_buffer = (tVBuffer){ 0 };
    rdModel3Test_joint = rdModel3Test_identity;
    rdModel3Test_node.meshIdx = 0;
    rdModel3Test_model.numGeos = 1;
    rdModel3Test_model.aGeos[0].numMeshes = 1;
    rdModel3Test_model.aGeos[0].aMeshes = &rdModel3Test_mesh;
    rdModel3Test_model.aHierarchyNodes = &rdModel3Test_node;
    rdModel3Test_model.numHNodes = 1;
    rdModel3Test_thing.type = RD_THING_MODEL3;
    rdModel3Test_thing.data.pModel3 = &rdModel3Test_model;
    rdModel3Test_thing.geosetNum = 0;
    rdModel3Test_thing.paJointMatrices = &rdModel3Test_joint;
    rdModel3Test_thing.rdFrameNum = rdCache_GetFrameNum();
    rdModel3Test_buffer.rasterInfo.colorInfo.bpp = 32;
    rdModel3Test_canvas.pVBuffer = &rdModel3Test_buffer;
    rdModel3Test_camera.pCanvas = &rdModel3Test_canvas;
    rdModel3Test_mesh.meshColor.alpha = 0.4f;
    rdModel3_RegisterFaceDraw(rdModel3_DrawFace);
}

static void rdModel3Test_AssertQueuedFlags(size_t first, size_t end, rdFaceFlags flags)
{
    TEST_ASSERT_TRUE(end > first);
    for ( size_t i = first; i < end; ++i )
    {
        TEST_ASSERT_EQUAL_HEX32(flags, rdModel3Test_aQueuedFaces[i].flags);
        TEST_ASSERT_EQUAL_UINT(4u, rdModel3Test_aQueuedFaces[i].numVertices);
        TEST_ASSERT_EQUAL_FLOAT(0.4f, rdModel3Test_aQueuedFaces[i].aVertIntensities[0].alpha);
    }
}

TEST(rdModel3, TestDrawFlagsPersistInDeferredFacesWithoutChangingAssets)
{
    rdModel3Test_InitQueuedDraw();
    for ( size_t i = 0; i < STD_ARRAYLEN(rdModel3Test_aFaces); ++i )
    {
        rdModel3Test_aFaces[i].flags = RD_FF_TEX_CLAMP_X;
    }
    rdFace aOriginalFaces[6];
    memcpy(aOriginalFaces, rdModel3Test_aFaces, sizeof(aOriginalFaces));
    rdModel3Mesh originalMesh = rdModel3Test_mesh;
    TEST_ASSERT_EQUAL_INT(1, rdModel3_DrawWithFlags(&rdModel3Test_thing, &rdModel3Test_joint, RD_FF_ZWRITE_DISABLED));
    size_t overriddenFaces = rdModel3Test_numQueuedFaces;
    rdModel3Test_AssertQueuedFlags(0, overriddenFaces, RD_FF_TEX_CLAMP_X | RD_FF_TEX_TRANSLUCENT | RD_FF_ZWRITE_DISABLED);

    // No flush occurs between draws. Earlier queue entries must retain their
    // flags after the scoped override has already been restored.
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    rdModel3Test_AssertQueuedFlags(overriddenFaces, rdModel3Test_numQueuedFaces, RD_FF_TEX_CLAMP_X | RD_FF_TEX_TRANSLUCENT);
    rdModel3Test_AssertQueuedFlags(0, overriddenFaces, RD_FF_TEX_CLAMP_X | RD_FF_TEX_TRANSLUCENT | RD_FF_ZWRITE_DISABLED);
    TEST_ASSERT_EQUAL_MEMORY(aOriginalFaces, rdModel3Test_aFaces, sizeof(aOriginalFaces));
    TEST_ASSERT_EQUAL_MEMORY(&originalMesh, &rdModel3Test_mesh, sizeof(originalMesh));
}

TEST(rdModel3, TestRejectedDrawAndClippedFacesDoNotLeakFlags)
{
    rdModel3Test_InitQueuedDraw();
    rdModel3Test_thing.frustumCull = RDFRUSTUMCULL_OUTSIDE;
    TEST_ASSERT_EQUAL_INT(0, rdModel3_DrawWithFlags(&rdModel3Test_thing, &rdModel3Test_joint, RD_FF_ZWRITE_DISABLED));
    TEST_ASSERT_EQUAL_UINT(0u, rdModel3Test_numQueuedFaces);
    rdModel3Test_thing.frustumCull = RDFRUSTUMCULL_INSIDE;
    rdModel3Test_bClipFace = 0;
    TEST_ASSERT_EQUAL_INT(1, rdModel3_DrawWithFlags(&rdModel3Test_thing, &rdModel3Test_joint, RD_FF_ZWRITE_DISABLED));
    TEST_ASSERT_EQUAL_UINT(0u, rdModel3Test_numQueuedFaces);
    rdModel3Test_bClipFace = 1;
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    rdModel3Test_AssertQueuedFlags(0, rdModel3Test_numQueuedFaces, RD_FF_TEX_TRANSLUCENT);
}

TEST(rdModel3, TestDrawFlagsCoexistWithFogAndAuthoredFlags)
{
    rdModel3Test_InitQueuedDraw();
    for ( size_t i = 0; i < STD_ARRAYLEN(rdModel3Test_aFaces); ++i )
    {
        rdModel3Test_aFaces[i].flags = RD_FF_TEX_CLAMP_X | RD_FF_ZWRITE_DISABLED;
    }
    rdModel3_EnableFogRendering(1);
    TEST_ASSERT_EQUAL_INT(1, rdModel3_DrawWithFlags(&rdModel3Test_thing, &rdModel3Test_joint, RD_FF_TEX_CLAMP_Y));
    size_t overriddenFaces = rdModel3Test_numQueuedFaces;
    rdModel3Test_AssertQueuedFlags(0, overriddenFaces,
        RD_FF_TEX_CLAMP_X | RD_FF_TEX_CLAMP_Y | RD_FF_ZWRITE_DISABLED | RD_FF_TEX_TRANSLUCENT | RD_FF_FOG_ENABLED);
    rdModel3_EnableFogRendering(0);
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    rdModel3Test_AssertQueuedFlags(overriddenFaces, rdModel3Test_numQueuedFaces,
        RD_FF_TEX_CLAMP_X | RD_FF_ZWRITE_DISABLED | RD_FF_TEX_TRANSLUCENT);
}

// Added: M11.2c. The flags sithRender sets for the next model draws reach every queued face and stop
// applying once cleared.
TEST(rdModel3, TestNextDrawFlagsApplyToEveryFaceUntilCleared)
{
    rdModel3Test_InitQueuedDraw();
    rdModel3_SetNextDrawFaceFlags(RD_FF_SHADOW_CASTER);
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    const size_t markedFaces = rdModel3Test_numQueuedFaces;
    TEST_ASSERT_TRUE(markedFaces > 0u);
    rdModel3Test_AssertQueuedFlags(0, markedFaces, RD_FF_TEX_TRANSLUCENT | RD_FF_SHADOW_CASTER);

    rdModel3_SetNextDrawFaceFlags(0);
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    rdModel3Test_AssertQueuedFlags(markedFaces, rdModel3Test_numQueuedFaces, RD_FF_TEX_TRANSLUCENT);
    rdModel3Test_AssertQueuedFlags(0, markedFaces, RD_FF_TEX_TRANSLUCENT | RD_FF_SHADOW_CASTER);
}

static void J3DAPI rdModel3Test_NestedDrawFace(const rdFace* pFace, const rdVector3* aView, int bBackFace, const rdVector4* pColor)
{
    // The callback still receives the authored face, not an overridden copy.
    TEST_ASSERT_EQUAL_PTR(&rdModel3Test_aFaces[pFace->num], pFace);
    if ( !rdModel3Test_bNestedDraw && !rdModel3Test_bDidNestedDraw )
    {
        rdModel3Test_bDidNestedDraw = 1;
        rdModel3Test_bNestedDraw = 1;
        TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
        rdModel3Test_numNestedFaces = rdModel3Test_numQueuedFaces;
        rdThing rejected = rdModel3Test_thing;
        rejected.frustumCull = RDFRUSTUMCULL_OUTSIDE;
        TEST_ASSERT_EQUAL_INT(0, rdModel3_DrawWithFlags(&rejected, &rdModel3Test_joint, RD_FF_TEX_CLAMP_Y));
        rdModel3Test_bNestedDraw = 0;
    }
    rdModel3_DrawFace(pFace, aView, bBackFace, pColor);
}

TEST(rdModel3, TestFullVertexBufferDropsTheFaceWithoutDrawing)
{
    rdModel3Test_InitQueuedDraw();
    for ( size_t i = 0; i < STD_ARRAYLEN(rdModel3Test_aFaces); ++i )
    {
        rdModel3Test_aFaces[i].flags = (i & 1u) ? (RD_FF_TEX_CLAMP_X | RD_FF_TEX_TRANSLUCENT) : RD_FF_TEX_CLAMP_Y;
    }
    rdFace aOriginalFaces[6];
    memcpy(aOriginalFaces, rdModel3Test_aFaces, sizeof(aOriginalFaces));

    // Both the opaque and the alpha proc-entry fetches return NULL, as when the vertex buffer is full.
    rdModel3Test_bProcEntryNull = 1;
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));

    TEST_ASSERT_EQUAL_UINT(0u, rdModel3Test_numQueuedFaces);
    TEST_ASSERT_EQUAL_INT(0, rdModel3_g_numDrawnFaces);
    TEST_ASSERT_EQUAL_INT(0, rdModel3_g_numDrawnAlphaFaces);
    TEST_ASSERT_EQUAL_MEMORY(aOriginalFaces, rdModel3Test_aFaces, sizeof(aOriginalFaces));
}

TEST(rdModel3, TestMeshOverTheVertexLimitIsNotDrawn)
{
    rdModel3Test_InitQueuedDraw();
    rdModel3Test_mesh.apVertices  = rdModel3Test_aBigVertices;
    rdModel3Test_mesh.numVertices = RDMODEL3_MAX_VERTICES + 1;

    // The mesh would overflow the view-space buffer, so no face may be queued or drawn.
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    TEST_ASSERT_EQUAL_UINT(0u, rdModel3Test_numQueuedFaces);
    TEST_ASSERT_EQUAL_INT(0, rdModel3_g_numDrawnFaces);
    TEST_ASSERT_EQUAL_INT(0, rdModel3_g_numDrawnAlphaFaces);

    TEST_ASSERT_FALSE(rdModel3_Validate(&rdModel3Test_model));
}

TEST(rdModel3, TestNestedOrdinaryDrawClearsAndRestoresOuterFlags)
{
    rdModel3Test_InitQueuedDraw();
    rdModel3_RegisterFaceDraw(rdModel3Test_NestedDrawFace);
    TEST_ASSERT_EQUAL_INT(1, rdModel3_DrawWithFlags(&rdModel3Test_thing, &rdModel3Test_joint, RD_FF_ZWRITE_DISABLED));
    TEST_ASSERT_TRUE(rdModel3Test_bDidNestedDraw);
    rdModel3Test_AssertQueuedFlags(0, rdModel3Test_numNestedFaces, RD_FF_TEX_TRANSLUCENT);
    rdModel3Test_AssertQueuedFlags(rdModel3Test_numNestedFaces, rdModel3Test_numQueuedFaces,
        RD_FF_TEX_TRANSLUCENT | RD_FF_ZWRITE_DISABLED);
}

TEST(rdModel3, PerPixelGouraudKeepsOnlyTheSectorLightInTheBaseColor)
{
    // M10.2: two camera lights, the second the per-draw sector light. In per-pixel mode the mesh's
    // base intensities keep only the sector light (green); Classic keeps both (red and green).
    rdModel3Test_InitQueuedDraw();
    rdModel3Test_mesh.lightMode = RD_LIGHTING_GOURAUD;
    rdModel3Test_mesh.aVertColors = rdModel3Test_aVertexColors;
    rdModel3Test_mesh.aLightIntensities = rdModel3Test_aLightIntensities;
    rdModel3Test_mesh.aVertNormals = rdModel3Test_aVertexNormals;
    for ( size_t i = 0; i < STD_ARRAYLEN(rdModel3Test_aVertexNormals); ++i )
    {
        rdModel3Test_aVertexColors[i] = (rdVector4){ 0, 0, 0, 0 };
        rdModel3Test_aLightIntensities[i] = (rdVector4){ 0, 0, 0, 0 };
        rdModel3Test_aVertexNormals[i] = (rdVector3){ 0.0f, -1.0f, 0.0f };
    }

    // Both lights are straight below the mesh, so N.L is 1; maxRadius above minRadius keeps the
    // full colour, and the first is the camera light, the second the sector light.
    rdModel3Test_aLights[0] = (rdLight){ .type = 2, .bEnabled = 1, .color = { 0.5f, 0.0f, 0.0f, 0.0f },
        .minRadius = 5000.0f, .maxRadius = 10000.0f, .num = 0 };
    rdModel3Test_aLights[1] = (rdLight){ .type = 2, .bEnabled = 1, .color = { 0.0f, 0.5f, 0.0f, 0.0f },
        .minRadius = 5000.0f, .maxRadius = 10000.0f, .num = 1 };
    rdModel3Test_camera.numLights = 2u;
    rdModel3Test_camera.aLights[0] = &rdModel3Test_aLights[0];
    rdModel3Test_camera.aLights[1] = &rdModel3Test_aLights[1];
    rdModel3Test_camera.aLightPositions[0] = (rdVector3){ 0.0f, -1000.0f, 0.0f };
    rdModel3Test_camera.aLightPositions[1] = (rdVector3){ 0.0f, -1000.0f, 0.0f };
    rdroid_g_curLightingMode = RD_LIGHTING_GOURAUD;

    rdSetPerPixelLighting(true);
    rdModel3_SetSectorLightNum(1);
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    for ( size_t i = 0; i < rdModel3Test_mesh.numVertices; ++i )
    {
        TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, rdModel3Test_aLightIntensities[i].red);
        TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, rdModel3Test_aLightIntensities[i].green);
        TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, rdModel3Test_aLightIntensities[i].blue);
    }

    // Classic: both lights, and the sector light is only a normal camera light.
    rdSetPerPixelLighting(false);
    rdModel3Test_numQueuedFaces = 0;
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    for ( size_t i = 0; i < rdModel3Test_mesh.numVertices; ++i )
    {
        TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, rdModel3Test_aLightIntensities[i].red);
        TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, rdModel3Test_aLightIntensities[i].green);
        TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, rdModel3Test_aLightIntensities[i].blue);
    }

    rdSetPerPixelLighting(false);
    rdModel3_SetSectorLightNum(-1);
}

TEST(rdModel3, PerPixelDiffuseKeepsOnlyTheSectorLightInTheFaceColor)
{
    // M10.2: the same split for a DIFFUSE face's plane-distance intensity: per-pixel keeps only the
    // sector light, Classic keeps every camera light. attenuationMin 0 makes both full colour.
    rdModel3Test_InitQueuedDraw();
    rdModel3Test_renderOptions = 0; // draw the -Y face whatever side the camera is on
    rdModel3Test_mesh.lightMode = RD_LIGHTING_DIFFUSE;
    rdModel3Test_mesh.numFaces = 1u;
    rdModel3Test_mesh.aFaces = &rdModel3Test_aFaces[3];
    rdModel3Test_mesh.aFaces[0].lightingMode = RD_LIGHTING_DIFFUSE;

    rdModel3Test_aLights[0] = (rdLight){ .type = 2, .bEnabled = 1, .color = { 0.5f, 0.0f, 0.0f, 0.0f },
        .minRadius = 5000.0f, .maxRadius = 10000.0f, .num = 0 };
    rdModel3Test_aLights[1] = (rdLight){ .type = 2, .bEnabled = 1, .color = { 0.0f, 0.5f, 0.0f, 0.0f },
        .minRadius = 5000.0f, .maxRadius = 10000.0f, .num = 1 };
    rdModel3Test_camera.numLights = 2u;
    rdModel3Test_camera.aLights[0] = &rdModel3Test_aLights[0];
    rdModel3Test_camera.aLights[1] = &rdModel3Test_aLights[1];
    rdModel3Test_camera.aLightPositions[0] = (rdVector3){ 0.0f, -1000.0f, 0.0f };
    rdModel3Test_camera.aLightPositions[1] = (rdVector3){ 0.0f, -1000.0f, 0.0f };
    rdModel3Test_camera.attenuationMin = 0.0f;
    rdModel3Test_camera.attenuationMax = 0.0f;
    rdroid_g_curLightingMode = RD_LIGHTING_DIFFUSE;

    rdSetPerPixelLighting(true);
    rdModel3_SetSectorLightNum(1);
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    TEST_ASSERT_EQUAL_size_t(1u, rdModel3Test_numQueuedFaces);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, rdModel3Test_aQueuedFaces[0].extraLight.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, rdModel3Test_aQueuedFaces[0].extraLight.green);

    rdSetPerPixelLighting(false);
    rdModel3Test_numQueuedFaces = 0;
    TEST_ASSERT_EQUAL_INT(1, rdModel3_Draw(&rdModel3Test_thing, &rdModel3Test_joint));
    TEST_ASSERT_EQUAL_size_t(1u, rdModel3Test_numQueuedFaces);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, rdModel3Test_aQueuedFaces[0].extraLight.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.5f, rdModel3Test_aQueuedFaces[0].extraLight.green);

    rdSetPerPixelLighting(false);
    rdModel3_SetSectorLightNum(-1);
}

static void rdModel3Test_SetMaterialName(rdMaterial* pMaterial, const char* pName)
{
    memset(pMaterial, 0, sizeof(*pMaterial));
    snprintf(pMaterial->aName, sizeof(pMaterial->aName), "%s", pName);
}

TEST(rdModel3, FlameApplyDoesNothingWithoutAPose)
{
    rdMaterial material;
    rdModel3Test_SetMaterialName(&material, "ziflame4_01.mat");

    rdVector3 aVertices[4] = {
        { 0.4f, 0.0f, -0.5f }, { 0.6f, 0.0f, -0.5f },
        { 0.6f, 0.4f, -0.5f }, { 0.4f, 0.4f, -0.5f },
    };
    int aIndices[4] = { 0, 1, 2, 3 };
    rdFace face = { 0 };
    face.pMaterial = &material;
    face.aVertices = aIndices;
    face.numVertices = 4;

    rdModel3Mesh mesh = { 0 };
    mesh.apVertices = aVertices;
    mesh.numVertices = STD_ARRAYLEN(aVertices);
    mesh.aFaces = &face;
    mesh.numFaces = 1;

    rdVector3 aViewBefore[4];
    for ( size_t i = 0; i < STD_ARRAYLEN(aViewBefore); ++i )
    {
        aViewBefore[i] = (rdVector3){ 10.0f + (float)i, 20.0f, 30.0f };
    }
    rdVector3 aView[4];
    memcpy(aView, aViewBefore, sizeof(aView));

    rdModel3Flame_SetPose(NULL);
    rdModel3Flame_Apply(&mesh, &rdModel3Test_identity, aView);
    TEST_ASSERT_EQUAL_MEMORY(aViewBefore, aView, sizeof(aView));
}

TEST(rdModel3, FlameApplyMovesOnlyFlameFacesAndLeavesTheMeshIdentical)
{
    rdMaterial flameMaterial;
    rdMaterial otherMaterial;
    rdModel3Test_SetMaterialName(&flameMaterial, "ZIFLAME4_01.MAT");
    rdModel3Test_SetMaterialName(&otherMaterial, "other.mat");

    rdVector3 aVertices[12] = {
        // A non-flame face that must not move.
        { 10.0f, 0.0f, 10.0f }, { 11.0f, 0.0f, 10.0f },
        { 11.0f, 1.0f, 11.0f }, { 10.0f, 1.0f, 11.0f },
        // First crossed quad.
        { 0.4f, 0.0f, -0.5f }, { 0.6f, 0.0f, -0.5f },
        { 0.6f, 0.4f, -0.5f }, { 0.4f, 0.4f, -0.5f },
        // Second crossed quad.
        { 0.5f, 0.0f, -0.4f }, { 0.5f, 0.0f, -0.6f },
        { 0.5f, 0.4f, -0.6f }, { 0.5f, 0.4f, -0.4f },
    };
    int aOtherIndices[4] = { 0, 1, 2, 3 };
    int aFlameIndicesA[4] = { 4, 5, 6, 7 };
    int aFlameIndicesB[4] = { 8, 9, 10, 11 };

    rdFace aFaces[3] = { 0 };
    aFaces[0].pMaterial = &otherMaterial;
    aFaces[0].aVertices = aOtherIndices;
    aFaces[0].numVertices = 4;
    aFaces[1].pMaterial = &flameMaterial;
    aFaces[1].aVertices = aFlameIndicesA;
    aFaces[1].numVertices = 4;
    aFaces[2].pMaterial = &flameMaterial;
    aFaces[2].aVertices = aFlameIndicesB;
    aFaces[2].numVertices = 4;

    rdModel3Mesh mesh = { 0 };
    mesh.apVertices = aVertices;
    mesh.numVertices = STD_ARRAYLEN(aVertices);
    mesh.aFaces = aFaces;
    mesh.numFaces = STD_ARRAYLEN(aFaces);

    rdVector3 aView[12];
    for ( size_t i = 0; i < STD_ARRAYLEN(aView); ++i )
    {
        aView[i] = aVertices[i];
    }

    rdVector3 aVerticesBefore[12];
    memcpy(aVerticesBefore, aVertices, sizeof(aVertices));
    rdFace aFacesBefore[3];
    memcpy(aFacesBefore, aFaces, sizeof(aFaces));
    rdMaterial aFlameMaterialBefore;
    memcpy(&aFlameMaterialBefore, &flameMaterial, sizeof(aFlameMaterialBefore));
    rdMaterial aOtherMaterialBefore;
    memcpy(&aOtherMaterialBefore, &otherMaterial, sizeof(aOtherMaterialBefore));
    const rdModel3Mesh meshBefore = mesh;

    rdModel3FlamePose pose = { "ziflame4_01.mat", 1.5f, 0.8f, 0.1f, 0.2f };
    rdModel3Flame_SetPose(&pose);
    rdModel3Flame_Apply(&mesh, &rdModel3Test_identity, aView);

    // Non-flame vertices and the base ends (u = 0) stay exactly in place.
    TEST_ASSERT_EQUAL_MEMORY(&aVertices[0], &aView[0], 4u * sizeof(rdVector3));
    TEST_ASSERT_EQUAL_MEMORY(&aVertices[4], &aView[4], 2u * sizeof(rdVector3));
    TEST_ASSERT_EQUAL_MEMORY(&aVertices[8], &aView[8], 2u * sizeof(rdVector3));

    // First quad tips: y' = 0.6, x' = 0.5 + (x - 0.5) * 0.8 + 0.1, z' = -0.5 + 0.2.
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.68f, aView[6].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, aView[6].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -0.3f, aView[6].z);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.52f, aView[7].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, aView[7].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -0.3f, aView[7].z);

    // Second quad tips: x' = 0.5 + 0 + 0.1, z' = -0.5 + (z + 0.5) * 0.8 + 0.2.
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, aView[10].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, aView[10].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -0.38f, aView[10].z);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, aView[11].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, aView[11].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -0.22f, aView[11].z);

    // The mesh itself is untouched.
    TEST_ASSERT_EQUAL_MEMORY(&meshBefore, &mesh, sizeof(mesh));
    TEST_ASSERT_EQUAL_MEMORY(aVerticesBefore, aVertices, sizeof(aVertices));
    TEST_ASSERT_EQUAL_MEMORY(aFacesBefore, aFaces, sizeof(aFaces));
    TEST_ASSERT_EQUAL_MEMORY(&aFlameMaterialBefore, &flameMaterial, sizeof(flameMaterial));
    TEST_ASSERT_EQUAL_MEMORY(&aOtherMaterialBefore, &otherMaterial, sizeof(otherMaterial));
}

TEST(rdModel3, FlameApplyGivesExactTipsUnderARotatedShiftedModelView)
{
    rdMaterial material;
    rdModel3Test_SetMaterialName(&material, "ziflame4_01.mat");

    rdVector3 aVertices[4] = {
        { 0.4f, 0.0f, -0.5f }, { 0.6f, 0.0f, -0.5f },
        { 0.6f, 0.4f, -0.5f }, { 0.4f, 0.4f, -0.5f },
    };
    int aIndices[4] = { 0, 1, 2, 3 };
    rdFace face = { 0 };
    face.pMaterial = &material;
    face.aVertices = aIndices;
    face.numVertices = 4;

    rdModel3Mesh mesh = { 0 };
    mesh.apVertices = aVertices;
    mesh.numVertices = STD_ARRAYLEN(aVertices);
    mesh.aFaces = &face;
    mesh.numFaces = 1;

    rdMatrix34 modelView = { 0 };
    modelView.rvec = (rdVector3){ 0.0f, 1.0f, 0.0f };
    modelView.lvec = (rdVector3){ -1.0f, 0.0f, 0.0f };
    modelView.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    modelView.dvec = (rdVector3){ 10.0f, 20.0f, 30.0f };

    rdVector3 aView[4] = { 0 };
    rdModel3FlamePose pose = { "ziflame4_01.mat", 1.5f, 0.8f, 0.1f, 0.2f };
    rdModel3Flame_SetPose(&pose);
    rdModel3Flame_Apply(&mesh, &modelView, aView);

    // View x = 10 - local y, view y = 20 + local x, view z = 30 + local z.
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 10.0f, aView[0].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.4f, aView[0].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 29.5f, aView[0].z);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 10.0f, aView[1].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.6f, aView[1].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 29.5f, aView[1].z);

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 9.4f, aView[2].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.68f, aView[2].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 29.7f, aView[2].z);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 9.4f, aView[3].x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.52f, aView[3].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 29.7f, aView[3].z);
}

TEST(rdModel3, FlameApplySkipsFlatEmptyAndOutOfRangeFaces)
{
    rdMaterial material;
    rdModel3Test_SetMaterialName(&material, "ziflame4_01.mat");

    rdVector3 aVertices[4] = {
        { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
        { 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f },
    };
    int aIndices[4] = { 0, 1, 2, 3 };
    int aBadIndex[1] = { 99 };
    int aNegativeIndex[1] = { -1 };

    rdFace aFaces[5] = { 0 };
    aFaces[0].pMaterial = &material; // flat y range
    aFaces[0].aVertices = aIndices;
    aFaces[0].numVertices = 4;
    aFaces[1].pMaterial = &material; // no vertices
    aFaces[1].aVertices = aIndices;
    aFaces[1].numVertices = 0;
    aFaces[2].pMaterial = &material; // no vertex array
    aFaces[2].aVertices = NULL;
    aFaces[2].numVertices = 2;
    aFaces[3].pMaterial = &material; // index past the mesh
    aFaces[3].aVertices = aBadIndex;
    aFaces[3].numVertices = 1;
    aFaces[4].pMaterial = &material; // negative index
    aFaces[4].aVertices = aNegativeIndex;
    aFaces[4].numVertices = 1;

    rdModel3Mesh mesh = { 0 };
    mesh.apVertices = aVertices;
    mesh.numVertices = STD_ARRAYLEN(aVertices);
    mesh.aFaces = aFaces;
    mesh.numFaces = STD_ARRAYLEN(aFaces);

    rdVector3 aViewBefore[4];
    for ( size_t i = 0; i < STD_ARRAYLEN(aViewBefore); ++i )
    {
        aViewBefore[i] = (rdVector3){ 5.0f + (float)i, 6.0f, 7.0f };
    }
    rdVector3 aView[4];
    memcpy(aView, aViewBefore, sizeof(aView));

    rdModel3FlamePose pose = { "ziflame4_01.mat", 1.5f, 0.8f, 0.1f, 0.2f };
    rdModel3Flame_SetPose(&pose);
    rdModel3Flame_Apply(&mesh, &rdModel3Test_identity, aView);
    TEST_ASSERT_EQUAL_MEMORY(aViewBefore, aView, sizeof(aView));
}

TEST(rdModel3, SpriteDrawScaleOneIsBitIdentical)
{
    rdModel3Test_camera.viewMatrix = rdModel3Test_identity;
    rdModel3Test_bClipFace = 0;

    rdSprite3 sprite = { 0 };
    sprite.type = 0;
    sprite.widthHalf = 2.0f;
    sprite.heightHalf = 4.0f;
    sprite.offset = (rdVector3){ 0.25f, -0.5f, 0.75f };

    rdThing thing = { 0 };
    thing.data.pSprite3 = &sprite;
    thing.frustumCull = RDFRUSTUMCULL_INSIDE;
    rdMatrix34 orient = rdModel3Test_identity;
    orient.dvec = (rdVector3){ 1.0f, 2.0f, 3.0f };

    rdSprite_SetDrawScale(1.0f);
    TEST_ASSERT_EQUAL_INT(0, rdSprite_Draw(&thing, &orient));
    rdMatrix34 first = rdSprite_aView;

    rdMatrix34 expected = { 0 };
    const rdVector3 tpos = orient.dvec;
    expected.rvec.x = sprite.offset.x - sprite.widthHalf + tpos.x;
    expected.rvec.y = sprite.offset.y + tpos.y;
    expected.rvec.z = sprite.heightHalf + sprite.offset.z + tpos.z;
    expected.lvec.x = sprite.widthHalf + sprite.offset.x + tpos.x;
    expected.lvec.y = sprite.offset.y + tpos.y;
    expected.lvec.z = sprite.heightHalf + sprite.offset.z + tpos.z;
    expected.uvec.x = sprite.widthHalf + sprite.offset.x + tpos.x;
    expected.uvec.y = sprite.offset.y + tpos.y;
    expected.uvec.z = sprite.offset.z - sprite.heightHalf + tpos.z;
    expected.dvec.x = sprite.offset.x - sprite.widthHalf + tpos.x;
    expected.dvec.y = sprite.offset.y + tpos.y;
    expected.dvec.z = sprite.offset.z - sprite.heightHalf + tpos.z;
    TEST_ASSERT_EQUAL_MEMORY(&expected, &first, sizeof(first));

    rdSprite_SetDrawScale(1.0f);
    TEST_ASSERT_EQUAL_INT(0, rdSprite_Draw(&thing, &orient));
    TEST_ASSERT_EQUAL_MEMORY(&first, &rdSprite_aView, sizeof(first));

    rdModel3Test_bClipFace = 1;
    rdSprite_SetDrawScale(1.0f);
}

TEST(rdModel3, SpriteDrawScaleScalesSizesButNotOffsets)
{
    rdModel3Test_camera.viewMatrix = rdModel3Test_identity;
    rdModel3Test_bClipFace = 0;

    rdSprite3 sprite = { 0 };
    sprite.type = 0;
    sprite.widthHalf = 2.0f;
    sprite.heightHalf = 4.0f;
    sprite.offset = (rdVector3){ 0.25f, -0.5f, 0.75f };

    rdThing thing = { 0 };
    thing.data.pSprite3 = &sprite;
    thing.frustumCull = RDFRUSTUMCULL_INSIDE;
    rdMatrix34 orient = rdModel3Test_identity;
    orient.dvec = (rdVector3){ 1.0f, 2.0f, 3.0f };

    rdSprite_SetDrawScale(1.1f);
    TEST_ASSERT_EQUAL_INT(0, rdSprite_Draw(&thing, &orient));

    const float tposX = orient.dvec.x;
    const float tposY = orient.dvec.y;
    const float tposZ = orient.dvec.z;
    const float scaledWidth = sprite.widthHalf * 1.1f;
    const float scaledHeight = sprite.heightHalf * 1.1f;

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sprite.offset.x - scaledWidth + tposX,
        rdSprite_aView.rvec.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sprite.offset.x + scaledWidth + tposX,
        rdSprite_aView.lvec.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sprite.offset.z + scaledHeight + tposZ,
        rdSprite_aView.rvec.z);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sprite.offset.z - scaledHeight + tposZ,
        rdSprite_aView.dvec.z);

    // The offsets stay unscaled: the quad centres sit on offset + tpos.
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sprite.offset.x + tposX,
        (rdSprite_aView.rvec.x + rdSprite_aView.lvec.x) * 0.5f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sprite.offset.y + tposY, rdSprite_aView.rvec.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sprite.offset.z + tposZ,
        (rdSprite_aView.rvec.z + rdSprite_aView.dvec.z) * 0.5f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f * scaledWidth,
        rdSprite_aView.lvec.x - rdSprite_aView.rvec.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f * scaledHeight,
        rdSprite_aView.rvec.z - rdSprite_aView.dvec.z);

    rdModel3Test_bClipFace = 1;
    rdSprite_SetDrawScale(1.0f);
}

TEST_GROUP_RUNNER(rdModel3)
{
    RUN_TEST_CASE(rdModel3, TestDrawFlagsPersistInDeferredFacesWithoutChangingAssets);
    RUN_TEST_CASE(rdModel3, TestRejectedDrawAndClippedFacesDoNotLeakFlags);
    RUN_TEST_CASE(rdModel3, TestDrawFlagsCoexistWithFogAndAuthoredFlags);
    RUN_TEST_CASE(rdModel3, TestNextDrawFlagsApplyToEveryFaceUntilCleared);
    RUN_TEST_CASE(rdModel3, TestFullVertexBufferDropsTheFaceWithoutDrawing);
    RUN_TEST_CASE(rdModel3, TestMeshOverTheVertexLimitIsNotDrawn);
    RUN_TEST_CASE(rdModel3, TestNestedOrdinaryDrawClearsAndRestoresOuterFlags);
    RUN_TEST_CASE(rdModel3, PerPixelGouraudKeepsOnlyTheSectorLightInTheBaseColor);
    RUN_TEST_CASE(rdModel3, PerPixelDiffuseKeepsOnlyTheSectorLightInTheFaceColor);
    RUN_TEST_CASE(rdModel3, FlameApplyDoesNothingWithoutAPose);
    RUN_TEST_CASE(rdModel3, FlameApplyMovesOnlyFlameFacesAndLeavesTheMeshIdentical);
    RUN_TEST_CASE(rdModel3, FlameApplyGivesExactTipsUnderARotatedShiftedModelView);
    RUN_TEST_CASE(rdModel3, FlameApplySkipsFlatEmptyAndOutOfRangeFaces);
    RUN_TEST_CASE(rdModel3, SpriteDrawScaleOneIsBitIdentical);
    RUN_TEST_CASE(rdModel3, SpriteDrawScaleScalesSizesButNotOffsets);
}

static void rdModel3Test_RunAll(void)
{
    RUN_TEST_GROUP(rdModel3);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, rdModel3Test_RunAll);
}
