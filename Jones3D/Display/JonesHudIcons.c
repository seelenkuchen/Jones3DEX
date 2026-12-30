// Added: makes the flat item icons from the HUD menu item models.
#include "JonesHudIcons.h"
#include "JonesHud.h"
#include "JonesHudIconsRow.h"
#include "JonesHudIconsLayout.h"
#include "JonesItemRowGame.h"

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

static JonesHudIconImage JonesHudIcons_aImages[JONESHUDICONS_NUM];
static JonesHudIconsRowSet JonesHudIcons_rowSet;
static bool JonesHudIcons_bRequested = false;
static bool JonesHudIcons_bRowRequested = false;
static bool JonesHudIcons_bHaveSet   = false;
static bool JonesHudIcons_bFailed    = false;
static uint32_t JonesHudIcons_generation = 0;

static void JonesHudIcons_DropImages(void)
{
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        JonesHudIconImage_Free(&JonesHudIcons_aImages[i]);
    }
    JonesHudIconsRow_Clear(&JonesHudIcons_rowSet);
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

static const JonesHudIconsType* JonesHudIcons_FindTypeByMenu(int menuId)
{
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        if ( JonesHudIcons_aTypes[i].menuId == menuId )
        {
            return &JonesHudIcons_aTypes[i];
        }
    }
    return NULL;
}

static void JonesHudIcons_LogOmitted(const bool aOmitted[JONESHUDICONS_NUM],
    const int aInventoryIds[JONESHUDICONS_NUM])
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
            len ? ", " : "", aInventoryIds[i]);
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
    rdThing* const aIcons[JONESHUDICONS_NUM], const bool aActive[JONESHUDICONS_NUM],
    const bool aAvailable[JONESHUDICONS_NUM], const rdVector3 aPyrs[JONESHUDICONS_NUM],
    const int aInventoryIds[JONESHUDICONS_NUM],
    JonesHudIconImage aOutCropped[JONESHUDICONS_NUM], bool* pbLogged)
{
    *pbLogged = false;
    memset(aOutCropped, 0, sizeof(*aOutCropped) * JONESHUDICONS_NUM);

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
    const bool bLayout = JonesHudIconsLayout_Compute(pHudCamera, width, height, aCenters,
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
            if ( !aActive[i] || !aAvailable[i] || !aIcons[i] || !aIcons[i]->data.pModel3 )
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

            bool aOmitted[JONESHUDICONS_NUM];
            memset(aOmitted, 0, sizeof(aOmitted));
            size_t numActive   = 0;
            size_t numProduced = 0;
            for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
            {
                if ( !aActive[i] )
                {
                    continue;
                }
                ++numActive;
                if ( aAvailable[i]
                    && JonesHudIconImage_Crop(&sheet, aRects[i][0], aRects[i][1], aRects[i][2],
                        aRects[i][3], &aOutCropped[i]) )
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
                if ( numProduced < numActive )
                {
                    JonesHudIcons_LogOmitted(aOmitted, aInventoryIds);
                    *pbLogged = true;
                }
                bResult = true;
            }
            else
            {
                JonesHudIcons_LogOmitted(aOmitted, aInventoryIds);
                *pbLogged = true;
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

void JonesHudIcons_RequestRow(void)
{
    JonesHudIcons_bRowRequested = true;
}

static size_t JonesHudIcons_TransferBaseline(JonesHudIconImage aCropped[JONESHUDICONS_NUM])
{
    size_t numProduced = 0;
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        if ( aCropped[i].pPixels && aCropped[i].width > 0u && aCropped[i].height > 0u )
        {
            ++numProduced;
        }
        JonesHudIconImage_Free(&JonesHudIcons_aImages[i]);
        JonesHudIcons_aImages[i] = aCropped[i];
        memset(&aCropped[i], 0, sizeof(aCropped[i]));
    }
    return numProduced;
}

void JonesHudIcons_Update(void)
{
    const bool bRowRequested = JonesHudIcons_bRowRequested;
    JonesHudIcons_bRowRequested = false;

    if ( !JonesHudIcons_bRequested || JonesHudIcons_bFailed )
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

    if ( !JonesHudIcons_bHaveSet )
    {
        rdThing* aIcons[JONESHUDICONS_NUM];
        rdVector3 aPyrs[JONESHUDICONS_NUM];
        bool aActive[JONESHUDICONS_NUM];
        bool aAvailable[JONESHUDICONS_NUM];
        int aInventoryIds[JONESHUDICONS_NUM];
        memset(aIcons, 0, sizeof(aIcons));
        memset(aPyrs, 0, sizeof(aPyrs));
        memset(aAvailable, 0, sizeof(aAvailable));
        for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
        {
            aActive[i]       = true;
            aInventoryIds[i] = JonesHudIcons_aTypes[i].inventoryId;
        }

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
        JonesHudIconImage aCropped[JONESHUDICONS_NUM];
        if ( !JonesHudIcons_Bake(pHudCamera, &hudMatrix, aIcons, aActive, aAvailable, aPyrs,
                aInventoryIds, aCropped, &bLogged) )
        {
            for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
            {
                JonesHudIconImage_Free(&aCropped[i]);
            }
            JonesHudIcons_bFailed = true;
            if ( !bLogged )
            {
                STDLOG_ERROR("JonesHudIcons: could not make the item icon images.\n");
            }
            return;
        }

        if ( JonesHudIcons_TransferBaseline(aCropped) > 0 )
        {
            JonesHudIcons_bHaveSet = true;
            ++JonesHudIcons_generation;
        }
        return;
    }

    if ( !bRowRequested )
    {
        return;
    }

    // Added: keep the carried row items' extra icons in step with the player's inventory.
    JonesItemRowItem aCarried[JONESITEMROW_MAX_ITEMS];
    size_t numCarried = JonesItemRowGame_CollectCarried(aCarried,
        JONESITEMROW_MAX_ITEMS);
    if ( numCarried > JONESITEMROW_MAX_ITEMS )
    {
        numCarried = JONESITEMROW_MAX_ITEMS;
    }

    JonesItemRowItem aWanted[JONESHUDICONSROW_MAX_ENTRIES];
    size_t numWanted = 0;
    for ( size_t i = 0; i < numCarried; ++i )
    {
        // Items already in the fixed set keep their byte-identical image.
        if ( JonesHudIcons_FindTypeByMenu(aCarried[i].menuId) )
        {
            continue;
        }
        aWanted[numWanted++] = aCarried[i];
    }

    // Added: the treasure chest picture is always requested with the row pictures, even with
    // no money or treasure; it is not an item of the row.
    if ( numWanted < JONESHUDICONSROW_MAX_ENTRIES )
    {
        JonesItemRowItem chest;
        memset(&chest, 0, sizeof(chest));
        chest.menuId      = JONESHUD_MENU_TREASURE_CHEST;
        chest.inventoryId = -1;
        aWanted[numWanted++] = chest;
    }

    if ( JonesHudIconsRow_Sync(&JonesHudIcons_rowSet, aWanted, numWanted) )
    {
        ++JonesHudIcons_generation;
    }

    size_t aPassEntries[JONESHUDICONS_NUM];
    const size_t numPass = JonesHudIconsRow_SelectPending(&JonesHudIcons_rowSet,
        aPassEntries, JONESHUDICONS_NUM);
    if ( numPass == 0 )
    {
        return;
    }

    rdThing* aIcons[JONESHUDICONS_NUM];
    rdVector3 aPyrs[JONESHUDICONS_NUM];
    bool aActive[JONESHUDICONS_NUM];
    bool aAvailable[JONESHUDICONS_NUM];
    int aInventoryIds[JONESHUDICONS_NUM];
    memset(aIcons, 0, sizeof(aIcons));
    memset(aPyrs, 0, sizeof(aPyrs));
    memset(aActive, 0, sizeof(aActive));
    memset(aAvailable, 0, sizeof(aAvailable));
    memset(aInventoryIds, 0, sizeof(aInventoryIds));

    size_t numAvailable = 0;
    for ( size_t slot = 0; slot < numPass; ++slot )
    {
        JonesHudIconsRowEntry* pEntry = JonesHudIconsRow_Get(&JonesHudIcons_rowSet,
            aPassEntries[slot]);
        aActive[slot]       = true;
        aInventoryIds[slot] = pEntry->inventoryId;

        rdThing* pIcon = NULL;
        rdVector3 pyr  = { 0 };
        if ( JonesHud_GetMenuItemIcon(pEntry->menuId, &pIcon, &pyr)
            && pIcon && pIcon->data.pModel3 && pIcon->data.pModel3->size > 0.0f )
        {
            aIcons[slot]     = pIcon;
            aPyrs[slot]      = pyr;
            aAvailable[slot] = true;
            ++numAvailable;
        }
    }

    if ( numAvailable == 0 )
    {
        bool aOmitted[JONESHUDICONS_NUM];
        memset(aOmitted, 0, sizeof(aOmitted));
        for ( size_t slot = 0; slot < numPass; ++slot )
        {
            aOmitted[slot] = true;
            JonesHudIconsRow_MarkOmitted(&JonesHudIcons_rowSet, aPassEntries[slot]);
        }
        JonesHudIcons_LogOmitted(aOmitted, aInventoryIds);
        return;
    }

    bool bLogged = false;
    JonesHudIconImage aCropped[JONESHUDICONS_NUM];
    if ( !JonesHudIcons_Bake(pHudCamera, &hudMatrix, aIcons, aActive, aAvailable, aPyrs,
            aInventoryIds, aCropped, &bLogged) )
    {
        for ( size_t slot = 0; slot < numPass; ++slot )
        {
            JonesHudIconsRow_MarkOmitted(&JonesHudIcons_rowSet, aPassEntries[slot]);
        }
        for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
        {
            JonesHudIconImage_Free(&aCropped[i]);
        }
        if ( !bLogged )
        {
            STDLOG_ERROR("JonesHudIcons: could not make the item icon images.\n");
        }
        return;
    }

    bool bAnyImage = false;
    for ( size_t slot = 0; slot < numPass; ++slot )
    {
        const size_t entryIndex = aPassEntries[slot];
        if ( aCropped[slot].pPixels && aCropped[slot].width > 0u
            && aCropped[slot].height > 0u )
        {
            JonesHudIconsRow_SetImage(&JonesHudIcons_rowSet, entryIndex,
                &aCropped[slot]);
            bAnyImage = true;
        }
        else
        {
            JonesHudIconsRow_MarkOmitted(&JonesHudIcons_rowSet, entryIndex);
        }
        JonesHudIconImage_Free(&aCropped[slot]);
    }
    if ( bAnyImage )
    {
        ++JonesHudIcons_generation;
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
    if ( pType )
    {
        const size_t index = (size_t)(pType - JonesHudIcons_aTypes);
        const JonesHudIconImage* pImage = &JonesHudIcons_aImages[index];
        if ( !pImage->pPixels || pImage->width == 0u || pImage->height == 0u )
        {
            return NULL;
        }
        return pImage;
    }

    return JonesHudIconsRow_GetImageByInventory(&JonesHudIcons_rowSet, inventoryId);
}

const JonesHudIconImage* JonesHudIcons_GetByMenuId(int menuId)
{
    if ( !JonesHudIcons_bHaveSet )
    {
        return NULL;
    }

    const JonesHudIconsType* pType = JonesHudIcons_FindTypeByMenu(menuId);
    if ( pType )
    {
        const size_t index = (size_t)(pType - JonesHudIcons_aTypes);
        const JonesHudIconImage* pImage = &JonesHudIcons_aImages[index];
        if ( !pImage->pPixels || pImage->width == 0u || pImage->height == 0u )
        {
            return NULL;
        }
        return pImage;
    }

    return JonesHudIconsRow_GetImageByMenu(&JonesHudIcons_rowSet, menuId);
}

uint32_t JonesHudIcons_GetGeneration(void)
{
    return JonesHudIcons_generation;
}

void JonesHudIcons_Shutdown(void)
{
    JonesHudIcons_DropImages();
    JonesHudIcons_bRequested = false;
    JonesHudIcons_bRowRequested = false;
    JonesHudIcons_bFailed    = false;
}
