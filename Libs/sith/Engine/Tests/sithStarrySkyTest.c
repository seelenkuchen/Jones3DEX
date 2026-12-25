// Added: tests of drawing the starry sky (ADR-0049). The test build of sithStarrySky.c talks to the
// recorder below instead of rdCache and the texture interface (sithStarrySkyTestSeams.h); camera, sky
// mapping, cloud mask and star field are the real ones.
#include <unity_fixture.h>

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdVector.h>
#include <rdroid/Raster/rdCache.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithRenderSky.h>
#include <sith/Engine/sithStarField.h>
#include <sith/Engine/sithStarrySky.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdColor.h>
#include <std/General/stdUtil.h>

#include "sithStarrySkyTestSeams.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SITHSTARRYSKYTEST_MAXRECORDS 4096u
#define SITHSTARRYSKYTEST_LISTSIZE   128u // rdCache's opaque list
#define SITHSTARRYSKYTEST_PICSIZE    64u
#define SITHSTARRYSKYTEST_STARTEXEL  (20u * SITHSTARRYSKYTEST_PICSIZE + 30u)
#define SITHSTARRYSKYTEST_SKYNAME    "SEA_sky_Night_Large.MAT"
#define SITHSTARRYSKYTEST_SKYDEPTH   0.99996948f

typedef struct sSithStarrySkyTestRecord
{
    rdFaceFlags flags;
    rdLightMode lightingMode;
    size_t numVertices;
    StdVertexTL aVertices[4];
    rdVector4 aIntensities[4];
    rdVector4 extraLight;
    const rdMaterial* pMaterial;
} SithStarrySkyTestRecord;

static SithStarrySkyTestRecord sithStarrySkyTest_aRecords[SITHSTARRYSKYTEST_MAXRECORDS];
static SithStarrySkyTestRecord sithStarrySkyTest_aSavedRecords[SITHSTARRYSKYTEST_MAXRECORDS];
static size_t sithStarrySkyTest_numRecords;
static size_t sithStarrySkyTest_numCalls;
static size_t sithStarrySkyTest_numInList;
static size_t sithStarrySkyTest_numFlushes;
static size_t sithStarrySkyTest_numTextureFormats;
static size_t sithStarrySkyTest_numTextures;
static bool sithStarrySkyTest_bNoSkyTexture; // refuse the copy of the sky picture
static uint32_t sithStarrySkyTest_cleanTexel; // the texel of the copy where the test paints a star
static bool sithStarrySkyTest_bCacheFull;

static rdCacheProcEntry sithStarrySkyTest_entry;
static StdVertexTL sithStarrySkyTest_aEntryVertices[RDCACHE_MAXFACEVERTICES];
static rdVector4 sithStarrySkyTest_aEntryIntensities[RDCACHE_MAXFACEVERTICES];

static uint16_t sithStarrySkyTest_aPixels[SITHSTARRYSKYTEST_PICSIZE * SITHSTARRYSKYTEST_PICSIZE];
static tVBuffer sithStarrySkyTest_picture;
static tVBuffer* sithStarrySkyTest_apPictureLevels[1];
static uint32_t sithStarrySkyTest_aCleanPixels[SITHSTARRYSKYTEST_PICSIZE * SITHSTARRYSKYTEST_PICSIZE];
static tVBuffer sithStarrySkyTest_cleanPicture;
static tVBuffer* sithStarrySkyTest_apCleanLevels[1] = { &sithStarrySkyTest_cleanPicture };
static tSystemTexture sithStarrySkyTest_pictureTexture;
static rdMaterial sithStarrySkyTest_skyMaterial;
static SithSurface sithStarrySkyTest_surface;
static SithWorld sithStarrySkyTest_world;
static SithCamera sithStarrySkyTest_camera;
static rdCanvas sithStarrySkyTest_canvas;
static rdClipFrustum sithStarrySkyTest_frustum;
static tHostServices sithStarrySkyTest_hostServices;

static tHostServices* sithStarrySkyTest_pSavedStdHS;
static tHostServices* sithStarrySkyTest_pSavedSithHS;
static SithWorld* sithStarrySkyTest_pSavedWorld;
static SithCamera* sithStarrySkyTest_pSavedSithCamera;
static rdCamera* sithStarrySkyTest_pSavedCamera;
static rdMatrix34 sithStarrySkyTest_savedCamMatrix;
static rdVector3 sithStarrySkyTest_savedCamPYR;
static rdGeometryMode sithStarrySkyTest_savedGeometryMode;
static float sithStarrySkyTest_savedGameTime;
static float sithStarrySkyTest_savedRenderGameTime;

rdCacheProcEntry* sithStarrySkyTest_GetProcEntry(void)
{
    ++sithStarrySkyTest_numCalls;
    if ( sithStarrySkyTest_bCacheFull )
    {
        return NULL;
    }

    if ( sithStarrySkyTest_numInList >= SITHSTARRYSKYTEST_LISTSIZE )
    {
        sithStarrySkyTest_Flush();
    }

    memset(&sithStarrySkyTest_entry, 0xA5, sizeof(sithStarrySkyTest_entry));
    memset(sithStarrySkyTest_aEntryVertices, 0, sizeof(sithStarrySkyTest_aEntryVertices));
    sithStarrySkyTest_entry.aVertices        = sithStarrySkyTest_aEntryVertices;
    sithStarrySkyTest_entry.aVertIntensities = sithStarrySkyTest_aEntryIntensities;
    sithStarrySkyTest_entry.aViewVertices    = NULL;
    sithStarrySkyTest_entry.aViewNormals     = NULL;
    return &sithStarrySkyTest_entry;
}

void J3DAPI sithStarrySkyTest_AddProcFace(size_t numVerts)
{
    ++sithStarrySkyTest_numCalls;
    ++sithStarrySkyTest_numInList;
    TEST_ASSERT_EQUAL_UINT(4u, numVerts);
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords < SITHSTARRYSKYTEST_MAXRECORDS);

    SithStarrySkyTestRecord* pRecord = &sithStarrySkyTest_aRecords[sithStarrySkyTest_numRecords++];
    memset(pRecord, 0, sizeof(*pRecord));
    pRecord->flags        = sithStarrySkyTest_entry.flags;
    pRecord->lightingMode = sithStarrySkyTest_entry.lightingMode;
    pRecord->numVertices  = numVerts;
    pRecord->extraLight   = sithStarrySkyTest_entry.extraLight;
    pRecord->pMaterial    = sithStarrySkyTest_entry.pMaterial;
    memcpy(pRecord->aVertices, sithStarrySkyTest_aEntryVertices, sizeof(pRecord->aVertices));
    memcpy(pRecord->aIntensities, sithStarrySkyTest_aEntryIntensities, sizeof(pRecord->aIntensities));
    TEST_ASSERT_EQUAL_INT(0, sithStarrySkyTest_entry.matCelNum);
}

void sithStarrySkyTest_Flush(void)
{
    ++sithStarrySkyTest_numCalls;
    ++sithStarrySkyTest_numFlushes;
    sithStarrySkyTest_numInList = 0;
}

size_t sithStarrySkyTest_GetNumTextureFormats(void)
{
    return sithStarrySkyTest_numTextureFormats;
}

void J3DAPI sithStarrySkyTest_GetTextureFormat(StdColorFormatType type, ColorInfo* pDest, int* pbColorKeySet, LPDDCOLORKEY* ppColorKey)
{
    TEST_ASSERT_EQUAL_INT(STDCOLOR_FORMAT_RGBA, type);
    *pDest         = stdColor_cfARGB8888;
    *pbColorKeySet = 0;
    *ppColorKey    = NULL;
}

void J3DAPI sithStarrySkyTest_AllocSystemTexture(tSystemTexture* pTexture, tVBuffer** apVBuffers, size_t numMipLevels, StdColorFormatType formatType)
{
    TEST_ASSERT_TRUE(numMipLevels >= 1u);
    memset(pTexture, 0, sizeof(*pTexture));
    if ( formatType == STDCOLOR_FORMAT_RGB )
    {
        TEST_ASSERT_EQUAL_UINT(1u, numMipLevels);
        TEST_ASSERT_EQUAL_MEMORY(&stdColor_cfRGB8888, &apVBuffers[0]->rasterInfo.colorInfo, sizeof(ColorInfo));
        TEST_ASSERT_EQUAL_UINT32(SITHSTARRYSKYTEST_PICSIZE, apVBuffers[0]->rasterInfo.width);
        TEST_ASSERT_EQUAL_UINT32(SITHSTARRYSKYTEST_PICSIZE, apVBuffers[0]->rasterInfo.height);
        sithStarrySkyTest_cleanTexel = ((const uint32_t*)apVBuffers[0]->pPixels)[SITHSTARRYSKYTEST_STARTEXEL];
        if ( !sithStarrySkyTest_bNoSkyTexture )
        {
            // The game reads the mask from the texture's own copy of the picture.
            memcpy(sithStarrySkyTest_aCleanPixels, apVBuffers[0]->pPixels, sizeof(sithStarrySkyTest_aCleanPixels));
            sithStarrySkyTest_cleanPicture         = *apVBuffers[0];
            sithStarrySkyTest_cleanPicture.pPixels = (uint8_t*)sithStarrySkyTest_aCleanPixels;
            pTexture->apMipmaps    = sithStarrySkyTest_apCleanLevels;
            pTexture->numMipLevels = 1;
            ++sithStarrySkyTest_numTextures;
        }
        return;
    }

    TEST_ASSERT_EQUAL_INT(STDCOLOR_FORMAT_RGBA, formatType);
    pTexture->numMipLevels = numMipLevels;
    ++sithStarrySkyTest_numTextures;

    // The curve: full in the middle, nothing at the border, white all over.
    const tVBuffer* pTop = apVBuffers[0];
    const uint32_t size  = pTop->rasterInfo.width;
    const uint32_t* aTexels = (const uint32_t*)pTop->pPixels;
    TEST_ASSERT_TRUE(STD_GETALPHA(aTexels[(size / 2u) * size + size / 2u]) > 240u);
    TEST_ASSERT_TRUE(STD_GETALPHA(aTexels[(size / 2u) * size]) < 3u);
    TEST_ASSERT_EQUAL_UINT(0u, STD_GETALPHA(aTexels[0]));
    TEST_ASSERT_EQUAL_HEX32(0x00FFFFFFu, aTexels[0]);
}

void J3DAPI sithStarrySkyTest_ClearSystemTexture(tSystemTexture* pTex)
{
    TEST_ASSERT_TRUE(sithStarrySkyTest_numTextures > 0u);
    --sithStarrySkyTest_numTextures;
    memset(pTex, 0, sizeof(*pTex));
}

static void* J3DAPI sithStarrySkyTest_Malloc(size_t size)
{
    return malloc(size);
}

static void J3DAPI sithStarrySkyTest_Free(void* pData)
{
    free(pData);
}

static int J3DAPI sithStarrySkyTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void sithStarrySkyTest_ResetRecords(void)
{
    sithStarrySkyTest_numRecords = 0;
    sithStarrySkyTest_numCalls   = 0;
    sithStarrySkyTest_numInList  = 0;
    sithStarrySkyTest_numFlushes = 0;
}

static void sithStarrySkyTest_FillPicture(uint16_t color565)
{
    for ( size_t i = 0; i < STD_ARRAYLEN(sithStarrySkyTest_aPixels); ++i )
    {
        sithStarrySkyTest_aPixels[i] = color565;
    }
}

static void sithStarrySkyTest_SetTime(float sec)
{
    sithTime_g_secGameTime       = sec;
    sithTime_g_secRenderGameTime = sec;
}

static void sithStarrySkyTest_SetCanvas(int width, int height)
{
    sithStarrySkyTest_canvas.rect.left   = 0;
    sithStarrySkyTest_canvas.rect.top    = 0;
    sithStarrySkyTest_canvas.rect.right  = width;
    sithStarrySkyTest_canvas.rect.bottom = height;
    sithStarrySkyTest_canvas.center.x    = (float)width * 0.5f;
    sithStarrySkyTest_canvas.center.y    = (float)height * 0.5f;
    rdCamera_SetCanvas(&sithStarrySkyTest_camera.rdCamera, &sithStarrySkyTest_canvas);
}

// Points the camera, level, at yaw and pitch degrees (yaw 0 is +y, pitch up is positive).
static void sithStarrySkyTest_Look(float yaw, float pitch)
{
    const float deg = 0.017453292f;
    const float cosYaw = cosf(yaw * deg), sinYaw = sinf(yaw * deg);
    const float cosPitch = cosf(pitch * deg), sinPitch = sinf(pitch * deg);
    rdMatrix34 orient = {
        { cosYaw, sinYaw, 0.0f },
        { -sinYaw * cosPitch, cosYaw * cosPitch, sinPitch },
        { sinYaw * sinPitch, -cosYaw * sinPitch, cosPitch },
        { 12.0f, -7.0f, 3.0f }, // the position must not matter
    };
    rdCamera_Update(&orient);
    sithStarrySkyTest_camera.lookPYR.pitch = pitch;
    sithStarrySkyTest_camera.lookPYR.yaw   = yaw;
    sithRenderSky_Update();
}

static void sithStarrySkyTest_AddRect(const rdFace* pFace, float left, float top, float right, float bottom)
{
    StdVertexTL aVertices[4];
    memset(aVertices, 0, sizeof(aVertices));
    aVertices[0].sx = left;
    aVertices[0].sy = top;
    aVertices[1].sx = right;
    aVertices[1].sy = top;
    aVertices[2].sx = right;
    aVertices[2].sy = bottom;
    aVertices[3].sx = left;
    aVertices[3].sy = bottom;
    for ( size_t i = 0; i < 4u; ++i )
    {
        aVertices[i].sz  = SITHSTARRYSKYTEST_SKYDEPTH;
        aVertices[i].rhw = 0.78f;
    }
    sithStarrySky_AddSkyFace(pFace, aVertices, 4u);
}

static void sithStarrySkyTest_AddWholeSky(void)
{
    sithStarrySkyTest_AddRect(&sithStarrySkyTest_surface.face, 0.0f, 0.0f,
        (float)sithStarrySkyTest_canvas.rect.right, (float)sithStarrySkyTest_canvas.rect.bottom);
}

static void sithStarrySkyTest_DrawWholeSky(void)
{
    sithStarrySkyTest_ResetRecords();
    sithStarrySkyTest_AddWholeSky();
    sithStarrySky_Draw();
}

static float sithStarrySkyTest_GetCenterX(const SithStarrySkyTestRecord* pRecord)
{
    return 0.5f * (pRecord->aVertices[0].sx + pRecord->aVertices[2].sx);
}

static float sithStarrySkyTest_GetCenterY(const SithStarrySkyTestRecord* pRecord)
{
    return 0.5f * (pRecord->aVertices[0].sy + pRecord->aVertices[2].sy);
}

static float sithStarrySkyTest_SumAlpha(void)
{
    float sum = 0.0f;
    for ( size_t i = 0; i < sithStarrySkyTest_numRecords; ++i )
    {
        sum += sithStarrySkyTest_aRecords[i].aIntensities[0].alpha;
    }
    return sum;
}

TEST_GROUP(sithStarrySky);

TEST_SETUP(sithStarrySky)
{
    memset(&sithStarrySkyTest_hostServices, 0, sizeof(sithStarrySkyTest_hostServices));
    sithStarrySkyTest_hostServices.pStatusPrint  = sithStarrySkyTest_Print;
    sithStarrySkyTest_hostServices.pMessagePrint = sithStarrySkyTest_Print;
    sithStarrySkyTest_hostServices.pWarningPrint = sithStarrySkyTest_Print;
    sithStarrySkyTest_hostServices.pErrorPrint   = sithStarrySkyTest_Print;
    sithStarrySkyTest_hostServices.pDebugPrint   = sithStarrySkyTest_Print;
    sithStarrySkyTest_hostServices.pMalloc       = sithStarrySkyTest_Malloc;
    sithStarrySkyTest_hostServices.pFree         = sithStarrySkyTest_Free;

    sithStarrySkyTest_pSavedStdHS          = std_g_pHS;
    sithStarrySkyTest_pSavedSithHS         = sith_g_pHS;
    sithStarrySkyTest_pSavedWorld          = sithWorld_g_pCurrentWorld;
    sithStarrySkyTest_pSavedSithCamera     = sithCamera_g_pCurCamera;
    sithStarrySkyTest_pSavedCamera         = rdCamera_g_pCurCamera;
    sithStarrySkyTest_savedCamMatrix       = rdCamera_g_camMatrix;
    sithStarrySkyTest_savedCamPYR          = rdCamera_g_camPYR;
    sithStarrySkyTest_savedGeometryMode    = rdroid_g_curGeometryMode;
    sithStarrySkyTest_savedGameTime        = sithTime_g_secGameTime;
    sithStarrySkyTest_savedRenderGameTime  = sithTime_g_secRenderGameTime;
    std_g_pHS  = &sithStarrySkyTest_hostServices;
    sith_g_pHS = &sithStarrySkyTest_hostServices;

    memset(&sithStarrySkyTest_picture, 0, sizeof(sithStarrySkyTest_picture));
    sithStarrySkyTest_picture.type                 = VBUFFER_SOFTWARE;
    sithStarrySkyTest_picture.pPixels              = (uint8_t*)sithStarrySkyTest_aPixels;
    sithStarrySkyTest_picture.rasterInfo.width     = SITHSTARRYSKYTEST_PICSIZE;
    sithStarrySkyTest_picture.rasterInfo.height    = SITHSTARRYSKYTEST_PICSIZE;
    sithStarrySkyTest_picture.rasterInfo.rowSize   = SITHSTARRYSKYTEST_PICSIZE * sizeof(uint16_t);
    sithStarrySkyTest_picture.rasterInfo.size      = sizeof(sithStarrySkyTest_aPixels);
    sithStarrySkyTest_picture.rasterInfo.colorInfo = stdColor_cfRGB565;
    sithStarrySkyTest_FillPicture(0x0046u); // clear night blue

    memset(&sithStarrySkyTest_pictureTexture, 0, sizeof(sithStarrySkyTest_pictureTexture));
    sithStarrySkyTest_apPictureLevels[0]          = &sithStarrySkyTest_picture;
    sithStarrySkyTest_pictureTexture.apMipmaps    = sithStarrySkyTest_apPictureLevels;
    sithStarrySkyTest_pictureTexture.numMipLevels = 1;

    memset(&sithStarrySkyTest_skyMaterial, 0, sizeof(sithStarrySkyTest_skyMaterial));
    STD_STRCPY(sithStarrySkyTest_skyMaterial.aName, SITHSTARRYSKYTEST_SKYNAME);
    sithStarrySkyTest_skyMaterial.numCels   = 1;
    sithStarrySkyTest_skyMaterial.aTextures = &sithStarrySkyTest_pictureTexture;

    memset(&sithStarrySkyTest_surface, 0, sizeof(sithStarrySkyTest_surface));
    sithStarrySkyTest_surface.flags          = SITH_SURFACE_HORIZONSKY;
    sithStarrySkyTest_surface.face.pMaterial = &sithStarrySkyTest_skyMaterial;

    memset(&sithStarrySkyTest_world, 0, sizeof(sithStarrySkyTest_world));
    sithStarrySkyTest_world.aSurfaces   = &sithStarrySkyTest_surface;
    sithStarrySkyTest_world.numSurfaces = 1;
    sithWorld_g_pCurrentWorld           = &sithStarrySkyTest_world;

    memset(&sithStarrySkyTest_camera, 0, sizeof(sithStarrySkyTest_camera));
    memset(&sithStarrySkyTest_frustum, 0, sizeof(sithStarrySkyTest_frustum));
    rdCamera* pCamera = &sithStarrySkyTest_camera.rdCamera;
    pCamera->pFrustum            = &sithStarrySkyTest_frustum;
    pCamera->pFrustum->nearPlane = 0.01f;
    pCamera->pFrustum->farPlane  = 100.0f;
    pCamera->fov                 = 90.0f;
    pCamera->aspectRatio         = 1.0f;
    rdCamera_SetProjectType(pCamera, RDCAMERA_PROJECT_PERSPECTIVE);
    sithCamera_g_pCurCamera = &sithStarrySkyTest_camera;
    rdCamera_SetCurrent(pCamera);
    sithStarrySkyTest_SetCanvas(1920, 1080);

    rdroid_g_curGeometryMode             = RD_GEOMETRY_FULL;
    sithStarrySkyTest_numTextureFormats  = 4;
    sithStarrySkyTest_numTextures        = 0;
    sithStarrySkyTest_bNoSkyTexture      = false;
    sithStarrySkyTest_bCacheFull         = false;
    sithStarrySkyTest_SetTime(6.5f); // after the first shooting star, before the second
    sithRenderSky_Open(200.0f, 10.0f);
    sithStarrySkyTest_Look(30.0f, 25.0f);
    sithStarrySkyTest_ResetRecords();

    sithStarrySky_SetEnabled(true);
    sithStarrySky_Open(&sithStarrySkyTest_world);
}

TEST_TEAR_DOWN(sithStarrySky)
{
    sithStarrySky_Close();
    sithStarrySky_SetEnabled(false);
    rdroid_g_curGeometryMode     = sithStarrySkyTest_savedGeometryMode;
    sithTime_g_secGameTime       = sithStarrySkyTest_savedGameTime;
    sithTime_g_secRenderGameTime = sithStarrySkyTest_savedRenderGameTime;
    rdCamera_g_camPYR            = sithStarrySkyTest_savedCamPYR;
    rdCamera_g_camMatrix         = sithStarrySkyTest_savedCamMatrix;
    rdCamera_g_pCurCamera        = sithStarrySkyTest_pSavedCamera;
    sithCamera_g_pCurCamera      = sithStarrySkyTest_pSavedSithCamera;
    sithWorld_g_pCurrentWorld    = sithStarrySkyTest_pSavedWorld;
    sith_g_pHS                   = sithStarrySkyTest_pSavedSithHS;
    std_g_pHS                    = sithStarrySkyTest_pSavedStdHS;
}

TEST(sithStarrySky, OnlyTheNightSkyNameMatches)
{
    TEST_ASSERT_TRUE(sithStarrySky_IsNightSky("sea_sky_night_large.mat"));
    TEST_ASSERT_TRUE(sithStarrySky_IsNightSky("SEA_SKY_NIGHT_LARGE.MAT"));
    TEST_ASSERT_FALSE(sithStarrySky_IsNightSky("sea_sky_night_large"));
    TEST_ASSERT_FALSE(sithStarrySky_IsNightSky("sea_sky_night_large.mat2"));
    TEST_ASSERT_FALSE(sithStarrySky_IsNightSky("can_sky.mat"));
    TEST_ASSERT_FALSE(sithStarrySky_IsNightSky(""));
    TEST_ASSERT_FALSE(sithStarrySky_IsNightSky(NULL));
}

TEST(sithStarrySky, OffDrawsNothingAndTouchesNothing)
{
    sithStarrySky_SetEnabled(false);
    TEST_ASSERT_FALSE(sithStarrySky_IsEnabled());
    TEST_ASSERT_FALSE(sithStarrySky_IsShown());
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);

    // Switched on in the running level.
    sithStarrySky_SetEnabled(true);
    TEST_ASSERT_TRUE(sithStarrySky_IsShown());
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > 100u);

    // Switched off between the sky and the stars.
    sithStarrySkyTest_ResetRecords();
    sithStarrySkyTest_AddWholeSky();
    sithStarrySky_SetEnabled(false);
    sithStarrySky_Draw();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);
}

TEST(sithStarrySky, OtherSkiesDrawNothing)
{
    // Another sky in the night level.
    rdMaterial otherMaterial = sithStarrySkyTest_skyMaterial;
    rdFace otherFace         = sithStarrySkyTest_surface.face;
    otherFace.pMaterial      = &otherMaterial;
    sithStarrySkyTest_AddRect(&otherFace, 0.0f, 0.0f, 1920.0f, 1080.0f);
    sithStarrySky_Draw();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);

    // A level with a day sky, one whose night sky is no horizon sky, one without anything.
    STD_STRCPY(sithStarrySkyTest_skyMaterial.aName, "can_sky.mat");
    sithStarrySky_Open(&sithStarrySkyTest_world);
    TEST_ASSERT_FALSE(sithStarrySky_IsShown());
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numTextures);

    STD_STRCPY(sithStarrySkyTest_skyMaterial.aName, SITHSTARRYSKYTEST_SKYNAME);
    sithStarrySkyTest_surface.flags = SITH_SURFACE_CEILINGSKY;
    sithStarrySky_Open(&sithStarrySkyTest_world);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);

    sithStarrySky_Open(NULL);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);
}

TEST(sithStarrySky, StarsAreSkyDotsAtTheDepthOfTheSky)
{
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > 100u);
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords < SITHSTARFIELD_NUMSTARS / 2u);
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numInList); // nothing left for a later flush

    for ( size_t i = 0; i < sithStarrySkyTest_numRecords; ++i )
    {
        const SithStarrySkyTestRecord* pRecord = &sithStarrySkyTest_aRecords[i];
        TEST_ASSERT_TRUE((pRecord->flags & RD_FF_SKY_SURFACE) != 0);
        TEST_ASSERT_TRUE((pRecord->flags & RD_FF_ZWRITE_DISABLED) != 0);
        TEST_ASSERT_TRUE((pRecord->flags & RD_FF_TEX_TRANSLUCENT) != 0);
        TEST_ASSERT_TRUE((pRecord->flags & RD_FF_FOG_ENABLED) == 0);
        TEST_ASSERT_EQUAL_INT(RD_LIGHTING_LIT, pRecord->lightingMode);
        TEST_ASSERT_NOT_NULL(pRecord->pMaterial);
        TEST_ASSERT_TRUE(pRecord->pMaterial != &sithStarrySkyTest_skyMaterial);
        for ( size_t j = 0; j < 4u; ++j )
        {
            TEST_ASSERT_EQUAL_FLOAT(SITHSTARRYSKYTEST_SKYDEPTH, pRecord->aVertices[j].sz);
            TEST_ASSERT_EQUAL_FLOAT(0.78f, pRecord->aVertices[j].rhw);
            TEST_ASSERT_TRUE(pRecord->aIntensities[j].alpha > 0.0f && pRecord->aIntensities[j].alpha <= 1.0f);
        }
        const float x = sithStarrySkyTest_GetCenterX(pRecord);
        const float y = sithStarrySkyTest_GetCenterY(pRecord);
        TEST_ASSERT_TRUE(x >= 0.0f && x <= 1920.0f && y >= 0.0f && y <= 1080.0f);
    }
}

TEST(sithStarrySky, EveryStarIsOneOfTheFieldInTheViewAndOnTheSky)
{
    // Only a triangle of the screen is sky.
    StdVertexTL aVertices[3];
    memset(aVertices, 0, sizeof(aVertices));
    aVertices[1].sx = 1200.0f;
    aVertices[2].sy = 900.0f;
    sithStarrySky_AddSkyFace(&sithStarrySkyTest_surface.face, aVertices, 3u);
    sithStarrySky_Draw();

    // The same count by hand from the star field and the camera.
    const SithStar* aStars = sithStarField_GetStars();
    size_t numExpected = 0;
    for ( size_t i = 0; i < SITHSTARFIELD_NUMSTARS; ++i )
    {
        const rdMatrix34* pView = &rdCamera_g_camMatrix;
        const float depth = rdVector_Dot3(&aStars[i].dir, &pView->lvec);
        if ( depth <= 0.05f || aStars[i].brightness < 0.05f )
        {
            continue;
        }
        const float focal = rdCamera_g_pCurCamera->focalLength;
        const float x = 960.0f + rdVector_Dot3(&aStars[i].dir, &pView->rvec) / depth * focal;
        const float y = 540.0f - rdVector_Dot3(&aStars[i].dir, &pView->uvec) / depth * focal;
        if ( x > 0.0f && y > 0.0f && x / 1200.0f + y / 900.0f < 1.0f )
        {
            ++numExpected;
        }
    }
    TEST_ASSERT_TRUE(numExpected > 30u);
    TEST_ASSERT_EQUAL_UINT(numExpected, sithStarrySkyTest_numRecords);
    for ( size_t i = 0; i < sithStarrySkyTest_numRecords; ++i )
    {
        const float x = sithStarrySkyTest_GetCenterX(&sithStarrySkyTest_aRecords[i]);
        const float y = sithStarrySkyTest_GetCenterY(&sithStarrySkyTest_aRecords[i]);
        TEST_ASSERT_TRUE(x / 1200.0f + y / 900.0f < 1.001f);
    }
}

TEST(sithStarrySky, NoStarsBelowTheHorizonView)
{
    sithStarrySkyTest_Look(0.0f, -89.0f);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numRecords);
}

TEST(sithStarrySky, CloudsHideStars)
{
    sithStarrySkyTest_DrawWholeSky();
    const size_t numClear = sithStarrySkyTest_numRecords;
    const float sumClear  = sithStarrySkyTest_SumAlpha();

    sithStarrySkyTest_FillPicture(0x632Cu); // grey
    sithStarrySky_Open(&sithStarrySkyTest_world);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numRecords);

    // Without a readable picture every star gets half its light.
    sithStarrySkyTest_picture.pPixels = NULL;
    sithStarrySky_Open(&sithStarrySkyTest_world);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > numClear * 9u / 10u);
    TEST_ASSERT_FLOAT_WITHIN(0.02f * sumClear, 0.5f * sumClear, sithStarrySkyTest_SumAlpha());
}

TEST(sithStarrySky, CloudsFollowThePictureOnTheScreen)
{
    // The left half of the picture is cloud: a star shows only where the sky's own mapping, with its
    // scroll offset, reads from the right half.
    for ( size_t i = 0; i < STD_ARRAYLEN(sithStarrySkyTest_aPixels); ++i )
    {
        if ( i % SITHSTARRYSKYTEST_PICSIZE < SITHSTARRYSKYTEST_PICSIZE / 2u )
        {
            sithStarrySkyTest_aPixels[i] = 0x632Cu;
        }
    }
    sithStarrySkyTest_world.horizonSkyOffset.x = 0.3f;
    sithStarrySky_Open(&sithStarrySkyTest_world);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > 50u);

    for ( size_t i = 0; i < sithStarrySkyTest_numRecords; ++i )
    {
        rdVector3 position = { sithStarrySkyTest_GetCenterX(&sithStarrySkyTest_aRecords[i]),
            sithStarrySkyTest_GetCenterY(&sithStarrySkyTest_aRecords[i]), 0.0f };
        StdVertexTL vertex;
        rdCacheProcEntry entry;
        memset(&entry, 0, sizeof(entry));
        entry.aVertices = &vertex;
        sithRenderSky_HorizonFaceToPlane(&entry, &sithStarrySkyTest_surface.face, &position, 1u);
        const float u = vertex.tu - floorf(vertex.tu);
        TEST_ASSERT_TRUE(u > 0.48f || u < 0.02f);
    }
}

TEST(sithStarrySky, TexCoordIsTheOneOfTheSkyFace)
{
    sithStarrySkyTest_world.horizonSkyOffset.x = 0.7f;
    sithStarrySkyTest_world.horizonSkyOffset.y = -0.2f;
    sithStarrySkyTest_surface.face.texVertOffset.x = 0.05f;
    sithStarrySkyTest_surface.face.texVertOffset.y = 0.15f;
    sithStarrySkyTest_camera.lookPYR.roll = 17.0f;
    sithRenderSky_Update();

    rdVector3 aPositions[3] = { { 0.0f, 0.0f, 0.0f }, { 1900.0f, 33.0f, 0.0f }, { 700.0f, 1080.0f, 0.0f } };
    StdVertexTL aVertices[3];
    rdCacheProcEntry entry;
    memset(&entry, 0, sizeof(entry));
    entry.aVertices = aVertices;
    sithRenderSky_HorizonFaceToPlane(&entry, &sithStarrySkyTest_surface.face, aPositions, 3u);
    for ( size_t i = 0; i < 3u; ++i )
    {
        rdVector2 texCoord;
        sithRenderSky_GetHorizonTexCoord(&sithStarrySkyTest_surface.face, aPositions[i].x, aPositions[i].y, &texCoord);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, aVertices[i].tu, texCoord.x);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, aVertices[i].tv, texCoord.y);
    }
}

TEST(sithStarrySky, SameTimeSamePictureAndTheWorldStaysAsItIs)
{
    const SithWorld worldBefore      = sithStarrySkyTest_world;
    const SithSurface surfaceBefore = sithStarrySkyTest_surface;
    sithStarrySkyTest_DrawWholeSky();
    const size_t numRecords = sithStarrySkyTest_numRecords;
    memcpy(sithStarrySkyTest_aSavedRecords, sithStarrySkyTest_aRecords, numRecords * sizeof(SithStarrySkyTestRecord));

    // Another time in between, and a closed and reopened level, as loading a save does.
    sithStarrySkyTest_SetTime(7.0f);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(memcmp(sithStarrySkyTest_aSavedRecords, sithStarrySkyTest_aRecords,
        numRecords * sizeof(SithStarrySkyTestRecord)) != 0);
    sithStarrySky_Close();
    sithStarrySky_Open(&sithStarrySkyTest_world);

    sithStarrySkyTest_SetTime(6.5f);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(numRecords, sithStarrySkyTest_numRecords);
    TEST_ASSERT_EQUAL_MEMORY(sithStarrySkyTest_aSavedRecords, sithStarrySkyTest_aRecords,
        numRecords * sizeof(SithStarrySkyTestRecord));
    TEST_ASSERT_EQUAL_MEMORY(&worldBefore, &sithStarrySkyTest_world, sizeof(worldBefore));
    TEST_ASSERT_EQUAL_MEMORY(&surfaceBefore, &sithStarrySkyTest_surface, sizeof(surfaceBefore));
}

TEST(sithStarrySky, NoStarIsThinnerThanTheFloor)
{
    sithStarrySkyTest_DrawWholeSky();
    const float sumLarge = sithStarrySkyTest_SumAlpha();

    sithStarrySkyTest_SetCanvas(640, 480);
    sithStarrySkyTest_Look(30.0f, 25.0f);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > 50u);
    for ( size_t i = 0; i < sithStarrySkyTest_numRecords; ++i )
    {
        const SithStarrySkyTestRecord* pRecord = &sithStarrySkyTest_aRecords[i];
        // A dot's quad is three widths wide.
        TEST_ASSERT_TRUE(pRecord->aVertices[2].sx - pRecord->aVertices[0].sx >= 3.0f * SITHSTARFIELD_MINPIXELSIZE - 1e-3f);
    }
    TEST_ASSERT_TRUE(sithStarrySkyTest_SumAlpha() < 0.7f * sumLarge); // fainter instead
}

TEST(sithStarrySky, AShootingStarIsAStripWithADot)
{
    // The middle of the first shooting star, looking straight at it.
    SithShootingStar streak;
    double t = 0.0;
    while ( !sithStarField_GetShootingStar(t, &streak) || streak.brightness < 0.9f )
    {
        t += 0.01;
        TEST_ASSERT_TRUE(t < 7.0);
    }
    rdVector3 head;
    sithStarField_GetPathDir(&streak, streak.headAngle, &head);
    sithStarrySkyTest_SetTime((float)t);
    sithStarrySkyTest_Look(atan2f(-head.x, head.y) * 57.29578f, asinf(head.z) * 57.29578f);
    sithStarrySkyTest_DrawWholeSky();

    size_t numStrips   = 0;
    float lastAlpha    = 0.0f;
    float lastX        = 0.0f;
    float lastY        = 0.0f;
    for ( size_t i = 0; i < sithStarrySkyTest_numRecords; ++i )
    {
        const SithStarrySkyTestRecord* pRecord = &sithStarrySkyTest_aRecords[i];
        if ( pRecord->lightingMode != RD_LIGHTING_GOURAUD )
        {
            continue;
        }
        ++numStrips;
        TEST_ASSERT_EQUAL_FLOAT(SITHSTARRYSKYTEST_SKYDEPTH, pRecord->aVertices[0].sz);
        TEST_ASSERT_TRUE((pRecord->flags & RD_FF_FOG_ENABLED) == 0);
        TEST_ASSERT_TRUE(pRecord->aIntensities[2].alpha > pRecord->aIntensities[0].alpha);
        TEST_ASSERT_TRUE(pRecord->aIntensities[0].alpha >= lastAlpha);
        lastAlpha = pRecord->aIntensities[2].alpha;
        lastX     = 0.5f * (pRecord->aVertices[2].sx + pRecord->aVertices[3].sx);
        lastY     = 0.5f * (pRecord->aVertices[2].sy + pRecord->aVertices[3].sy);
    }
    TEST_ASSERT_EQUAL_UINT(6u, numStrips);
    TEST_ASSERT_TRUE(lastAlpha > 0.7f);
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 960.0f, lastX);
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 540.0f, lastY);

    // The dot at the head comes last.
    const SithStarrySkyTestRecord* pDot = &sithStarrySkyTest_aRecords[sithStarrySkyTest_numRecords - 1u];
    TEST_ASSERT_EQUAL_INT(RD_LIGHTING_LIT, pDot->lightingMode);
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 960.0f, sithStarrySkyTest_GetCenterX(pDot));
}

TEST(sithStarrySky, FacesAreForgottenAfterTheDraw)
{
    sithStarrySkyTest_DrawWholeSky();
    sithStarrySkyTest_ResetRecords();
    sithStarrySky_Draw();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);

    // And by a level change in between.
    sithStarrySkyTest_AddWholeSky();
    sithStarrySky_Close();
    sithStarrySky_Draw();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);
}

TEST(sithStarrySky, StaysWithinItsLimits)
{
    sithStarrySkyTest_DrawWholeSky();
    const size_t numWhole = sithStarrySkyTest_numRecords;
    TEST_ASSERT_TRUE(sithStarrySkyTest_numFlushes >= (numWhole + SITHSTARRYSKYTEST_LISTSIZE - 1u) / SITHSTARRYSKYTEST_LISTSIZE);

    // Many more faces than are remembered: narrow columns that make up the whole screen. The places
    // are then incomplete, so the depth test alone has to decide and no star may be lost.
    sithStarrySkyTest_ResetRecords();
    for ( size_t i = 0; i < 960u; ++i )
    {
        sithStarrySkyTest_AddRect(&sithStarrySkyTest_surface.face, (float)i * 2.0f, 0.0f, (float)i * 2.0f + 2.0f, 1080.0f);
    }
    sithStarrySky_Draw();
    TEST_ASSERT_EQUAL_UINT(numWhole, sithStarrySkyTest_numRecords);

    // Faces with fewer than three vertices are no faces.
    StdVertexTL aVertices[2];
    memset(aVertices, 0, sizeof(aVertices));
    sithStarrySkyTest_ResetRecords();
    sithStarrySky_AddSkyFace(&sithStarrySkyTest_surface.face, aVertices, 2u);
    sithStarrySky_Draw();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);

    // rdCache without room.
    sithStarrySkyTest_bCacheFull = true;
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numRecords);
}

TEST(sithStarrySky, NothingWithoutTexturesOrInDebugViews)
{
    rdroid_g_curGeometryMode = RD_GEOMETRY_WIREFRAME;
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);
    rdroid_g_curGeometryMode = RD_GEOMETRY_FULL;

    TEST_ASSERT_EQUAL_UINT(2u, sithStarrySkyTest_numTextures);
    sithStarrySky_Close();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numTextures);
    sithStarrySky_Close();

    sithStarrySkyTest_numTextureFormats = 0;
    sithStarrySky_Open(&sithStarrySkyTest_world);
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numTextures);
    TEST_ASSERT_FALSE(sithStarrySky_IsShown());
    TEST_ASSERT_EQUAL_PTR(&sithStarrySkyTest_skyMaterial, sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial));
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);
}

TEST(sithStarrySky, TheSkyIsDrawnWithACleanCopy)
{
    sithStarrySkyTest_aPixels[SITHSTARRYSKYTEST_STARTEXEL] = 0xFFFFu;
    const rdMaterial before = sithStarrySkyTest_skyMaterial;
    sithStarrySky_Open(&sithStarrySkyTest_world);

    rdMaterial* pClean = sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial);
    TEST_ASSERT_NOT_NULL(pClean);
    TEST_ASSERT_TRUE(pClean != &sithStarrySkyTest_skyMaterial);
    TEST_ASSERT_TRUE(pClean->aTextures && pClean->aTextures != &sithStarrySkyTest_pictureTexture);
    TEST_ASSERT_EQUAL_UINT(1u, pClean->numCels);
    TEST_ASSERT_EQUAL_UINT32(sithStarrySkyTest_skyMaterial.width, pClean->width);
    TEST_ASSERT_EQUAL_UINT32(sithStarrySkyTest_skyMaterial.height, pClean->height);
    TEST_ASSERT_TRUE(STD_GETRED(sithStarrySkyTest_cleanTexel) < 8u); // the painted star is gone

    // The game's own material and picture stay, and the faces are still known by that material.
    TEST_ASSERT_EQUAL_MEMORY(&before, &sithStarrySkyTest_skyMaterial, sizeof(before));
    TEST_ASSERT_EQUAL_HEX16(0xFFFFu, sithStarrySkyTest_aPixels[SITHSTARRYSKYTEST_STARTEXEL]);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > 100u);

    // Other materials are their own.
    rdMaterial otherMaterial = sithStarrySkyTest_skyMaterial;
    TEST_ASSERT_EQUAL_PTR(&otherMaterial, sithStarrySky_GetSkyMaterial(&otherMaterial));
    TEST_ASSERT_NULL(sithStarrySky_GetSkyMaterial(NULL));

    sithStarrySky_SetEnabled(false);
    TEST_ASSERT_EQUAL_PTR(&sithStarrySkyTest_skyMaterial, sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial));
    sithStarrySky_SetEnabled(true);
    TEST_ASSERT_EQUAL_PTR(pClean, sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial));
    sithStarrySky_Close();
    TEST_ASSERT_EQUAL_PTR(&sithStarrySkyTest_skyMaterial, sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial));
    TEST_ASSERT_NULL(sithStarrySky_GetSkyMaterial(NULL));
}

TEST(sithStarrySky, NothingIsMadeUntilTheOptionIsOn)
{
    sithStarrySky_SetEnabled(false);
    sithStarrySky_Open(&sithStarrySkyTest_world);
    TEST_ASSERT_EQUAL_PTR(&sithStarrySkyTest_skyMaterial, sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial));
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numTextures);
    TEST_ASSERT_EQUAL_UINT(0u, sithStarrySkyTest_numCalls);

    sithStarrySky_SetEnabled(true);
    TEST_ASSERT_TRUE(sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial) != &sithStarrySkyTest_skyMaterial);
    TEST_ASSERT_EQUAL_UINT(2u, sithStarrySkyTest_numTextures);
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > 100u);
    TEST_ASSERT_EQUAL_UINT(2u, sithStarrySkyTest_numTextures); // once
}

TEST(sithStarrySky, WithoutACopyThePictureStaysAndTheStarsShow)
{
    // The texture can't be made.
    sithStarrySkyTest_bNoSkyTexture = true;
    sithStarrySky_Open(&sithStarrySkyTest_world);
    TEST_ASSERT_TRUE(sithStarrySky_IsShown());
    TEST_ASSERT_EQUAL_PTR(&sithStarrySkyTest_skyMaterial, sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial));
    sithStarrySkyTest_DrawWholeSky();
    TEST_ASSERT_TRUE(sithStarrySkyTest_numRecords > 100u);

    // The picture can't be read.
    sithStarrySkyTest_bNoSkyTexture   = false;
    sithStarrySkyTest_picture.pPixels = NULL;
    sithStarrySky_Open(&sithStarrySkyTest_world);
    TEST_ASSERT_TRUE(sithStarrySky_IsShown());
    TEST_ASSERT_EQUAL_PTR(&sithStarrySkyTest_skyMaterial, sithStarrySky_GetSkyMaterial(&sithStarrySkyTest_skyMaterial));
    TEST_ASSERT_EQUAL_UINT(1u, sithStarrySkyTest_numTextures);
}

// The part of the screen that stars light above the luminance (0.4) at which the renderer's sky mask
// starts to see a sun must stay under 0.0002, where its light shafts and lens flare begin
// (stdRenderBabylonSkyLight.cpp).
TEST(sithStarrySky, StarsNeverLookLikeASun)
{
    static const int aSizes[][2] = { { 640, 480 }, { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 } };
    double worst = 0.0;
    for ( size_t sizeNum = 0; sizeNum < STD_ARRAYLEN(aSizes); ++sizeNum )
    {
        sithStarrySkyTest_SetCanvas(aSizes[sizeNum][0], aSizes[sizeNum][1]);
        for ( int yaw = 0; yaw < 360; yaw += 30 )
        {
            sithStarrySkyTest_Look((float)yaw, 35.0f);
            sithStarrySkyTest_DrawWholeSky();
            double area = 0.0;
            for ( size_t i = 0; i < sithStarrySkyTest_numRecords; ++i )
            {
                const SithStarrySkyTestRecord* pRecord = &sithStarrySkyTest_aRecords[i];
                const double alpha = pRecord->aIntensities[0].alpha;
                const double width = (pRecord->aVertices[2].sx - pRecord->aVertices[0].sx) / 3.0;
                // Over a sky of luminance 0.06 the curve alpha * exp(-4 ln2 r^2 / width^2) reaches 0.4 at r.
                const double needed = (0.4 - 0.06) / (1.0 - 0.06);
                if ( alpha > needed )
                {
                    area += 3.14159265 * width * width * log(alpha / needed) / 2.7725887;
                }
            }
            worst = fmax(worst, area / ((double)aSizes[sizeNum][0] * aSizes[sizeNum][1]));
        }
    }
    TEST_ASSERT_TRUE(worst > 0.0);
    TEST_ASSERT_TRUE(worst < 0.00015);
}

TEST_GROUP_RUNNER(sithStarrySky)
{
    RUN_TEST_CASE(sithStarrySky, OnlyTheNightSkyNameMatches);
    RUN_TEST_CASE(sithStarrySky, OffDrawsNothingAndTouchesNothing);
    RUN_TEST_CASE(sithStarrySky, OtherSkiesDrawNothing);
    RUN_TEST_CASE(sithStarrySky, StarsAreSkyDotsAtTheDepthOfTheSky);
    RUN_TEST_CASE(sithStarrySky, EveryStarIsOneOfTheFieldInTheViewAndOnTheSky);
    RUN_TEST_CASE(sithStarrySky, NoStarsBelowTheHorizonView);
    RUN_TEST_CASE(sithStarrySky, CloudsHideStars);
    RUN_TEST_CASE(sithStarrySky, CloudsFollowThePictureOnTheScreen);
    RUN_TEST_CASE(sithStarrySky, TexCoordIsTheOneOfTheSkyFace);
    RUN_TEST_CASE(sithStarrySky, SameTimeSamePictureAndTheWorldStaysAsItIs);
    RUN_TEST_CASE(sithStarrySky, NoStarIsThinnerThanTheFloor);
    RUN_TEST_CASE(sithStarrySky, AShootingStarIsAStripWithADot);
    RUN_TEST_CASE(sithStarrySky, FacesAreForgottenAfterTheDraw);
    RUN_TEST_CASE(sithStarrySky, StaysWithinItsLimits);
    RUN_TEST_CASE(sithStarrySky, NothingWithoutTexturesOrInDebugViews);
    RUN_TEST_CASE(sithStarrySky, TheSkyIsDrawnWithACleanCopy);
    RUN_TEST_CASE(sithStarrySky, NothingIsMadeUntilTheOptionIsOn);
    RUN_TEST_CASE(sithStarrySky, WithoutACopyThePictureStaysAndTheStarsShow);
    RUN_TEST_CASE(sithStarrySky, StarsNeverLookLikeASun);
}
