// Added: the flat item icon image helpers and the icon maker, with the engine calls stubbed like
// JonesHudTest.c does. No game files, renderer or window are needed.
#include <unity_fixture.h>

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <j3dcore/j3d.h>
#include <std/General/std.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdMemory.h>
#include <std/General/std3D.h>

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdModel3.h>
#include <rdroid/Raster/rdCache.h>
#include <sith/World/sithWorld.h>

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesHudIconImage.h>
#include <Jones3D/Display/JonesHudIcons.h>
#include <Jones3D/Display/JonesItemRow.h>

#include "stdGeneralTest.h"

// The maker's engine dependencies are replaced with the host stubs below, so the real maker runs
// without a renderer, HUD or world.
#define JonesHud_GetMenuItemIcon JonesHudIconsTest_GetMenuItemIcon
#define JonesHud_GetHudCamera JonesHudIconsTest_GetHudCamera
#define JonesItemRowGame_CollectCarried JonesHudIconsTest_CollectCarried
#define stdDisplay_GetBackBufferSize JonesHudIconsTest_GetBackBufferSize
#define std3D_ClearZBuffer JonesHudIconsTest_ClearZBuffer
#define std3D_StartScene JonesHudIconsTest_StartScene
#define std3D_BeginHudLayer JonesHudIconsTest_BeginHudLayer
#define std3D_EndHudLayer JonesHudIconsTest_EndHudLayer
#define std3D_EndScene JonesHudIconsTest_EndScene
#define std3D_ReadHudLayer JonesHudIconsTest_ReadHudLayer
#define rdCache_AdvanceFrame JonesHudIconsTest_AdvanceFrame
#define rdCache_FlushAlpha JonesHudIconsTest_FlushAlpha
#define rdCache_Flush JonesHudIconsTest_Flush
#define rdCamera_g_pCurCamera JonesHudIconsTest_pCurCamera
#define rdCamera_g_camMatrix JonesHudIconsTest_camMatrix
#define rdCamera_g_camPYR JonesHudIconsTest_camPyr
#define rdCamera_SetCurrent JonesHudIconsTest_SetCurrent
#define rdCamera_Update JonesHudIconsTest_UpdateCamera
#define rdGetLitFaces JonesHudIconsTest_GetLitFaces
#define rdSetLitFaces JonesHudIconsTest_SetLitFaces
#define rdGetRenterOptions JonesHudIconsTest_GetRenderOptions
#define rdSetRenderOptions JonesHudIconsTest_SetRenderOptions
#define rdGetLightingMode JonesHudIconsTest_GetLightingMode
#define rdSetLightingMode JonesHudIconsTest_SetLightingMode
#define rdModel3_Draw JonesHudIconsTest_DrawModel
#define sithWorld_g_pCurrentWorld JonesHudIconsTest_pWorld

// The renamed declarations the included maker calls; the engine headers above were included under
// their original names, so these stand in for them.
void JonesHudIconsTest_ClearZBuffer(void);
int JonesHudIconsTest_StartScene(void);
void JonesHudIconsTest_BeginHudLayer(void);
void JonesHudIconsTest_EndHudLayer(void);
void JonesHudIconsTest_EndScene(void);
bool JonesHudIconsTest_ReadHudLayer(uint8_t* pOutBgra, uint32_t width, uint32_t height);
void JonesHudIconsTest_AdvanceFrame(void);
void JonesHudIconsTest_FlushAlpha(void);
void JonesHudIconsTest_Flush(void);
void J3DAPI JonesHudIconsTest_GetBackBufferSize(uint32_t* pWidth, uint32_t* pHeight);
bool J3DAPI JonesHudIconsTest_GetHudCamera(rdCamera** ppCamera, rdMatrix34* pOutMatrix);
bool J3DAPI JonesHudIconsTest_GetMenuItemIcon(int menuId, rdThing** ppIcon, rdVector3* pOutDefaultPyr);
size_t JonesHudIconsTest_CollectCarried(JonesItemRowItem* aOut, size_t maxCount);
void J3DAPI JonesHudIconsTest_SetCurrent(rdCamera* pCamera);
void J3DAPI JonesHudIconsTest_UpdateCamera(const rdMatrix34* pMatrix);
bool JonesHudIconsTest_GetLitFaces(void);
void JonesHudIconsTest_SetLitFaces(bool bEnable);
rdRoidFlags J3DAPI JonesHudIconsTest_GetRenderOptions(void);
void J3DAPI JonesHudIconsTest_SetRenderOptions(rdRoidFlags options);
rdLightMode JonesHudIconsTest_GetLightingMode(void);
void J3DAPI JonesHudIconsTest_SetLightingMode(rdLightMode mode);
int J3DAPI JonesHudIconsTest_DrawModel(rdThing* pThing, const rdMatrix34* pPlacement);
extern rdCamera* JonesHudIconsTest_pCurCamera;
extern rdMatrix34 JonesHudIconsTest_camMatrix;
extern rdVector3 JonesHudIconsTest_camPyr;
extern SithWorld* JonesHudIconsTest_pWorld;
#include "../JonesHudIcons.c"
#undef JonesHud_GetMenuItemIcon
#undef JonesHud_GetHudCamera
#undef JonesItemRowGame_CollectCarried
#undef stdDisplay_GetBackBufferSize
#undef std3D_ClearZBuffer
#undef std3D_StartScene
#undef std3D_BeginHudLayer
#undef std3D_EndHudLayer
#undef std3D_EndScene
#undef std3D_ReadHudLayer
#undef rdCache_AdvanceFrame
#undef rdCache_FlushAlpha
#undef rdCache_Flush
#undef rdCamera_g_pCurCamera
#undef rdCamera_g_camMatrix
#undef rdCamera_g_camPYR
#undef rdCamera_SetCurrent
#undef rdCamera_Update
#undef rdGetLitFaces
#undef rdSetLitFaces
#undef rdGetRenterOptions
#undef rdSetRenderOptions
#undef rdGetLightingMode
#undef rdSetLightingMode
#undef rdModel3_Draw
#undef sithWorld_g_pCurrentWorld

// ---- Maker host stubs ----

rdCamera* JonesHudIconsTest_pCurCamera;
rdMatrix34 JonesHudIconsTest_camMatrix;
rdVector3 JonesHudIconsTest_camPyr;
SithWorld* JonesHudIconsTest_pWorld;

static rdCamera JonesHudIconsTest_hudCamera;
static rdMatrix34 JonesHudIconsTest_hudMatrix;
static rdCamera JonesHudIconsTest_savedCamera;
static rdMatrix34 JonesHudIconsTest_savedCamMatrix;
static rdVector3 JonesHudIconsTest_savedCamPyr;
#define JONESHUDICONS_TEST_NUM 18
static const int JonesHudIconsTest_aMenuIds[JONESHUDICONS_TEST_NUM] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 40, 21, 22, 23, 24, 25,
};
static const int JonesHudIconsTest_aInventoryIds[JONESHUDICONS_TEST_NUM] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 10, 13, 49, 48, 39, 38, 46,
};
static rdThing JonesHudIconsTest_aIcons[JONESHUDICONS_TEST_NUM];
static rdModel3 JonesHudIconsTest_aModels[JONESHUDICONS_TEST_NUM];
static bool JonesHudIconsTest_aDrawn[JONESHUDICONS_TEST_NUM];
static rdMatrix34 JonesHudIconsTest_aPlacements[JONESHUDICONS_TEST_NUM];

static uint32_t JonesHudIconsTest_width  = 640u;
static uint32_t JonesHudIconsTest_height = 480u;
static bool JonesHudIconsTest_bReadOk    = true;
static bool JonesHudIconsTest_bHudOpen   = true;
static bool JonesHudIconsTest_bMenuOk    = true;
static int JonesHudIconsTest_missingMenu = -1;
static bool JonesHudIconsTest_bClearRect = false;
static uint32_t JonesHudIconsTest_clearX;
static uint32_t JonesHudIconsTest_clearY;
static uint32_t JonesHudIconsTest_clearWidth;
static uint32_t JonesHudIconsTest_clearHeight;
static bool JonesHudIconsTest_bLitFaces  = true;
static rdRoidFlags JonesHudIconsTest_renderOptions = RDROID_BACKFACE_CULLING_ENABLED;
static rdLightMode JonesHudIconsTest_lightingMode  = RD_LIGHTING_LIT;
static bool JonesHudIconsTest_bRenderStateExact      = true;
static bool JonesHudIconsTest_bDrawSawRenderState    = false;
static bool JonesHudIconsTest_bFlushAlphaSawRenderState = false;
static bool JonesHudIconsTest_bFlushSawRenderState   = false;
static bool JonesHudIconsTest_bInScene   = false;
static bool JonesHudIconsTest_bHudLayer  = false;

static size_t JonesHudIconsTest_numClearZ;
static size_t JonesHudIconsTest_numStartScene;
static size_t JonesHudIconsTest_numBeginHud;
static size_t JonesHudIconsTest_numEndHud;
static size_t JonesHudIconsTest_numEndScene;
static size_t JonesHudIconsTest_numReadHud;
static size_t JonesHudIconsTest_numAdvance;
static size_t JonesHudIconsTest_numFlushAlpha;
static size_t JonesHudIconsTest_numFlush;
static size_t JonesHudIconsTest_numSetCurrent;
static size_t JonesHudIconsTest_numUpdateCamera;
static size_t JonesHudIconsTest_numDraw;
static size_t JonesHudIconsTest_numFetchIcon;
static size_t JonesHudIconsTest_numOrderErrors;
static bool JonesHudIconsTest_bDrawSawUnlit;
static bool JonesHudIconsTest_bDrawSawHudCamera;
static int JonesHudIconsTest_aFetchedMenus[64];

// Added: a perspective projection where a camera-facing cell plane tiles but a cube's near face
// would project into the neighbouring cell.
static const float JonesHudIconsTest_kFocal = 3600.0f;
static void JonesHudIconsTest_Project(rdVector3* pDest, const rdVector3* pSrc)
{
    if ( pSrc->y <= 0.0f )
    {
        pDest->x = -100000.0f;
        pDest->y = -100000.0f;
        pDest->z = 0.0f;
        return;
    }
    pDest->x = (float)JonesHudIconsTest_width * 0.5f + (pSrc->x / pSrc->y) * JonesHudIconsTest_kFocal;
    pDest->y = (float)JonesHudIconsTest_height * 0.5f - (pSrc->z / pSrc->y) * JonesHudIconsTest_kFocal;
    pDest->z = 1.0f / pSrc->y;
}

void J3DAPI JonesHudIconsTest_GetBackBufferSize(uint32_t* pWidth, uint32_t* pHeight)
{
    *pWidth  = JonesHudIconsTest_width;
    *pHeight = JonesHudIconsTest_height;
}

bool J3DAPI JonesHudIconsTest_GetHudCamera(rdCamera** ppCamera, rdMatrix34* pOutMatrix)
{
    if ( !JonesHudIconsTest_bHudOpen )
    {
        return false;
    }
    *ppCamera   = &JonesHudIconsTest_hudCamera;
    *pOutMatrix = JonesHudIconsTest_hudMatrix;
    return true;
}

size_t JonesHudIconsTest_CollectCarried(JonesItemRowItem* aOut, size_t maxCount)
{
    (void)aOut;
    (void)maxCount;
    return 0;
}

bool J3DAPI JonesHudIconsTest_GetMenuItemIcon(int menuId, rdThing** ppIcon, rdVector3* pOutDefaultPyr)
{
    if ( !JonesHudIconsTest_bMenuOk || menuId == JonesHudIconsTest_missingMenu )
    {
        return false;
    }

    size_t index = JONESHUDICONS_TEST_NUM;
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        if ( JonesHudIconsTest_aMenuIds[i] == menuId )
        {
            index = i;
            break;
        }
    }
    TEST_ASSERT_TRUE(index < JONESHUDICONS_TEST_NUM);

    TEST_ASSERT_TRUE(JonesHudIconsTest_numFetchIcon < STD_ARRAYLEN(JonesHudIconsTest_aFetchedMenus));
    JonesHudIconsTest_aFetchedMenus[JonesHudIconsTest_numFetchIcon++] = menuId;
    *ppIcon = &JonesHudIconsTest_aIcons[index];
    pOutDefaultPyr->x = 11.0f;
    pOutDefaultPyr->y = 22.0f;
    pOutDefaultPyr->z = 33.0f;
    return true;
}

void JonesHudIconsTest_ClearZBuffer(void)
{
    if ( JonesHudIconsTest_bInScene )
    {
        ++JonesHudIconsTest_numOrderErrors;
    }
    ++JonesHudIconsTest_numClearZ;
}

int JonesHudIconsTest_StartScene(void)
{
    if ( JonesHudIconsTest_bInScene )
    {
        ++JonesHudIconsTest_numOrderErrors;
    }
    JonesHudIconsTest_bInScene = true;
    ++JonesHudIconsTest_numStartScene;
    return 0;
}

void JonesHudIconsTest_BeginHudLayer(void)
{
    if ( !JonesHudIconsTest_bInScene || JonesHudIconsTest_bHudLayer )
    {
        ++JonesHudIconsTest_numOrderErrors;
    }
    JonesHudIconsTest_bHudLayer = true;
    ++JonesHudIconsTest_numBeginHud;
}

void JonesHudIconsTest_EndHudLayer(void)
{
    if ( !JonesHudIconsTest_bHudLayer )
    {
        ++JonesHudIconsTest_numOrderErrors;
    }
    JonesHudIconsTest_bHudLayer = false;
    ++JonesHudIconsTest_numEndHud;
}

void JonesHudIconsTest_EndScene(void)
{
    if ( !JonesHudIconsTest_bInScene || JonesHudIconsTest_bHudLayer )
    {
        ++JonesHudIconsTest_numOrderErrors;
    }
    JonesHudIconsTest_bInScene = false;
    ++JonesHudIconsTest_numEndScene;
}

bool JonesHudIconsTest_ReadHudLayer(uint8_t* pOutBgra, uint32_t width, uint32_t height)
{
    ++JonesHudIconsTest_numReadHud;
    if ( !JonesHudIconsTest_bReadOk )
    {
        return false;
    }
    if ( !pOutBgra || width != JonesHudIconsTest_width || height != JonesHudIconsTest_height )
    {
        return false;
    }

    for ( uint32_t y = 0; y < height; ++y )
    {
        for ( uint32_t x = 0; x < width; ++x )
        {
            uint8_t* pPixel = pOutBgra + ((size_t)y * width + x) * 4u;
            const bool bClear = JonesHudIconsTest_bClearRect
                && x >= JonesHudIconsTest_clearX && y >= JonesHudIconsTest_clearY
                && x < JonesHudIconsTest_clearX + JonesHudIconsTest_clearWidth
                && y < JonesHudIconsTest_clearY + JonesHudIconsTest_clearHeight;
            if ( bClear )
            {
                pPixel[0] = pPixel[1] = pPixel[2] = pPixel[3] = 0u;
            }
            else
            {
                // Encode the sheet coordinate in the three colour bytes (after the maker swaps R and B).
                const uint32_t value = (y << 12) | x;
                pPixel[0] = (uint8_t)(value >> 16); // B becomes R after the swap
                pPixel[1] = (uint8_t)(value >> 8);
                pPixel[2] = (uint8_t)value;         // R becomes B after the swap
                pPixel[3] = 255u;
            }
        }
    }
    return true;
}

void JonesHudIconsTest_AdvanceFrame(void)
{
    ++JonesHudIconsTest_numAdvance;
}

static bool JonesHudIconsTest_HasIconRenderState(void)
{
    const rdRoidFlags expectedOptions = (rdRoidFlags)(RDROID_BACKFACE_CULLING_ENABLED
        | RDROID_USE_AMBIENT_CAMERA_LIGHT);
    return JonesHudIconsTest_renderOptions == expectedOptions
        && JonesHudIconsTest_lightingMode == RD_LIGHTING_GOURAUD;
}

void JonesHudIconsTest_FlushAlpha(void)
{
    ++JonesHudIconsTest_numFlushAlpha;
    JonesHudIconsTest_bFlushAlphaSawRenderState = JonesHudIconsTest_HasIconRenderState();
    JonesHudIconsTest_bRenderStateExact &= JonesHudIconsTest_bFlushAlphaSawRenderState;
}

void JonesHudIconsTest_Flush(void)
{
    ++JonesHudIconsTest_numFlush;
    JonesHudIconsTest_bFlushSawRenderState = JonesHudIconsTest_HasIconRenderState();
    JonesHudIconsTest_bRenderStateExact &= JonesHudIconsTest_bFlushSawRenderState;
}

void J3DAPI JonesHudIconsTest_SetCurrent(rdCamera* pCamera)
{
    ++JonesHudIconsTest_numSetCurrent;
    JonesHudIconsTest_pCurCamera = pCamera;
}

void J3DAPI JonesHudIconsTest_UpdateCamera(const rdMatrix34* pMatrix)
{
    ++JonesHudIconsTest_numUpdateCamera;
    JonesHudIconsTest_camMatrix = *pMatrix;
    JonesHudIconsTest_camPyr.x  = 7.0f;
    JonesHudIconsTest_camPyr.y  = 8.0f;
    JonesHudIconsTest_camPyr.z  = 9.0f;
}

bool JonesHudIconsTest_GetLitFaces(void)
{
    return JonesHudIconsTest_bLitFaces;
}

void JonesHudIconsTest_SetLitFaces(bool bEnable)
{
    JonesHudIconsTest_bLitFaces = bEnable;
}

rdRoidFlags J3DAPI JonesHudIconsTest_GetRenderOptions(void)
{
    return JonesHudIconsTest_renderOptions;
}

void J3DAPI JonesHudIconsTest_SetRenderOptions(rdRoidFlags options)
{
    JonesHudIconsTest_renderOptions = options;
}

rdLightMode JonesHudIconsTest_GetLightingMode(void)
{
    return JonesHudIconsTest_lightingMode;
}

void J3DAPI JonesHudIconsTest_SetLightingMode(rdLightMode mode)
{
    JonesHudIconsTest_lightingMode = mode;
}

int J3DAPI JonesHudIconsTest_DrawModel(rdThing* pThing, const rdMatrix34* pPlacement)
{
    size_t index = JONESHUDICONS_TEST_NUM;
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        if ( pThing == &JonesHudIconsTest_aIcons[i] )
        {
            index = i;
            break;
        }
    }
    TEST_ASSERT_TRUE(index < JONESHUDICONS_TEST_NUM);
    JonesHudIconsTest_aDrawn[index]      = true;
    JonesHudIconsTest_aPlacements[index] = *pPlacement;
    ++JonesHudIconsTest_numDraw;
    JonesHudIconsTest_bDrawSawUnlit      = !JonesHudIconsTest_bLitFaces;
    JonesHudIconsTest_bDrawSawHudCamera  = JonesHudIconsTest_pCurCamera == &JonesHudIconsTest_hudCamera;
    JonesHudIconsTest_bDrawSawRenderState = JonesHudIconsTest_HasIconRenderState();
    JonesHudIconsTest_bRenderStateExact &= JonesHudIconsTest_bDrawSawRenderState;
    return 1;
}

static void JonesHudIconsTest_ResetStubs(void)
{
    static SithWorld testWorld;
    memset(&JonesHudIconsTest_hudCamera, 0, sizeof(JonesHudIconsTest_hudCamera));
    rdMatrix_Identity34(&JonesHudIconsTest_hudCamera.viewMatrix);
    JonesHudIconsTest_hudCamera.viewMatrix.dvec.x = 0.0f;
    JonesHudIconsTest_hudCamera.viewMatrix.dvec.y = 2.0f; // camera distance where cube bounds would overlap
    JonesHudIconsTest_hudCamera.viewMatrix.dvec.z = -0.026f;
    JonesHudIconsTest_hudCamera.pfProject = JonesHudIconsTest_Project;
    rdMatrix_Identity34(&JonesHudIconsTest_hudMatrix);

    memset(&JonesHudIconsTest_savedCamera, 0, sizeof(JonesHudIconsTest_savedCamera));
    memset(&JonesHudIconsTest_savedCamMatrix, 0x5A, sizeof(JonesHudIconsTest_savedCamMatrix));
    JonesHudIconsTest_savedCamPyr.x = 1.0f;
    JonesHudIconsTest_savedCamPyr.y = 2.0f;
    JonesHudIconsTest_savedCamPyr.z = 3.0f;

    JonesHudIconsTest_pCurCamera = &JonesHudIconsTest_savedCamera;
    JonesHudIconsTest_camMatrix  = JonesHudIconsTest_savedCamMatrix;
    JonesHudIconsTest_camPyr     = JonesHudIconsTest_savedCamPyr;
    JonesHudIconsTest_pWorld     = &testWorld;

    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        memset(&JonesHudIconsTest_aModels[i], 0, sizeof(JonesHudIconsTest_aModels[i]));
        JonesHudIconsTest_aModels[i].size = 100.0f;
        memset(&JonesHudIconsTest_aIcons[i], 0, sizeof(JonesHudIconsTest_aIcons[i]));
        JonesHudIconsTest_aIcons[i].data.pModel3 = &JonesHudIconsTest_aModels[i];
        JonesHudIconsTest_aDrawn[i] = false;
        memset(&JonesHudIconsTest_aPlacements[i], 0, sizeof(JonesHudIconsTest_aPlacements[i]));
    }

    JonesHudIconsTest_width          = 640u;
    JonesHudIconsTest_height         = 480u;
    JonesHudIconsTest_bReadOk        = true;
    JonesHudIconsTest_bHudOpen       = true;
    JonesHudIconsTest_bMenuOk        = true;
    JonesHudIconsTest_missingMenu    = -1;
    JonesHudIconsTest_bClearRect     = false;
    JonesHudIconsTest_clearX         = 0u;
    JonesHudIconsTest_clearY         = 0u;
    JonesHudIconsTest_clearWidth     = 0u;
    JonesHudIconsTest_clearHeight    = 0u;
    JonesHudIconsTest_bLitFaces      = true;
    JonesHudIconsTest_renderOptions  = RDROID_BACKFACE_CULLING_ENABLED;
    JonesHudIconsTest_lightingMode   = RD_LIGHTING_LIT;
    JonesHudIconsTest_bRenderStateExact        = true;
    JonesHudIconsTest_bDrawSawRenderState      = false;
    JonesHudIconsTest_bFlushAlphaSawRenderState = false;
    JonesHudIconsTest_bFlushSawRenderState     = false;
    JonesHudIconsTest_bInScene       = false;
    JonesHudIconsTest_bHudLayer      = false;

    JonesHudIconsTest_numClearZ       = 0;
    JonesHudIconsTest_numStartScene   = 0;
    JonesHudIconsTest_numBeginHud     = 0;
    JonesHudIconsTest_numEndHud       = 0;
    JonesHudIconsTest_numEndScene     = 0;
    JonesHudIconsTest_numReadHud      = 0;
    JonesHudIconsTest_numAdvance      = 0;
    JonesHudIconsTest_numFlushAlpha   = 0;
    JonesHudIconsTest_numFlush        = 0;
    JonesHudIconsTest_numSetCurrent   = 0;
    JonesHudIconsTest_numUpdateCamera = 0;
    JonesHudIconsTest_numDraw         = 0;
    JonesHudIconsTest_numFetchIcon    = 0;
    JonesHudIconsTest_numOrderErrors  = 0;
    JonesHudIconsTest_bDrawSawUnlit   = false;
    JonesHudIconsTest_bDrawSawHudCamera = false;
}

static bool JonesHudIconsTest_DecodePixel(const uint8_t* pPixel, uint32_t* pX, uint32_t* pY)
{
    const uint32_t value = (uint32_t)pPixel[0] | ((uint32_t)pPixel[1] << 8)
        | ((uint32_t)pPixel[2] << 16);
    *pX = value & 0xFFFu;
    *pY = (value >> 12) & 0xFFFu;
    return pPixel[3] == 255u;
}

static bool JonesHudIconsTest_DecodeImageRect(const JonesHudIconImage* pImage,
    uint32_t* pX, uint32_t* pY)
{
    if ( !pImage || !pImage->pPixels || pImage->width == 0u || pImage->height == 0u )
    {
        return false;
    }
    uint32_t x, y;
    if ( !JonesHudIconsTest_DecodePixel(pImage->pPixels, pX, pY) )
    {
        return false;
    }
    const uint8_t* pLast = pImage->pPixels
        + ((size_t)(pImage->height - 1u) * pImage->width + (pImage->width - 1u)) * 4u;
    if ( !JonesHudIconsTest_DecodePixel(pLast, &x, &y) )
    {
        return false;
    }
    return x == *pX + pImage->width - 1u && y == *pY + pImage->height - 1u;
}

// ---- Maker tests ----

TEST_GROUP(JonesHudIcons);

TEST_SETUP(JonesHudIcons)
{
    StdGeneralTest_Startup();
    JonesHudIcons_Shutdown();
    JonesHudIconsTest_ResetStubs();
    StdGeneralTest_ResetDebugOutput();
}

TEST_TEAR_DOWN(JonesHudIcons)
{
    JonesHudIcons_Shutdown();
    StdGeneralTest_Shutdown();
}

static void JonesHudIconsTest_AssertNoBake(void)
{
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numClearZ);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numAdvance);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numStartScene);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numBeginHud);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numOrderErrors);
}

TEST(JonesHudIcons, NothingHappensWithoutARequest)
{
    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Update();
    JonesHudIconsTest_AssertNoBake();
    TEST_ASSERT_EQUAL_UINT32(generation, JonesHudIcons_GetGeneration());
    TEST_ASSERT_NULL(JonesHudIcons_Get(SITHWEAPON_FISTS));
}

TEST(JonesHudIcons, OneBakePerGenerationCoversEveryInventoryId)
{
    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Request();
    JonesHudIcons_Update();

    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numOrderErrors);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numClearZ);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numAdvance);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numStartScene);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numBeginHud);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numEndHud);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numEndScene);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numFlushAlpha);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numFlush);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsTest_numFetchIcon);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bDrawSawUnlit);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bDrawSawHudCamera);
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());

    static const int aExpectedMenus[JONESHUDICONS_NUM] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 40, 21, 22, 23, 24, 25,
    };
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        TEST_ASSERT_EQUAL_INT(aExpectedMenus[i], JonesHudIconsTest_aFetchedMenus[i]);
    }

    static const int aInventoryIds[JONESHUDICONS_NUM] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 10, 13, 49, 48, 39, 38, 46,
    };
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        const JonesHudIconImage* pImage = JonesHudIcons_Get(aInventoryIds[i]);
        TEST_ASSERT_NOT_NULL(pImage);
        TEST_ASSERT_TRUE(pImage->width > 0u);
        TEST_ASSERT_TRUE(pImage->height > 0u);
        TEST_ASSERT_NOT_NULL(pImage->pPixels);
    }
    TEST_ASSERT_NULL(JonesHudIcons_Get(0));
    TEST_ASSERT_NULL(JonesHudIcons_Get(21));
    TEST_ASSERT_NULL(JonesHudIcons_Get(14));

    // A second update without an Invalidate does no work.
    JonesHudIconsTest_numReadHud     = 0;
    JonesHudIconsTest_numDraw        = 0;
    JonesHudIconsTest_numStartScene  = 0;
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numStartScene);
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
}

TEST(JonesHudIcons, CellsTileWithoutOverlapAndIconsUseTheirCells)
{
    JonesHudIcons_Request();
    JonesHudIcons_Update();

    uint32_t aRectX[JONESHUDICONS_TEST_NUM];
    uint32_t aRectY[JONESHUDICONS_TEST_NUM];
    uint32_t aRectW[JONESHUDICONS_TEST_NUM];
    uint32_t aRectH[JONESHUDICONS_TEST_NUM];
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        const JonesHudIconImage* pImage = JonesHudIcons_Get(JonesHudIconsTest_aInventoryIds[i]);
        TEST_ASSERT_NOT_NULL(pImage);
        TEST_ASSERT_TRUE(JonesHudIconsTest_DecodeImageRect(pImage, &aRectX[i], &aRectY[i]));
        aRectW[i] = pImage->width;
        aRectH[i] = pImage->height;
    }

    // No two cell rectangles share a pixel.
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        for ( size_t j = i + 1u; j < JONESHUDICONS_TEST_NUM; ++j )
        {
            const bool bOverlapX = aRectX[i] < aRectX[j] + aRectW[j]
                && aRectX[j] < aRectX[i] + aRectW[i];
            const bool bOverlapY = aRectY[i] < aRectY[j] + aRectH[j]
                && aRectY[j] < aRectY[i] + aRectH[i];
            TEST_ASSERT_FALSE(bOverlapX && bOverlapY);
        }
    }

    // Each drawn placement has the same radius from the cell layout, is larger than the old fixed
    // menu scale, and its model cube projects inside its own cell rectangle.
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        TEST_ASSERT_TRUE(JonesHudIconsTest_aDrawn[i]);
        const rdMatrix34* pPlacement = &JonesHudIconsTest_aPlacements[i];
        const float scale = sqrtf(pPlacement->rvec.x * pPlacement->rvec.x
            + pPlacement->rvec.y * pPlacement->rvec.y
            + pPlacement->rvec.z * pPlacement->rvec.z);
        const float radius = scale * JonesHudIconsTest_aModels[i].size;
        TEST_ASSERT_TRUE(radius > 0.018204151f);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, radius, scale * 100.0f);

        for ( size_t corner = 0; corner < 8u; ++corner )
        {
            rdVector3 point;
            point.x = pPlacement->dvec.x + ((corner & 1u) ? radius : -radius);
            point.y = pPlacement->dvec.y + ((corner & 2u) ? radius : -radius);
            point.z = pPlacement->dvec.z + ((corner & 4u) ? radius : -radius);
            rdVector3 view;
            rdMatrix_TransformPoint34(&view, &point, &JonesHudIconsTest_hudCamera.viewMatrix);
            TEST_ASSERT_TRUE(view.y > 0.0f);
            rdVector3 screen;
            JonesHudIconsTest_hudCamera.pfProject(&screen, &view);
            TEST_ASSERT_TRUE(screen.x >= (float)aRectX[i]);
            TEST_ASSERT_TRUE(screen.x <= (float)(aRectX[i] + aRectW[i]));
            TEST_ASSERT_TRUE(screen.y >= (float)aRectY[i]);
            TEST_ASSERT_TRUE(screen.y <= (float)(aRectY[i] + aRectH[i]));
        }
    }
}

TEST(JonesHudIcons, OneMissingItemLeavesTheOtherSeventeen)
{
    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIconsTest_missingMenu = JONESHUD_MENU_INVITEM_ZIPPO;
    JonesHudIcons_Request();
    JonesHudIcons_Update();

    TEST_ASSERT_EQUAL_size_t(17u, JonesHudIconsTest_numDraw);
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_NULL(JonesHudIcons_Get(SITHWEAPON_ZIPPO));
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        if ( JonesHudIconsTest_aInventoryIds[i] == SITHWEAPON_ZIPPO )
        {
            TEST_ASSERT_FALSE(JonesHudIconsTest_aDrawn[i]);
            continue;
        }
        TEST_ASSERT_TRUE(JonesHudIconsTest_aDrawn[i]);
        TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(JonesHudIconsTest_aInventoryIds[i]));
    }

    const char* pLog = StdGeneralTest_GetDebugOutput();
    TEST_ASSERT_NOT_NULL(strstr(pLog, "13"));
    size_t newlines = 0;
    for ( const char* p = pLog; *p; ++p )
    {
        if ( *p == '\n' )
        {
            ++newlines;
        }
    }
    TEST_ASSERT_EQUAL_size_t(1u, newlines);
}

TEST(JonesHudIcons, OneEmptyCropLeavesTheOtherSeventeen)
{
    JonesHudIcons_Request();
    JonesHudIcons_Update();

    const JonesHudIconImage* pBazooka = JonesHudIcons_Get(SITHWEAPON_BAZOOKA);
    TEST_ASSERT_NOT_NULL(pBazooka);
    uint32_t clearX = 0, clearY = 0;
    TEST_ASSERT_TRUE(JonesHudIconsTest_DecodeImageRect(pBazooka, &clearX, &clearY));
    const uint32_t clearWidth  = pBazooka->width;
    const uint32_t clearHeight = pBazooka->height;

    JonesHudIcons_Invalidate();
    StdGeneralTest_ResetDebugOutput();
    JonesHudIconsTest_bClearRect = true;
    JonesHudIconsTest_clearX = clearX;
    JonesHudIconsTest_clearY = clearY;
    JonesHudIconsTest_clearWidth = clearWidth;
    JonesHudIconsTest_clearHeight = clearHeight;
    JonesHudIcons_Update();

    TEST_ASSERT_NULL(JonesHudIcons_Get(SITHWEAPON_BAZOOKA));
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        if ( JonesHudIconsTest_aInventoryIds[i] == SITHWEAPON_BAZOOKA )
        {
            continue;
        }
        TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(JonesHudIconsTest_aInventoryIds[i]));
    }

    const char* pLog = StdGeneralTest_GetDebugOutput();
    TEST_ASSERT_NOT_NULL(strstr(pLog, "10"));
    size_t newlines = 0;
    for ( const char* p = pLog; *p; ++p )
    {
        if ( *p == '\n' )
        {
            ++newlines;
        }
    }
    TEST_ASSERT_EQUAL_size_t(1u, newlines);
}

TEST(JonesHudIcons, FailedAttemptLogsOnceAndWaitsForInvalidate)
{
    JonesHudIconsTest_bReadOk = false;
    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Request();
    JonesHudIcons_Update();

    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generation, JonesHudIcons_GetGeneration());
    TEST_ASSERT_NULL(JonesHudIcons_Get(SITHWEAPON_FISTS));
    TEST_ASSERT_NOT_EQUAL('\0', StdGeneralTest_GetDebugOutput()[0]);
    const size_t firstLogLength = strlen(StdGeneralTest_GetDebugOutput());
    size_t newlines = 0;
    for ( const char* p = StdGeneralTest_GetDebugOutput(); *p; ++p )
    {
        if ( *p == '\n' )
        {
            ++newlines;
        }
    }
    TEST_ASSERT_EQUAL_size_t(1u, newlines);

    // Not repeated, and no more log lines, until Invalidate.
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(firstLogLength, strlen(StdGeneralTest_GetDebugOutput()));
    TEST_ASSERT_EQUAL_size_t(1u, newlines);

    JonesHudIconsTest_bReadOk = true;
    JonesHudIcons_Invalidate();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(SITHWEAPON_FISTS));
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
}

TEST(JonesHudIcons, InvalidateDropsAndUpdateBakesAgain)
{
    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(SITHWEAPON_ZIPPO));

    JonesHudIcons_Invalidate();
    TEST_ASSERT_EQUAL_UINT32(generation + 2u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_NULL(JonesHudIcons_Get(SITHWEAPON_ZIPPO));
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numReadHud);

    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(SITHWEAPON_ZIPPO));
    TEST_ASSERT_EQUAL_UINT32(generation + 3u, JonesHudIcons_GetGeneration());
}

TEST(JonesHudIcons, DoesNothingWhileWorldHudOrItemsAreMissing)
{
    JonesHudIcons_Request();
    JonesHudIconsTest_pWorld = NULL;
    JonesHudIcons_Update();
    JonesHudIconsTest_AssertNoBake();

    JonesHudIconsTest_ResetStubs();
    JonesHudIcons_Request();
    JonesHudIconsTest_bHudOpen = false;
    JonesHudIcons_Update();
    JonesHudIconsTest_AssertNoBake();

    JonesHudIconsTest_ResetStubs();
    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Request();
    JonesHudIconsTest_bMenuOk = false;
    JonesHudIcons_Update();
    JonesHudIconsTest_AssertNoBake();
    TEST_ASSERT_EQUAL_UINT32(generation, JonesHudIcons_GetGeneration());
    for ( size_t i = 0; i < JONESHUDICONS_TEST_NUM; ++i )
    {
        TEST_ASSERT_NULL(JonesHudIcons_Get(JonesHudIconsTest_aInventoryIds[i]));
    }
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
}

TEST(JonesHudIcons, RestoresTheCameraAndLitFacesOnSuccessAndFailure)
{
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(SITHWEAPON_WHIP));
    TEST_ASSERT_EQUAL_PTR(&JonesHudIconsTest_savedCamera, JonesHudIconsTest_pCurCamera);
    TEST_ASSERT_EQUAL_MEMORY(&JonesHudIconsTest_savedCamMatrix, &JonesHudIconsTest_camMatrix,
        sizeof(rdMatrix34));
    TEST_ASSERT_EQUAL_MEMORY(&JonesHudIconsTest_savedCamPyr, &JonesHudIconsTest_camPyr,
        sizeof(rdVector3));
    TEST_ASSERT_TRUE(JonesHudIconsTest_bLitFaces);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bDrawSawRenderState);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bFlushAlphaSawRenderState);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bFlushSawRenderState);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bRenderStateExact);
    TEST_ASSERT_EQUAL_INT(RDROID_BACKFACE_CULLING_ENABLED, JonesHudIconsTest_renderOptions);
    TEST_ASSERT_EQUAL_INT(RD_LIGHTING_LIT, JonesHudIconsTest_lightingMode);

    JonesHudIcons_Invalidate();
    JonesHudIconsTest_ResetStubs();
    JonesHudIconsTest_bReadOk = false;
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_PTR(&JonesHudIconsTest_savedCamera, JonesHudIconsTest_pCurCamera);
    TEST_ASSERT_EQUAL_MEMORY(&JonesHudIconsTest_savedCamMatrix, &JonesHudIconsTest_camMatrix,
        sizeof(rdMatrix34));
    TEST_ASSERT_EQUAL_MEMORY(&JonesHudIconsTest_savedCamPyr, &JonesHudIconsTest_camPyr,
        sizeof(rdVector3));
    TEST_ASSERT_TRUE(JonesHudIconsTest_bLitFaces);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bDrawSawRenderState);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bFlushAlphaSawRenderState);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bFlushSawRenderState);
    TEST_ASSERT_TRUE(JonesHudIconsTest_bRenderStateExact);
    TEST_ASSERT_EQUAL_INT(RDROID_BACKFACE_CULLING_ENABLED, JonesHudIconsTest_renderOptions);
    TEST_ASSERT_EQUAL_INT(RD_LIGHTING_LIT, JonesHudIconsTest_lightingMode);
}

TEST(JonesHudIcons, ShrinksTheGridUntilTheCellsFit)
{
    // A much narrower screen than 4:3 makes the trial grid overflow, so a later cell is projected
    // back onto the screen only by shrinking the layout.
    JonesHudIconsTest_width  = 320u;
    JonesHudIconsTest_height = 480u;
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(SITHWEAPON_FISTS));
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numOrderErrors);
}

TEST(JonesHudIcons, ShutdownDropsEverythingAndIsSafeTwice)
{
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    const uint32_t generation = JonesHudIcons_GetGeneration();
    TEST_ASSERT_NOT_NULL(JonesHudIcons_Get(SITHWEAPON_BAZOOKA));

    JonesHudIcons_Shutdown();
    TEST_ASSERT_NULL(JonesHudIcons_Get(SITHWEAPON_BAZOOKA));
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
    JonesHudIcons_Shutdown();
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());

    // Shutdown cleared the request too.
    JonesHudIconsTest_numReadHud = 0;
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsTest_numReadHud);
}


TEST_GROUP_RUNNER(JonesHudIcons)
{
    RUN_TEST_CASE(JonesHudIcons, NothingHappensWithoutARequest);
    RUN_TEST_CASE(JonesHudIcons, OneBakePerGenerationCoversEveryInventoryId);
    RUN_TEST_CASE(JonesHudIcons, CellsTileWithoutOverlapAndIconsUseTheirCells);
    RUN_TEST_CASE(JonesHudIcons, OneMissingItemLeavesTheOtherSeventeen);
    RUN_TEST_CASE(JonesHudIcons, OneEmptyCropLeavesTheOtherSeventeen);
    RUN_TEST_CASE(JonesHudIcons, FailedAttemptLogsOnceAndWaitsForInvalidate);
    RUN_TEST_CASE(JonesHudIcons, InvalidateDropsAndUpdateBakesAgain);
    RUN_TEST_CASE(JonesHudIcons, DoesNothingWhileWorldHudOrItemsAreMissing);
    RUN_TEST_CASE(JonesHudIcons, RestoresTheCameraAndLitFacesOnSuccessAndFailure);
    RUN_TEST_CASE(JonesHudIcons, ShrinksTheGridUntilTheCellsFit);
    RUN_TEST_CASE(JonesHudIcons, ShutdownDropsEverythingAndIsSafeTwice);
}

void TEST_JonesHudIconImage_GROUP_RUNNER(void);

static void JonesHudIconsTest_RunAll(void)
{
    TEST_JonesHudIconImage_GROUP_RUNNER();
    RUN_TEST_GROUP(JonesHudIcons);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHudIconsTest_RunAll);
}
