// Added: makes the flat item icons from the HUD menu item models.
#include "JonesHudIcons.h"
#include "JonesHud.h"

#include <Jones3D/Display/JonesHudIconImage.h>
#include <Jones3D/types.h>

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdModel3.h>
#include <rdroid/Raster/rdCache.h>

#include <sith/World/sithWorld.h>

#include <std/General/std.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdMemory.h>
#include <std/General/std3D.h>

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define JONESHUDICONS_NUM 18
#define JONESHUDICONS_COLUMNS 6u
#define JONESHUDICONS_ROWS 3u
#define JONESHUDICONS_ATTEMPTS 64
#define JONESHUDICONS_RADIUS_ATTEMPTS 32u

typedef struct sJonesHudIconsType
{
    int inventoryId;
    int menuId;
} JonesHudIconsType;

static const JonesHudIconsType JonesHudIcons_aTypes[JONESHUDICONS_NUM] = {
    { SITHWEAPON_FISTS,      JONESHUD_MENU_WEAP_GLOVES },      // Added: HUD weapon models 0..11
    { SITHWEAPON_WHIP,       JONESHUD_MENU_WEAP_WHIP },
    { SITHWEAPON_PISTOL,     JONESHUD_MENU_WEAP_PISTOL },
    { SITHWEAPON_TOKAREV,    JONESHUD_MENU_WEAP_TOKAREV },
    { SITHWEAPON_MAUSER,     JONESHUD_MENU_WEAP_MAUSER },
    { SITHWEAPON_SIMONOV,    JONESHUD_MENU_WEAP_SIMONOV },
    { SITHWEAPON_MACHETE,    JONESHUD_MENU_WEAP_MACHETE },
    { SITHWEAPON_SUBMACHINE, JONESHUD_MENU_WEAP_SUBMACHINE },
    { SITHWEAPON_SHOTGUN,    JONESHUD_MENU_WEAP_SHOTGUN },
    { SITHWEAPON_GRENADE,    JONESHUD_MENU_WEAP_GRENADE },
    { SITHWEAPON_SATCHEL,    JONESHUD_MENU_WEAP_SATCHEL },
    { SITHWEAPON_BAZOOKA,    JONESHUD_MENU_WEAP_BAZOOKA },
    { SITHWEAPON_ZIPPO,      JONESHUD_MENU_INVITEM_ZIPPO },
    // Added: health item ids used by the HEALTH control map to the HUD medicine menu items.
    { 49,                    JONESHUD_MENU_HEALTH_SMALL },
    { 48,                    JONESHUD_MENU_HEALTH_BIG },
    { 39,                    JONESHUD_MENU_HEALTH_HERBS_SMALL },
    { 38,                    JONESHUD_MENU_HEALTH_HERBS_BIG },
    { 46,                    JONESHUD_MENU_HEALTH_POISONKIT },
};

// Added: the trial grid at 4:3: scale factor 2.6 over a 0.02 unit cell gives the 6 x 3 layout
// around the HUD camera's view. Cells are projected from their plane corners so they tile, and
// one model radius, shrunk from 0.95 of the cell half-size until every model cube projects
// inside its own cell, scales all the models.
static const float JonesHudIcons_kLayoutScale = 2.6f;
static const float JonesHudIcons_kBaseSpacing = 0.02f;
static const float JonesHudIcons_kBaseX       = -0.05f;
static const float JonesHudIcons_kBaseY       = 0.01f;
static const float JonesHudIcons_kBaseZ       = 0.03f;

static JonesHudIconImage JonesHudIcons_aImages[JONESHUDICONS_NUM];
static bool JonesHudIcons_bRequested = false;
static bool JonesHudIcons_bHaveSet   = false;
static bool JonesHudIcons_bFailed    = false;
static uint32_t JonesHudIcons_generation = 0;

static void JonesHudIcons_DropImages(void)
{
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        JonesHudIconImage_Free(&JonesHudIcons_aImages[i]);
    }
    if ( JonesHudIcons_bHaveSet )
    {
        JonesHudIcons_bHaveSet = false;
        ++JonesHudIcons_generation;
    }
}

static const JonesHudIconsType* JonesHudIcons_FindType(int inventoryId)
{
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        if ( JonesHudIcons_aTypes[i].inventoryId == inventoryId )
        {
            return &JonesHudIcons_aTypes[i];
        }
    }
    return NULL;
}

// Added: projects the four corners of a cell in the plane y = centerY and gives its half-open
// pixel rectangle. The plane rectangles tile on the screen; false when a corner is behind the
// HUD camera or off the screen.
static bool JonesHudIcons_ProjectCell(const rdCamera* pHudCamera, float centerX, float centerY,
    float centerZ, float halfSize, uint32_t width, uint32_t height, uint32_t aRect[4])
{
    float minX = 0.0f;
    float maxX = 0.0f;
    float minY = 0.0f;
    float maxY = 0.0f;
    bool bFirst = true;

    for ( size_t corner = 0; corner < 4u; ++corner )
    {
        rdVector3 point;
        point.x = centerX + ((corner & 1u) ? halfSize : -halfSize);
        point.y = centerY;
        point.z = centerZ + ((corner & 2u) ? halfSize : -halfSize);

        rdVector3 view;
        rdMatrix_TransformPoint34(&view, &point, &pHudCamera->viewMatrix);
        if ( view.y <= 0.0f )
        {
            return false;
        }

        rdVector3 screen;
        pHudCamera->pfProject(&screen, &view);
        if ( screen.x < 0.0f || screen.y < 0.0f
            || screen.x > (float)width || screen.y > (float)height )
        {
            return false;
        }

        if ( bFirst )
        {
            minX = maxX = screen.x;
            minY = maxY = screen.y;
            bFirst = false;
        }
        else
        {
            if ( screen.x < minX )
            {
                minX = screen.x;
            }
            if ( screen.x > maxX )
            {
                maxX = screen.x;
            }
            if ( screen.y < minY )
            {
                minY = screen.y;
            }
            if ( screen.y > maxY )
            {
                maxY = screen.y;
            }
        }
    }

    if ( bFirst )
    {
        return false;
    }

    // Half-open pixel rectangles with floor boundaries; the tiling plane cells share no pixel.
    const int32_t x0 = (int32_t)floorf(minX);
    const int32_t y0 = (int32_t)floorf(minY);
    const int32_t x1 = (int32_t)floorf(maxX);
    const int32_t y1 = (int32_t)floorf(maxY);
    if ( x0 < 0 || y0 < 0 || x1 <= x0 || y1 <= y0
        || x1 > (int32_t)width || y1 > (int32_t)height )
    {
        return false;
    }

    aRect[0] = (uint32_t)x0;
    aRect[1] = (uint32_t)y0;
    aRect[2] = (uint32_t)(x1 - x0);
    aRect[3] = (uint32_t)(y1 - y0);
    return true;
}

// Added: true when every cube of this half-size around each cell's centre is in front of the HUD
// camera and projects inside that cell's pixel rectangle.
static bool JonesHudIcons_CubeFits(const rdCamera* pHudCamera,
    const float aCenters[JONESHUDICONS_NUM][3], const uint32_t aRects[JONESHUDICONS_NUM][4],
    float halfSize)
{
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        float minX = 0.0f;
        float maxX = 0.0f;
        float minY = 0.0f;
        float maxY = 0.0f;
        bool bFirst = true;
        for ( size_t corner = 0; corner < 8u; ++corner )
        {
            rdVector3 point;
            point.x = aCenters[i][0] + ((corner & 1u) ? halfSize : -halfSize);
            point.y = aCenters[i][1] + ((corner & 2u) ? halfSize : -halfSize);
            point.z = aCenters[i][2] + ((corner & 4u) ? halfSize : -halfSize);

            rdVector3 view;
            rdMatrix_TransformPoint34(&view, &point, &pHudCamera->viewMatrix);
            if ( view.y <= 0.0f )
            {
                return false;
            }

            rdVector3 screen;
            pHudCamera->pfProject(&screen, &view);
            if ( bFirst )
            {
                minX = maxX = screen.x;
                minY = maxY = screen.y;
                bFirst = false;
            }
            else
            {
                if ( screen.x < minX )
                {
                    minX = screen.x;
                }
                if ( screen.x > maxX )
                {
                    maxX = screen.x;
                }
                if ( screen.y < minY )
                {
                    minY = screen.y;
                }
                if ( screen.y > maxY )
                {
                    maxY = screen.y;
                }
            }
        }

        if ( bFirst )
        {
            return false;
        }

        const float left   = (float)aRects[i][0];
        const float top    = (float)aRects[i][1];
        const float right  = left + (float)aRects[i][2];
        const float bottom = top + (float)aRects[i][3];
        if ( minX < left || maxX > right || minY < top || maxY > bottom )
        {
            return false;
        }
    }

    return true;
}

static bool JonesHudIcons_ComputeLayout(const rdCamera* pHudCamera, uint32_t width, uint32_t height,
    float aCenters[JONESHUDICONS_NUM][3], uint32_t aRects[JONESHUDICONS_NUM][4],
    float* pOutRadius)
{
    const float spacing     = JonesHudIcons_kBaseSpacing * JonesHudIcons_kLayoutScale;
    const float startX      = JonesHudIcons_kBaseX * JonesHudIcons_kLayoutScale;
    const float startZ      = JonesHudIcons_kBaseZ * JonesHudIcons_kLayoutScale;
    const float minBaseX    = startX;
    const float maxBaseX    = startX + spacing * (float)(JONESHUDICONS_COLUMNS - 1u);
    const float minBaseZ    = startZ - spacing * (float)(JONESHUDICONS_ROWS - 1u);
    const float maxBaseZ    = startZ;
    const float centerX     = 0.5f * (minBaseX + maxBaseX);
    const float centerZ     = 0.5f * (minBaseZ + maxBaseZ);
    const float centerY     = JonesHudIcons_kBaseY;

    float shrink  = 1.0f;
    float halfSize = 0.0f;
    bool bCellsFit = false;
    for ( size_t attempt = 0; attempt < JONESHUDICONS_ATTEMPTS; ++attempt )
    {
        halfSize = 0.5f * spacing * shrink;
        bool bFit = true;
        for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
        {
            const uint32_t column = (uint32_t)i % JONESHUDICONS_COLUMNS;
            const uint32_t row    = (uint32_t)i / JONESHUDICONS_COLUMNS;
            const float baseX = startX + spacing * (float)column;
            const float baseZ = startZ - spacing * (float)row;
            const float x     = centerX + shrink * (baseX - centerX);
            const float z     = centerZ + shrink * (baseZ - centerZ);

            if ( !JonesHudIcons_ProjectCell(pHudCamera, x, centerY, z, halfSize, width, height,
                    aRects[i]) )
            {
                bFit = false;
                break;
            }

            aCenters[i][0] = x;
            aCenters[i][1] = centerY;
            aCenters[i][2] = z;
        }

        if ( bFit )
        {
            bCellsFit = true;
            break;
        }

        shrink *= 0.9f;
    }

    if ( !bCellsFit )
    {
        return false;
    }

    float radius = 0.95f * halfSize;
    for ( size_t attempt = 0; attempt < JONESHUDICONS_RADIUS_ATTEMPTS; ++attempt )
    {
        if ( radius <= 0.0f )
        {
            return false;
        }
        if ( JonesHudIcons_CubeFits(pHudCamera, aCenters, aRects, radius) )
        {
            *pOutRadius = radius;
            return true;
        }
        radius *= 0.95f;
    }

    return false;
}

static void JonesHudIcons_LogOmitted(const bool aOmitted[JONESHUDICONS_NUM])
{
    char aIds[128];
    size_t len = 0;
    aIds[0] = '\0';
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        if ( !aOmitted[i] )
        {
            continue;
        }
        const int written = snprintf(aIds + len, sizeof(aIds) - len, "%s%d",
            len ? ", " : "", JonesHudIcons_aTypes[i].inventoryId);
        if ( written < 0 )
        {
            break;
        }
        const size_t writtenSize = (size_t)written;
        if ( writtenSize >= sizeof(aIds) - len )
        {
            len = sizeof(aIds) - 1u;
            break;
        }
        len += writtenSize;
    }

    STDLOG_WARNING("JonesHudIcons: no icon for inventory ids %s.\n", aIds);
}

static bool JonesHudIcons_Bake(const rdCamera* pHudCamera, const rdMatrix34* pHudMatrix,
    rdThing* const aIcons[JONESHUDICONS_NUM], const bool aAvailable[JONESHUDICONS_NUM],
    const rdVector3 aPyrs[JONESHUDICONS_NUM], bool* pbLogged)
{
    *pbLogged = false;

    uint32_t width  = 0;
    uint32_t height = 0;
    stdDisplay_GetBackBufferSize(&width, &height);
    if ( width == 0 || height == 0 )
    {
        return false;
    }

    if ( !pHudCamera || !pHudCamera->pfProject )
    {
        return false;
    }

    rdCamera* const pPrevCamera = rdCamera_g_pCurCamera;
    const rdMatrix34 prevCamMatrix = rdCamera_g_camMatrix;
    const rdVector3 prevCamPyr     = rdCamera_g_camPYR;
    const bool bPrevLitFaces       = rdGetLitFaces();
    const rdRoidFlags prevRenderOptions = rdGetRenterOptions();
    const rdLightMode prevLightingMode  = rdGetLightingMode();

    // Added: project the grid cells and the model radius with the HUD camera before drawing.
    rdCamera_SetCurrent((rdCamera*)pHudCamera);
    rdCamera_Update(pHudMatrix);

    float aCenters[JONESHUDICONS_NUM][3];
    uint32_t aRects[JONESHUDICONS_NUM][4];
    float radius = 0.0f;
    const bool bLayout = JonesHudIcons_ComputeLayout(pHudCamera, width, height, aCenters,
        aRects, &radius);

    // Restore the camera state the projection pass borrowed, then make the frame normally.
    rdCamera_SetCurrent(pPrevCamera);
    rdCamera_g_camMatrix = prevCamMatrix;
    rdCamera_g_camPYR    = prevCamPyr;
    if ( !bLayout )
    {
        return false;
    }

    const uint64_t numPixels = (uint64_t)width * (uint64_t)height;
    if ( numPixels > (uint64_t)SIZE_MAX / 4u )
    {
        return false;
    }
    uint8_t* pPixels = (uint8_t*)STDMALLOC((size_t)(numPixels * 4u));
    if ( !pPixels )
    {
        return false;
    }

    bool bResult         = false;
    bool bFrame          = false;
    bool bHudOpen        = false;
    bool bLitSet         = false;
    bool bRenderStateSet = false;
    bool bCamSet         = false;

    std3D_ClearZBuffer();
    rdCache_AdvanceFrame();
    if ( std3D_StartScene() == 0 )
    {
        bFrame = true;
        std3D_BeginHudLayer();
        bHudOpen = true;

        rdCamera_SetCurrent((rdCamera*)pHudCamera);
        rdCamera_Update(pHudMatrix);
        bCamSet = true;

        rdSetLitFaces(false);
        bLitSet = true;

        // Added: sithRender_Draw normally sets these before a world frame, and the icons are made
        // before the first one; without them the HUD camera's white ambient light is ignored and
        // the models draw black. They must stay set while the draws and the cache flushes read them.
        rdSetRenderOptions((rdRoidFlags)(RDROID_BACKFACE_CULLING_ENABLED | RDROID_USE_AMBIENT_CAMERA_LIGHT));
        rdSetLightingMode(RD_LIGHTING_GOURAUD);
        bRenderStateSet = true;

        for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
        {
            if ( !aAvailable[i] || !aIcons[i] || !aIcons[i]->data.pModel3 )
            {
                continue;
            }
            const rdModel3* pModel = aIcons[i]->data.pModel3;
            if ( pModel->size <= 0.0f )
            {
                continue;
            }
            const float scale = radius / pModel->size;

            rdMatrix34 placement;
            rdMatrix_Identity34(&placement);

            rdVector3 svec;
            svec.x = svec.y = svec.z = scale;
            rdMatrix_PostScale34(&placement, &svec);

            rdVector3 pyr = aPyrs[i];
            rdVector3 rot;
            memset(&rot, 0, sizeof(rot));
            rot.roll = pyr.roll;
            rdMatrix_PostRotate34(&placement, &rot);
            memset(&rot, 0, sizeof(rot));
            rot.pitch = pyr.pitch;
            rdMatrix_PostRotate34(&placement, &rot);
            memset(&rot, 0, sizeof(rot));
            rot.yaw = pyr.yaw;
            rdMatrix_PostRotate34(&placement, &rot);

            placement.dvec.x = aCenters[i][0];
            placement.dvec.y = aCenters[i][1];
            placement.dvec.z = aCenters[i][2];

            rdModel3_Draw(aIcons[i], &placement);
        }

        rdCache_FlushAlpha();
        rdCache_Flush();

        rdSetRenderOptions(prevRenderOptions);
        rdSetLightingMode(prevLightingMode);
        bRenderStateSet = false;

        std3D_EndHudLayer();
        bHudOpen = false;
        std3D_EndScene();
        bFrame = false;

        rdSetLitFaces(bPrevLitFaces);
        bLitSet = false;

        rdCamera_SetCurrent(pPrevCamera);
        rdCamera_g_camMatrix = prevCamMatrix;
        rdCamera_g_camPYR    = prevCamPyr;
        bCamSet = false;

        if ( std3D_ReadHudLayer(pPixels, width, height) )
        {
            for ( uint64_t i = 0; i < numPixels; ++i )
            {
                uint8_t* pPixel = pPixels + (size_t)i * 4u;
                const uint8_t blue = pPixel[0];
                pPixel[0] = pPixel[2]; // Bgra8 to RGBA8, still premultiplied.
                pPixel[2] = blue;
            }

            JonesHudIconImage sheet;
            sheet.width   = width;
            sheet.height  = height;
            sheet.pPixels = pPixels;

            JonesHudIconImage aCropped[JONESHUDICONS_NUM];
            memset(aCropped, 0, sizeof(aCropped));
            bool aOmitted[JONESHUDICONS_NUM];
            memset(aOmitted, 0, sizeof(aOmitted));
            size_t numProduced = 0;
            for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
            {
                if ( aAvailable[i]
                    && JonesHudIconImage_Crop(&sheet, aRects[i][0], aRects[i][1], aRects[i][2],
                        aRects[i][3], &aCropped[i]) )
                {
                    ++numProduced;
                }
                else
                {
                    aOmitted[i] = true;
                }
            }

            if ( numProduced > 0 )
            {
                for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
                {
                    JonesHudIconImage_Free(&JonesHudIcons_aImages[i]);
                    JonesHudIcons_aImages[i] = aCropped[i];
                    memset(&aCropped[i], 0, sizeof(aCropped[i]));
                }
                JonesHudIcons_bHaveSet = true;
                ++JonesHudIcons_generation;
                if ( numProduced < JONESHUDICONS_NUM )
                {
                    JonesHudIcons_LogOmitted(aOmitted);
                    *pbLogged = true;
                }
                bResult = true;
            }
            else
            {
                JonesHudIcons_LogOmitted(aOmitted);
                *pbLogged = true;
            }

            for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
            {
                JonesHudIconImage_Free(&aCropped[i]);
            }
        }
    }

    if ( bHudOpen )
    {
        std3D_EndHudLayer();
    }
    if ( bFrame )
    {
        std3D_EndScene();
    }
    if ( bLitSet )
    {
        rdSetLitFaces(bPrevLitFaces);
    }
    if ( bRenderStateSet )
    {
        rdSetRenderOptions(prevRenderOptions);
        rdSetLightingMode(prevLightingMode);
    }
    if ( bCamSet )
    {
        rdCamera_SetCurrent(pPrevCamera);
        rdCamera_g_camMatrix = prevCamMatrix;
        rdCamera_g_camPYR    = prevCamPyr;
    }

    STDFREE(pPixels);
    return bResult;
}

void JonesHudIcons_Request(void)
{
    JonesHudIcons_bRequested = true;
}

void JonesHudIcons_Update(void)
{
    if ( !JonesHudIcons_bRequested || JonesHudIcons_bHaveSet || JonesHudIcons_bFailed )
    {
        return;
    }

    if ( !sithWorld_g_pCurrentWorld )
    {
        return;
    }

    rdCamera* pHudCamera = NULL;
    rdMatrix34 hudMatrix;
    if ( !JonesHud_GetHudCamera(&pHudCamera, &hudMatrix) )
    {
        return;
    }

    rdThing* aIcons[JONESHUDICONS_NUM];
    rdVector3 aPyrs[JONESHUDICONS_NUM];
    bool aAvailable[JONESHUDICONS_NUM];
    memset(aIcons, 0, sizeof(aIcons));
    memset(aPyrs, 0, sizeof(aPyrs));
    memset(aAvailable, 0, sizeof(aAvailable));
    size_t numAvailable = 0;
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        rdThing* pIcon = NULL;
        rdVector3 pyr  = { 0 };
        if ( JonesHud_GetMenuItemIcon(JonesHudIcons_aTypes[i].menuId, &pIcon, &pyr)
            && pIcon && pIcon->data.pModel3 && pIcon->data.pModel3->size > 0.0f )
        {
            aIcons[i]     = pIcon;
            aPyrs[i]      = pyr;
            aAvailable[i] = true;
            ++numAvailable;
        }
    }

    // Added: wait while no item at all can be drawn; one missing item does not stop the rest.
    if ( numAvailable == 0 )
    {
        return;
    }

    bool bLogged = false;
    if ( !JonesHudIcons_Bake(pHudCamera, &hudMatrix, aIcons, aAvailable, aPyrs, &bLogged) )
    {
        JonesHudIcons_bFailed = true;
        if ( !bLogged )
        {
            STDLOG_ERROR("JonesHudIcons: could not make the item icon images.\n");
        }
    }
}

void JonesHudIcons_Invalidate(void)
{
    JonesHudIcons_DropImages();
    JonesHudIcons_bFailed = false;
}

const JonesHudIconImage* JonesHudIcons_Get(int inventoryId)
{
    if ( !JonesHudIcons_bHaveSet )
    {
        return NULL;
    }

    const JonesHudIconsType* pType = JonesHudIcons_FindType(inventoryId);
    if ( !pType )
    {
        return NULL;
    }

    const size_t index = (size_t)(pType - JonesHudIcons_aTypes);
    const JonesHudIconImage* pImage = &JonesHudIcons_aImages[index];
    if ( !pImage->pPixels || pImage->width == 0u || pImage->height == 0u )
    {
        return NULL;
    }
    return pImage;
}

uint32_t JonesHudIcons_GetGeneration(void)
{
    return JonesHudIcons_generation;
}

void JonesHudIcons_Shutdown(void)
{
    JonesHudIcons_DropImages();
    JonesHudIcons_bRequested = false;
    JonesHudIcons_bFailed    = false;
}
