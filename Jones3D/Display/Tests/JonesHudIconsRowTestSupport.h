// Added: the shared host stubs and helpers for the icon maker's carried row-item tests.
#ifndef JONES3D_DISPLAY_TESTS_JONESHUDICONSROWTESTSUPPORT_H
#define JONES3D_DISPLAY_TESTS_JONESHUDICONSROWTESTSUPPORT_H
#include <unity_fixture.h>

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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

#define JonesHud_GetMenuItemIcon JonesHudIconsRowTest_GetMenuItemIcon
#define JonesHud_GetHudCamera JonesHudIconsRowTest_GetHudCamera
#define JonesItemRowGame_CollectCarried JonesHudIconsRowTest_CollectCarried
#define stdDisplay_GetBackBufferSize JonesHudIconsRowTest_GetBackBufferSize
#define std3D_ClearZBuffer JonesHudIconsRowTest_ClearZBuffer
#define std3D_StartScene JonesHudIconsRowTest_StartScene
#define std3D_BeginHudLayer JonesHudIconsRowTest_BeginHudLayer
#define std3D_EndHudLayer JonesHudIconsRowTest_EndHudLayer
#define std3D_EndScene JonesHudIconsRowTest_EndScene
#define std3D_ReadHudLayer JonesHudIconsRowTest_ReadHudLayer
#define rdCache_AdvanceFrame JonesHudIconsRowTest_AdvanceFrame
#define rdCache_FlushAlpha JonesHudIconsRowTest_FlushAlpha
#define rdCache_Flush JonesHudIconsRowTest_Flush
#define rdCamera_g_pCurCamera JonesHudIconsRowTest_pCurCamera
#define rdCamera_g_camMatrix JonesHudIconsRowTest_camMatrix
#define rdCamera_g_camPYR JonesHudIconsRowTest_camPyr
#define rdCamera_SetCurrent JonesHudIconsRowTest_SetCurrent
#define rdCamera_Update JonesHudIconsRowTest_UpdateCamera
#define rdGetLitFaces JonesHudIconsRowTest_GetLitFaces
#define rdSetLitFaces JonesHudIconsRowTest_SetLitFaces
#define rdGetRenterOptions JonesHudIconsRowTest_GetRenderOptions
#define rdSetRenderOptions JonesHudIconsRowTest_SetRenderOptions
#define rdGetLightingMode JonesHudIconsRowTest_GetLightingMode
#define rdSetLightingMode JonesHudIconsRowTest_SetLightingMode
#define rdModel3_Draw JonesHudIconsRowTest_DrawModel
#define sithWorld_g_pCurrentWorld JonesHudIconsRowTest_pWorld

void JonesHudIconsRowTest_ClearZBuffer(void);
int JonesHudIconsRowTest_StartScene(void);
void JonesHudIconsRowTest_BeginHudLayer(void);
void JonesHudIconsRowTest_EndHudLayer(void);
void JonesHudIconsRowTest_EndScene(void);
bool JonesHudIconsRowTest_ReadHudLayer(uint8_t* pOutBgra, uint32_t width, uint32_t height);
void JonesHudIconsRowTest_AdvanceFrame(void);
void JonesHudIconsRowTest_FlushAlpha(void);
void JonesHudIconsRowTest_Flush(void);
void J3DAPI JonesHudIconsRowTest_GetBackBufferSize(uint32_t* pWidth, uint32_t* pHeight);
bool J3DAPI JonesHudIconsRowTest_GetHudCamera(rdCamera** ppCamera, rdMatrix34* pOutMatrix);
bool J3DAPI JonesHudIconsRowTest_GetMenuItemIcon(int menuId, rdThing** ppIcon,
    rdVector3* pOutDefaultPyr);
size_t JonesHudIconsRowTest_CollectCarried(JonesItemRowItem* aOut, size_t maxCount);
void J3DAPI JonesHudIconsRowTest_SetCurrent(rdCamera* pCamera);
void J3DAPI JonesHudIconsRowTest_UpdateCamera(const rdMatrix34* pMatrix);
bool JonesHudIconsRowTest_GetLitFaces(void);
void JonesHudIconsRowTest_SetLitFaces(bool bEnable);
rdRoidFlags J3DAPI JonesHudIconsRowTest_GetRenderOptions(void);
void J3DAPI JonesHudIconsRowTest_SetRenderOptions(rdRoidFlags options);
rdLightMode JonesHudIconsRowTest_GetLightingMode(void);
void J3DAPI JonesHudIconsRowTest_SetLightingMode(rdLightMode mode);
int J3DAPI JonesHudIconsRowTest_DrawModel(rdThing* pThing, const rdMatrix34* pPlacement);
extern rdCamera* JonesHudIconsRowTest_pCurCamera;
extern rdMatrix34 JonesHudIconsRowTest_camMatrix;
extern rdVector3 JonesHudIconsRowTest_camPyr;
extern SithWorld* JonesHudIconsRowTest_pWorld;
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

rdCamera* JonesHudIconsRowTest_pCurCamera;
rdMatrix34 JonesHudIconsRowTest_camMatrix;
rdVector3 JonesHudIconsRowTest_camPyr;
SithWorld* JonesHudIconsRowTest_pWorld;

#define JONESHUDICONSROW_TEST_MAX_MODELS 128

typedef struct sJonesHudIconsRowTestModel
{
    int        menuId;
    rdThing    thing;
    rdModel3   model;
    bool       bDrawn;
    rdMatrix34 placement;
} JonesHudIconsRowTestModel;

static rdCamera JonesHudIconsRowTest_hudCamera;
static rdMatrix34 JonesHudIconsRowTest_hudMatrix;
static rdCamera JonesHudIconsRowTest_savedCamera;
static rdMatrix34 JonesHudIconsRowTest_savedCamMatrix;
static rdVector3 JonesHudIconsRowTest_savedCamPyr;
static JonesHudIconsRowTestModel JonesHudIconsRowTest_aModels[JONESHUDICONSROW_TEST_MAX_MODELS];
static size_t JonesHudIconsRowTest_numModels;
static JonesItemRowItem JonesHudIconsRowTest_aCarried[JONESITEMROW_MAX_ITEMS];
static size_t JonesHudIconsRowTest_numCarried;

static uint32_t JonesHudIconsRowTest_width  = 640u;
static uint32_t JonesHudIconsRowTest_height = 480u;
static bool JonesHudIconsRowTest_bReadOk    = true;
static bool JonesHudIconsRowTest_bHudOpen   = true;
static bool JonesHudIconsRowTest_bMenuOk    = true;
static int JonesHudIconsRowTest_missingMenu = -1;
static bool JonesHudIconsRowTest_bClearRect = false;
static uint32_t JonesHudIconsRowTest_clearX;
static uint32_t JonesHudIconsRowTest_clearY;
static uint32_t JonesHudIconsRowTest_clearWidth;
static uint32_t JonesHudIconsRowTest_clearHeight;
static bool JonesHudIconsRowTest_bLitFaces  = true;
static rdRoidFlags JonesHudIconsRowTest_renderOptions = RDROID_BACKFACE_CULLING_ENABLED;
static rdLightMode JonesHudIconsRowTest_lightingMode  = RD_LIGHTING_LIT;
static bool JonesHudIconsRowTest_bInScene   = false;
static bool JonesHudIconsRowTest_bHudLayer  = false;

static size_t JonesHudIconsRowTest_numReadHud;
static size_t JonesHudIconsRowTest_numDraw;
static size_t JonesHudIconsRowTest_numFetchIcon;
static size_t JonesHudIconsRowTest_numCollect;
static int JonesHudIconsRowTest_aFetchedMenus[256];

static const float JonesHudIconsRowTest_kFocal = 3600.0f;
static void JonesHudIconsRowTest_Project(rdVector3* pDest, const rdVector3* pSrc)
{
    pDest->x = (float)JonesHudIconsRowTest_width * 0.5f
        + (pSrc->x / pSrc->y) * JonesHudIconsRowTest_kFocal;
    pDest->y = (float)JonesHudIconsRowTest_height * 0.5f
        - (pSrc->z / pSrc->y) * JonesHudIconsRowTest_kFocal;
    pDest->z = 1.0f / pSrc->y;
}

static void JonesHudIconsRowTest_AddModel(int menuId)
{
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_numModels < JONESHUDICONSROW_TEST_MAX_MODELS);
    JonesHudIconsRowTestModel* pModel =
        &JonesHudIconsRowTest_aModels[JonesHudIconsRowTest_numModels++];
    memset(pModel, 0, sizeof(*pModel));
    pModel->menuId = menuId;
    pModel->model.size = 100.0f;
    pModel->thing.data.pModel3 = &pModel->model;
}

static JonesHudIconsRowTestModel* JonesHudIconsRowTest_FindMenu(int menuId)
{
    for ( size_t i = 0; i < JonesHudIconsRowTest_numModels; ++i )
    {
        if ( JonesHudIconsRowTest_aModels[i].menuId == menuId )
        {
            return &JonesHudIconsRowTest_aModels[i];
        }
    }
    return NULL;
}

void J3DAPI JonesHudIconsRowTest_GetBackBufferSize(uint32_t* pWidth, uint32_t* pHeight)
{
    *pWidth  = JonesHudIconsRowTest_width;
    *pHeight = JonesHudIconsRowTest_height;
}

bool J3DAPI JonesHudIconsRowTest_GetHudCamera(rdCamera** ppCamera, rdMatrix34* pOutMatrix)
{
    if ( !JonesHudIconsRowTest_bHudOpen )
    {
        return false;
    }
    *ppCamera   = &JonesHudIconsRowTest_hudCamera;
    *pOutMatrix = JonesHudIconsRowTest_hudMatrix;
    return true;
}

size_t JonesHudIconsRowTest_CollectCarried(JonesItemRowItem* aOut, size_t maxCount)
{
    ++JonesHudIconsRowTest_numCollect;
    size_t count = JonesHudIconsRowTest_numCarried;
    if ( count > maxCount )
    {
        count = maxCount;
    }
    for ( size_t i = 0; i < count; ++i )
    {
        aOut[i] = JonesHudIconsRowTest_aCarried[i];
    }
    return count;
}

bool J3DAPI JonesHudIconsRowTest_GetMenuItemIcon(int menuId, rdThing** ppIcon,
    rdVector3* pOutDefaultPyr)
{
    if ( !JonesHudIconsRowTest_bMenuOk || menuId == JonesHudIconsRowTest_missingMenu )
    {
        return false;
    }

    JonesHudIconsRowTestModel* pModel = JonesHudIconsRowTest_FindMenu(menuId);
    if ( !pModel )
    {
        return false;
    }

    TEST_ASSERT_TRUE(JonesHudIconsRowTest_numFetchIcon
        < STD_ARRAYLEN(JonesHudIconsRowTest_aFetchedMenus));
    JonesHudIconsRowTest_aFetchedMenus[JonesHudIconsRowTest_numFetchIcon++] = menuId;
    *ppIcon = &pModel->thing;
    pOutDefaultPyr->x = 11.0f;
    pOutDefaultPyr->y = 22.0f;
    pOutDefaultPyr->z = 33.0f;
    return true;
}

void JonesHudIconsRowTest_ClearZBuffer(void)
{
    if ( JonesHudIconsRowTest_bInScene )
    {
        TEST_FAIL_MESSAGE("ClearZBuffer inside a scene");
    }
}

int JonesHudIconsRowTest_StartScene(void)
{
    TEST_ASSERT_FALSE(JonesHudIconsRowTest_bInScene);
    JonesHudIconsRowTest_bInScene = true;
    return 0;
}

void JonesHudIconsRowTest_BeginHudLayer(void)
{
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_bInScene);
    TEST_ASSERT_FALSE(JonesHudIconsRowTest_bHudLayer);
    JonesHudIconsRowTest_bHudLayer = true;
}

void JonesHudIconsRowTest_EndHudLayer(void)
{
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_bHudLayer);
    JonesHudIconsRowTest_bHudLayer = false;
}

void JonesHudIconsRowTest_EndScene(void)
{
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_bInScene);
    TEST_ASSERT_FALSE(JonesHudIconsRowTest_bHudLayer);
    JonesHudIconsRowTest_bInScene = false;
}

bool JonesHudIconsRowTest_ReadHudLayer(uint8_t* pOutBgra, uint32_t width, uint32_t height)
{
    ++JonesHudIconsRowTest_numReadHud;
    if ( !JonesHudIconsRowTest_bReadOk || !pOutBgra
        || width != JonesHudIconsRowTest_width || height != JonesHudIconsRowTest_height )
    {
        return false;
    }

    for ( uint32_t y = 0; y < height; ++y )
    {
        for ( uint32_t x = 0; x < width; ++x )
        {
            uint8_t* pPixel = pOutBgra + ((size_t)y * width + x) * 4u;
            const bool bClear = JonesHudIconsRowTest_bClearRect
                && x >= JonesHudIconsRowTest_clearX && y >= JonesHudIconsRowTest_clearY
                && x < JonesHudIconsRowTest_clearX + JonesHudIconsRowTest_clearWidth
                && y < JonesHudIconsRowTest_clearY + JonesHudIconsRowTest_clearHeight;
            if ( bClear )
            {
                pPixel[0] = pPixel[1] = pPixel[2] = pPixel[3] = 0u;
            }
            else
            {
                const uint32_t value = (y << 12) | x;
                pPixel[0] = (uint8_t)(value >> 16);
                pPixel[1] = (uint8_t)(value >> 8);
                pPixel[2] = (uint8_t)value;
                pPixel[3] = 255u;
            }
        }
    }
    return true;
}

void JonesHudIconsRowTest_AdvanceFrame(void)
{
}

void JonesHudIconsRowTest_FlushAlpha(void)
{
}

void JonesHudIconsRowTest_Flush(void)
{
}

void J3DAPI JonesHudIconsRowTest_SetCurrent(rdCamera* pCamera)
{
    JonesHudIconsRowTest_pCurCamera = pCamera;
}

void J3DAPI JonesHudIconsRowTest_UpdateCamera(const rdMatrix34* pMatrix)
{
    JonesHudIconsRowTest_camMatrix = *pMatrix;
    JonesHudIconsRowTest_camPyr.x = 7.0f;
    JonesHudIconsRowTest_camPyr.y = 8.0f;
    JonesHudIconsRowTest_camPyr.z = 9.0f;
}

bool JonesHudIconsRowTest_GetLitFaces(void)
{
    return JonesHudIconsRowTest_bLitFaces;
}

void JonesHudIconsRowTest_SetLitFaces(bool bEnable)
{
    JonesHudIconsRowTest_bLitFaces = bEnable;
}

rdRoidFlags J3DAPI JonesHudIconsRowTest_GetRenderOptions(void)
{
    return JonesHudIconsRowTest_renderOptions;
}

void J3DAPI JonesHudIconsRowTest_SetRenderOptions(rdRoidFlags options)
{
    JonesHudIconsRowTest_renderOptions = options;
}

rdLightMode JonesHudIconsRowTest_GetLightingMode(void)
{
    return JonesHudIconsRowTest_lightingMode;
}

void J3DAPI JonesHudIconsRowTest_SetLightingMode(rdLightMode mode)
{
    JonesHudIconsRowTest_lightingMode = mode;
}

int J3DAPI JonesHudIconsRowTest_DrawModel(rdThing* pThing, const rdMatrix34* pPlacement)
{
    for ( size_t i = 0; i < JonesHudIconsRowTest_numModels; ++i )
    {
        if ( pThing == &JonesHudIconsRowTest_aModels[i].thing )
        {
            JonesHudIconsRowTest_aModels[i].bDrawn = true;
            JonesHudIconsRowTest_aModels[i].placement = *pPlacement;
            ++JonesHudIconsRowTest_numDraw;
            return 1;
        }
    }
    TEST_FAIL_MESSAGE("drew an unknown model");
    return 0;
}

static void JonesHudIconsRowTest_ResetStubs(void)
{
    static SithWorld testWorld;
    memset(&JonesHudIconsRowTest_hudCamera, 0, sizeof(JonesHudIconsRowTest_hudCamera));
    rdMatrix_Identity34(&JonesHudIconsRowTest_hudCamera.viewMatrix);
    JonesHudIconsRowTest_hudCamera.viewMatrix.dvec.x = 0.0f;
    JonesHudIconsRowTest_hudCamera.viewMatrix.dvec.y = 2.0f;
    JonesHudIconsRowTest_hudCamera.viewMatrix.dvec.z = -0.026f;
    JonesHudIconsRowTest_hudCamera.pfProject = JonesHudIconsRowTest_Project;
    rdMatrix_Identity34(&JonesHudIconsRowTest_hudMatrix);

    memset(&JonesHudIconsRowTest_savedCamera, 0, sizeof(JonesHudIconsRowTest_savedCamera));
    memset(&JonesHudIconsRowTest_savedCamMatrix, 0x5A,
        sizeof(JonesHudIconsRowTest_savedCamMatrix));
    JonesHudIconsRowTest_savedCamPyr.x = 1.0f;
    JonesHudIconsRowTest_savedCamPyr.y = 2.0f;
    JonesHudIconsRowTest_savedCamPyr.z = 3.0f;
    JonesHudIconsRowTest_pCurCamera = &JonesHudIconsRowTest_savedCamera;
    JonesHudIconsRowTest_camMatrix  = JonesHudIconsRowTest_savedCamMatrix;
    JonesHudIconsRowTest_camPyr     = JonesHudIconsRowTest_savedCamPyr;
    JonesHudIconsRowTest_pWorld     = &testWorld;

    static const int aBaselineMenus[JONESHUDICONS_NUM + 1] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 40, 21, 22, 23, 24, 25,
        JONESHUD_MENU_TREASURE_CHEST,
    };
    JonesHudIconsRowTest_numModels = 0;
    for ( size_t i = 0; i < STD_ARRAYLEN(aBaselineMenus); ++i )
    {
        JonesHudIconsRowTest_AddModel(aBaselineMenus[i]);
    }

    JonesHudIconsRowTest_numCarried = 0;
    memset(JonesHudIconsRowTest_aCarried, 0, sizeof(JonesHudIconsRowTest_aCarried));
    JonesHudIconsRowTest_width        = 640u;
    JonesHudIconsRowTest_height       = 480u;
    JonesHudIconsRowTest_bReadOk      = true;
    JonesHudIconsRowTest_bHudOpen     = true;
    JonesHudIconsRowTest_bMenuOk      = true;
    JonesHudIconsRowTest_missingMenu  = -1;
    JonesHudIconsRowTest_bClearRect   = false;
    JonesHudIconsRowTest_clearX       = 0u;
    JonesHudIconsRowTest_clearY       = 0u;
    JonesHudIconsRowTest_clearWidth   = 0u;
    JonesHudIconsRowTest_clearHeight  = 0u;
    JonesHudIconsRowTest_bLitFaces    = true;
    JonesHudIconsRowTest_renderOptions = RDROID_BACKFACE_CULLING_ENABLED;
    JonesHudIconsRowTest_lightingMode = RD_LIGHTING_LIT;
    JonesHudIconsRowTest_bInScene     = false;
    JonesHudIconsRowTest_bHudLayer    = false;
    JonesHudIconsRowTest_numReadHud   = 0;
    JonesHudIconsRowTest_numDraw      = 0;
    JonesHudIconsRowTest_numFetchIcon = 0;
    JonesHudIconsRowTest_numCollect   = 0;
}

static void JonesHudIconsRowTest_SetCarried(size_t index, int menuId, int inventoryId)
{
    JonesHudIconsRowTest_aCarried[index].menuId = menuId;
    JonesHudIconsRowTest_aCarried[index].inventoryId = inventoryId;
    if ( index + 1 > JonesHudIconsRowTest_numCarried )
    {
        JonesHudIconsRowTest_numCarried = index + 1;
    }
}

static void JonesHudIconsRowTest_AddCarried(int menuId, int inventoryId)
{
    JonesHudIconsRowTest_SetCarried(JonesHudIconsRowTest_numCarried, menuId, inventoryId);
}

static bool JonesHudIconsRowTest_ImageValid(const JonesHudIconImage* pImage)
{
    return pImage && pImage->pPixels && pImage->width > 0u && pImage->height > 0u;
}

static bool JonesHudIconsRowTest_DecodeRect(const JonesHudIconImage* pImage,
    uint32_t* pX, uint32_t* pY)
{
    if ( !JonesHudIconsRowTest_ImageValid(pImage) )
    {
        return false;
    }
    const uint32_t value = (uint32_t)pImage->pPixels[0]
        | ((uint32_t)pImage->pPixels[1] << 8)
        | ((uint32_t)pImage->pPixels[2] << 16);
    *pX = value & 0xFFFu;
    *pY = (value >> 12) & 0xFFFu;
    return true;
}


static void JonesHudIconsRowTest_Setup(void)
{
    StdGeneralTest_Startup();
    JonesHudIcons_Shutdown();
    JonesHudIconsRowTest_ResetStubs();
    StdGeneralTest_ResetDebugOutput();
}

static void JonesHudIconsRowTest_Teardown(void)
{
    JonesHudIcons_Shutdown();
    StdGeneralTest_Shutdown();
}

#endif // JONES3D_DISPLAY_TESTS_JONESHUDICONSROWTESTSUPPORT_H
