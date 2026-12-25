// Added: stars and shooting stars on the night sky; see sithStarrySky.h.
//
// Why stars show only where the sky is visible:
// - Where: a star is drawn only if its centre lies in one of the night sky faces sithRender drew this
//   frame. Those are already clipped to the frustum of their sector, so other skies and undrawn gaps
//   in the level get no stars.
// - Depth: the sky faces write the depth 0.99996948 and the stars use the very same sz and rhw, so the
//   depth test (less or equal) passes on the sky itself and fails on everything of the level in front.
// - Order: sithRender_RenderSectors flushes rdCache first, so the depth buffer holds the sky and all
//   opaque level surfaces when the stars come. rdCache draws the opaque list in the order it was
//   filled, and the stars go through that list and are flushed here. Things, particles and water
//   surfaces are drawn later, over the stars.
// The stars don't write depth. A draw without depth write keeps the normal target too, so for bloom,
// depth of field, motion blur, light shafts and the lens flare a star's pixels stay sky.
// The depth of field blurs the sky most; sithRender tells it to leave a starry sky sharp (std3D_SetSharpSky).
#include "sithStarrySky.h"

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Raster/rdCache.h>

#include <sith/Engine/sithRenderSky.h>
#include <sith/Engine/sithSkyCloudMask.h>
#include <sith/Engine/sithSkyPicture.h>
#include <sith/Engine/sithStarField.h>
#include <sith/Gameplay/sithTime.h>

#include <std/General/std3D.h>
#include <std/General/stdColor.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdMemory.h>
#include <std/General/stdUtil.h>

#include <math.h>

#define SITHSTARRYSKY_MAXFACES       256u
#define SITHSTARRYSKY_MAXFACEVERTS   4096u
#define SITHSTARRYSKY_DOTSIZE        32u   // texels
#define SITHSTARRYSKY_DOTWIDTH       3.0f  // the dot texture's width in widths at half brightness
#define SITHSTARRYSKY_MINALPHA       0.006f
#define SITHSTARRYSKY_MINVIEWDEPTH   0.05f // directions closer to the side of the view aren't projected
#define SITHSTARRYSKY_BLINDCOVER     0.5f  // the cloud cover used when the picture can't be read
#define SITHSTARRYSKY_STREAKSEGMENTS 6u
#define SITHSTARRYSKY_STREAKALPHA    0.85f

typedef struct sSithStarrySkyFace
{
    const rdFace* pFace;
    size_t firstVertex;
    size_t numVertices;
    float left;
    float top;
    float right;
    float bottom;
} SithStarrySkyFace;

// The horizon skies that show a night, compared ignoring case.
static const char* const sithStarrySky_aNightSkies[] = {
    "sea_sky_night_large.mat",
};

static bool sithStarrySky_bEnabled = false;

// Level state, from Open to Close. What Prepare makes is there from the first use with the option on;
// a material without textures wasn't made.
static const rdMaterial* sithStarrySky_pSkyMaterial = NULL;
static bool sithStarrySky_bPrepared                 = false;
static bool sithStarrySky_bHasMask                  = false;
static SithSkyCloudMask sithStarrySky_mask;
static tSystemTexture sithStarrySky_dotTexture;
static rdMaterial sithStarrySky_dotMaterial;
static tSystemTexture sithStarrySky_cleanTexture; // the sky picture without its painted stars
static rdMaterial sithStarrySky_cleanMaterial;

// Frame state, from the first AddSkyFace to Draw
static size_t sithStarrySky_numFaces       = 0;
static size_t sithStarrySky_numVertices    = 0;
static bool sithStarrySky_bFacesIncomplete = false;
static float sithStarrySky_skyDepth;
static float sithStarrySky_skyRhw;
static SithStarrySkyFace sithStarrySky_bounds;
static SithStarrySkyFace sithStarrySky_aFaces[SITHSTARRYSKY_MAXFACES];
static rdVector2 sithStarrySky_aVertices[SITHSTARRYSKY_MAXFACEVERTS];

void J3DAPI sithStarrySky_SetEnabled(bool bEnabled)
{
    sithStarrySky_bEnabled = bEnabled;
}

bool J3DAPI sithStarrySky_IsEnabled(void)
{
    return sithStarrySky_bEnabled;
}

bool J3DAPI sithStarrySky_IsNightSky(const char* pMaterialName)
{
    if ( !pMaterialName )
    {
        return false;
    }

    for ( size_t i = 0; i < STD_ARRAYLEN(sithStarrySky_aNightSkies); ++i )
    {
        if ( streqi(pMaterialName, sithStarrySky_aNightSkies[i]) )
        {
            return true;
        }
    }
    return false;
}

static void sithStarrySky_ForgetFaces(void)
{
    sithStarrySky_numFaces         = 0;
    sithStarrySky_numVertices      = 0;
    sithStarrySky_bFacesIncomplete = false;
}

// One level of the star texture: white, with a round bell curve in alpha that is half as strong half
// a SITHSTARRYSKY_DOTWIDTH-th of the width from the centre and practically zero at the border.
static tVBuffer* sithStarrySky_NewDotLevel(uint32_t size, const ColorInfo* pFormat, int bColorKey, LPDDCOLORKEY pColorKey)
{
    tRasterInfo rasterInfo = { 0 };
    rasterInfo.width     = size;
    rasterInfo.height    = size;
    rasterInfo.colorInfo = stdColor_cfARGB8888;
    tVBuffer* pBuffer = stdDisplay_VBufferNew(&rasterInfo, /*bUseVSurface=*/0, /*bUseVideoMemory=*/0);
    if ( !pBuffer )
    {
        return NULL;
    }

    stdDisplay_VBufferLock(pBuffer);
    for ( uint32_t row = 0; row < size; ++row )
    {
        uint32_t* pRow = (uint32_t*)&pBuffer->pPixels[row * pBuffer->rasterInfo.rowSize];
        for ( uint32_t col = 0; col < size; ++col )
        {
            const float x     = (((float)col + 0.5f) / (float)size - 0.5f) * SITHSTARRYSKY_DOTWIDTH;
            const float y     = (((float)row + 0.5f) / (float)size - 0.5f) * SITHSTARRYSKY_DOTWIDTH;
            const float alpha = expf(-2.7725887f * (x * x + y * y)); // 4 ln 2
            pRow[col] = STD_COLOR_ARGB((uint32_t)(alpha * 255.0f + 0.5f), 255, 255, 255);
        }
    }
    stdDisplay_VBufferUnlock(pBuffer);

    tVBuffer* pConverted = stdDisplay_VBufferConvertColorFormat(pFormat, pBuffer, bColorKey, pColorKey);
    if ( !pConverted )
    {
        stdDisplay_VBufferFree(pBuffer);
    }
    return pConverted;
}

// Two levels of our own, both the exact curve: with a single one the renderer would add smaller box
// filtered levels, which blur the smallest stars.
static bool sithStarrySky_MakeDotMaterial(void)
{
    if ( !std3D_GetNumTextureFormats() )
    {
        return false;
    }

    ColorInfo format;
    int bColorKey          = 0;
    LPDDCOLORKEY pColorKey = NULL;
    std3D_GetTextureFormat(STDCOLOR_FORMAT_RGBA, &format, &bColorKey, &pColorKey);

    tVBuffer* apLevels[2] = {
        sithStarrySky_NewDotLevel(SITHSTARRYSKY_DOTSIZE, &format, bColorKey, pColorKey),
        sithStarrySky_NewDotLevel(SITHSTARRYSKY_DOTSIZE / 2u, &format, bColorKey, pColorKey),
    };
    if ( apLevels[0] && apLevels[1] )
    {
        std3D_AllocSystemTexture(&sithStarrySky_dotTexture, apLevels, STD_ARRAYLEN(apLevels), STDCOLOR_FORMAT_RGBA);
    }

    for ( size_t i = 0; i < STD_ARRAYLEN(apLevels); ++i )
    {
        if ( apLevels[i] )
        {
            stdDisplay_VBufferFree(apLevels[i]);
        }
    }

    if ( sithStarrySky_dotTexture.numMipLevels == 0 )
    {
        return false;
    }

    STD_STRCPY(sithStarrySky_dotMaterial.aName, "starrysky_dot");
    sithStarrySky_dotMaterial.formatType = STDCOLOR_FORMAT_RGBA;
    sithStarrySky_dotMaterial.width      = SITHSTARRYSKY_DOTSIZE;
    sithStarrySky_dotMaterial.height     = SITHSTARRYSKY_DOTSIZE;
    sithStarrySky_dotMaterial.numCels    = 1;
    sithStarrySky_dotMaterial.aTextures  = &sithStarrySky_dotTexture;
    return true;
}

// The copy of the sky picture without its painted stars. They are single texels, which would show as
// squares beside the round stars now that no depth of field softens the sky.
static bool sithStarrySky_MakeCleanMaterial(void)
{
    tVBuffer* pPicture = sithSkyPicture_NewCleanBuffer(sithStarrySky_pSkyMaterial);
    if ( !pPicture )
    {
        return false;
    }

    // The renderer keeps the 32 bits where the device has such a format.
    std3D_AllocSystemTexture(&sithStarrySky_cleanTexture, &pPicture, 1, STDCOLOR_FORMAT_RGB);
    stdDisplay_VBufferFree(pPicture);
    if ( sithStarrySky_cleanTexture.numMipLevels == 0 )
    {
        return false;
    }

    sithStarrySky_cleanMaterial            = *sithStarrySky_pSkyMaterial;
    sithStarrySky_cleanMaterial.formatType = STDCOLOR_FORMAT_RGB;
    sithStarrySky_cleanMaterial.curCelNum  = 0;
    sithStarrySky_cleanMaterial.aTextures  = &sithStarrySky_cleanTexture;
    return true;
}

static void sithStarrySky_Prepare(void)
{
    if ( !sithStarrySky_MakeDotMaterial() )
    {
        SITHLOG_ERROR("Can't make the star texture, the night sky stays as it is.\n");
        return;
    }

    if ( !sithStarrySky_MakeCleanMaterial() )
    {
        SITHLOG_STATUS("Can't clean the picture '%s', its painted stars stay.\n", sithStarrySky_pSkyMaterial->aName);
    }

    sithStarrySky_bHasMask = sithSkyCloudMask_Build(&sithStarrySky_mask,
        sithStarrySky_cleanMaterial.aTextures ? &sithStarrySky_cleanMaterial : sithStarrySky_pSkyMaterial);
}

void J3DAPI sithStarrySky_Open(const SithWorld* pWorld)
{
    sithStarrySky_Close();
    if ( !pWorld || !pWorld->aSurfaces )
    {
        return;
    }

    for ( size_t i = 0; i < pWorld->numSurfaces; ++i )
    {
        const SithSurface* pSurface = &pWorld->aSurfaces[i];
        if ( (pSurface->flags & SITH_SURFACE_HORIZONSKY) != 0 && pSurface->face.pMaterial
            && sithStarrySky_IsNightSky(pSurface->face.pMaterial->aName) )
        {
            sithStarrySky_pSkyMaterial = pSurface->face.pMaterial;
            break;
        }
    }

    sithStarrySky_IsShown(); // prepares now, while the level loads, if the option is on
}

void sithStarrySky_Close(void)
{
    sithStarrySky_ForgetFaces();
    if ( sithStarrySky_dotTexture.numMipLevels != 0 )
    {
        std3D_ClearSystemTexture(&sithStarrySky_dotTexture);
    }

    if ( sithStarrySky_cleanTexture.numMipLevels != 0 )
    {
        std3D_ClearSystemTexture(&sithStarrySky_cleanTexture);
    }

    STD_ZEROMEM(&sithStarrySky_dotMaterial, sizeof(sithStarrySky_dotMaterial));
    STD_ZEROMEM(&sithStarrySky_cleanMaterial, sizeof(sithStarrySky_cleanMaterial));
    sithStarrySky_pSkyMaterial = NULL;
    sithStarrySky_bPrepared    = false;
    sithStarrySky_bHasMask     = false;
}

bool sithStarrySky_IsShown(void)
{
    if ( !sithStarrySky_bEnabled || !sithStarrySky_pSkyMaterial )
    {
        return false;
    }

    if ( !sithStarrySky_bPrepared )
    {
        sithStarrySky_bPrepared = true; // tried once a level
        sithStarrySky_Prepare();
    }
    return sithStarrySky_dotMaterial.aTextures != NULL;
}

rdMaterial* J3DAPI sithStarrySky_GetSkyMaterial(rdMaterial* pMaterial)
{
    const bool bClean = pMaterial && pMaterial == sithStarrySky_pSkyMaterial && sithStarrySky_IsShown()
        && sithStarrySky_cleanMaterial.aTextures;
    return bClean ? &sithStarrySky_cleanMaterial : pMaterial;
}

void J3DAPI sithStarrySky_AddSkyFace(const rdFace* pFace, const StdVertexTL* aVertices, size_t numVertices)
{
    if ( pFace->pMaterial != sithStarrySky_pSkyMaterial || numVertices < 3u || !sithStarrySky_IsShown() )
    {
        return;
    }

    SithStarrySkyFace face = { 0 };
    face.pFace       = pFace;
    face.firstVertex = sithStarrySky_numVertices;
    face.numVertices = numVertices;
    face.left        = aVertices[0].sx;
    face.right       = aVertices[0].sx;
    face.top         = aVertices[0].sy;
    face.bottom      = aVertices[0].sy;
    for ( size_t i = 1; i < numVertices; ++i )
    {
        face.left   = J3DMIN(face.left, aVertices[i].sx);
        face.right  = J3DMAX(face.right, aVertices[i].sx);
        face.top    = J3DMIN(face.top, aVertices[i].sy);
        face.bottom = J3DMAX(face.bottom, aVertices[i].sy);
    }

    if ( sithStarrySky_numFaces == 0 )
    {
        sithStarrySky_skyDepth = aVertices[0].sz;
        sithStarrySky_skyRhw   = aVertices[0].rhw;
        sithStarrySky_bounds   = face;
    }
    else
    {
        sithStarrySky_bounds.left   = J3DMIN(sithStarrySky_bounds.left, face.left);
        sithStarrySky_bounds.right  = J3DMAX(sithStarrySky_bounds.right, face.right);
        sithStarrySky_bounds.top    = J3DMIN(sithStarrySky_bounds.top, face.top);
        sithStarrySky_bounds.bottom = J3DMAX(sithStarrySky_bounds.bottom, face.bottom);
    }

    // With more faces than fit, the places are no longer all known and the depth test alone decides.
    if ( sithStarrySky_numFaces >= SITHSTARRYSKY_MAXFACES
        || numVertices > SITHSTARRYSKY_MAXFACEVERTS - sithStarrySky_numVertices )
    {
        sithStarrySky_bFacesIncomplete = true;
        return;
    }

    for ( size_t i = 0; i < numVertices; ++i )
    {
        sithStarrySky_aVertices[sithStarrySky_numVertices + i].x = aVertices[i].sx;
        sithStarrySky_aVertices[sithStarrySky_numVertices + i].y = aVertices[i].sy;
    }
    sithStarrySky_numVertices += numVertices;
    sithStarrySky_aFaces[sithStarrySky_numFaces++] = face;
}

static bool sithStarrySky_IsInBounds(const SithStarrySkyFace* pFace, float sx, float sy)
{
    return sx >= pFace->left && sx <= pFace->right && sy >= pFace->top && sy <= pFace->bottom;
}

// The sky faces are convex, so a point is inside when it lies on the same side of every edge.
static bool sithStarrySky_IsInFace(const SithStarrySkyFace* pFace, float sx, float sy)
{
    if ( !sithStarrySky_IsInBounds(pFace, sx, sy) )
    {
        return false;
    }

    const rdVector2* aVerts = &sithStarrySky_aVertices[pFace->firstVertex];
    bool bLeft  = false;
    bool bRight = false;
    for ( size_t i = 0; i < pFace->numVertices; ++i )
    {
        const rdVector2* pStart = &aVerts[i];
        const rdVector2* pEnd   = &aVerts[(i + 1u) % pFace->numVertices];
        const float cross = (pEnd->x - pStart->x) * (sy - pStart->y) - (pEnd->y - pStart->y) * (sx - pStart->x);
        bLeft  |= cross < 0.0f;
        bRight |= cross > 0.0f;
    }
    return !(bLeft && bRight);
}

// How much of a star gets through the sky picture at a screen position: 0 outside the night sky and
// behind clouds, 1 in the clear sky. Where the picture can't be read every star is dimmed the same;
// as stars are blended over the sky, a bright cloud then still leaves little of them to see.
static float sithStarrySky_GetVisibility(float sx, float sy)
{
    if ( !sithStarrySky_IsInBounds(&sithStarrySky_bounds, sx, sy) )
    {
        return 0.0f;
    }

    const SithStarrySkyFace* pFound = NULL;
    for ( size_t i = 0; i < sithStarrySky_numFaces && !pFound; ++i )
    {
        if ( sithStarrySky_IsInFace(&sithStarrySky_aFaces[i], sx, sy) )
        {
            pFound = &sithStarrySky_aFaces[i];
        }
    }

    if ( !pFound )
    {
        if ( !sithStarrySky_bFacesIncomplete )
        {
            return 0.0f;
        }
        pFound = &sithStarrySky_bounds;
    }

    if ( !sithStarrySky_bHasMask )
    {
        return 1.0f - SITHSTARRYSKY_BLINDCOVER;
    }

    rdVector2 texCoord;
    sithRenderSky_GetHorizonTexCoord(pFound->pFace, sx, sy, &texCoord);
    return 1.0f - sithSkyCloudMask_Sample(&sithStarrySky_mask, texCoord.x, texCoord.y);
}

// The screen position of a world direction. False when it points behind or far to the side of the view.
static bool sithStarrySky_ProjectDir(const rdVector3* pDir, rdVector3* pScreen)
{
    rdVector3 viewDir;
    rdMatrix_TransformVector34(&viewDir, pDir, &rdCamera_g_pCurCamera->viewMatrix);
    if ( viewDir.y < SITHSTARRYSKY_MINVIEWDEPTH )
    {
        return false;
    }

    rdCamera_g_pCurCamera->pfProject(pScreen, &viewDir);
    return true;
}

// A new opaque-list entry of the star texture; NULL when rdCache has no room. The caller sets the
// screen and texture positions and the alpha of the four vertices and adds the face. rdCache flushes
// the list by itself when it is full.
static rdCacheProcEntry* sithStarrySky_NewQuad(rdLightMode lightingMode, const rdVector3* pColor)
{
    rdCacheProcEntry* pPoly = rdCache_GetProcEntry();
    if ( !pPoly )
    {
        return NULL;
    }

    // Translucent to have the vertex alpha drawn; no fog flag, so fog neither hides nor tints a star.
    pPoly->flags = RD_FF_SKY_SURFACE | RD_FF_TEX_TRANSLUCENT | RD_FF_ZWRITE_DISABLED
        | RD_FF_TEX_CLAMP_X | RD_FF_TEX_CLAMP_Y;
    pPoly->lightingMode     = lightingMode;
    pPoly->pMaterial        = &sithStarrySky_dotMaterial;
    pPoly->matCelNum        = 0;
    pPoly->extraLight.red   = pColor->x;
    pPoly->extraLight.green = pColor->y;
    pPoly->extraLight.blue  = pColor->z;
    pPoly->extraLight.alpha = 1.0f;
    return pPoly;
}

static void sithStarrySky_SetVertex(rdCacheProcEntry* pPoly, size_t num, float sx, float sy, float tu, float tv, float alpha)
{
    StdVertexTL* pVertex = &pPoly->aVertices[num];
    pVertex->sx  = sx;
    pVertex->sy  = sy;
    pVertex->sz  = sithStarrySky_skyDepth;
    pVertex->rhw = sithStarrySky_skyRhw;
    pVertex->tu  = tu;
    pVertex->tv  = tv;

    rdVector4* pIntensity = &pPoly->aVertIntensities[num];
    pIntensity->red   = 0.0f;
    pIntensity->green = 0.0f;
    pIntensity->blue  = 0.0f;
    pIntensity->alpha = J3DMIN(alpha, 1.0f);
}

static void sithStarrySky_DrawDot(float sx, float sy, float width, const rdVector3* pColor, float alpha)
{
    if ( alpha < SITHSTARRYSKY_MINALPHA )
    {
        return;
    }

    rdCacheProcEntry* pPoly = sithStarrySky_NewQuad(RD_LIGHTING_LIT, pColor);
    if ( !pPoly )
    {
        return;
    }

    const float half = 0.5f * SITHSTARRYSKY_DOTWIDTH * width;
    sithStarrySky_SetVertex(pPoly, 0, sx - half, sy - half, 0.0f, 0.0f, alpha);
    sithStarrySky_SetVertex(pPoly, 1, sx + half, sy - half, 1.0f, 0.0f, alpha);
    sithStarrySky_SetVertex(pPoly, 2, sx + half, sy + half, 1.0f, 1.0f, alpha);
    sithStarrySky_SetVertex(pPoly, 3, sx - half, sy + half, 0.0f, 1.0f, alpha);
    rdCache_AddProcFace(4);
}

static void sithStarrySky_DrawStars(double secTime, float renderHeight)
{
    const SithStar* aStars = sithStarField_GetStars();
    for ( size_t i = 0; i < SITHSTARFIELD_NUMSTARS; ++i )
    {
        const SithStar* pStar = &aStars[i];
        rdVector3 screenPos;
        if ( !sithStarrySky_ProjectDir(&pStar->dir, &screenPos)
            || !sithStarrySky_IsInBounds(&sithStarrySky_bounds, screenPos.x, screenPos.y) )
        {
            continue;
        }

        float scale;
        const float width = sithStarField_FitSize(pStar->size, renderHeight, &scale);
        float alpha       = pStar->brightness * scale;
        if ( alpha < SITHSTARRYSKY_MINALPHA )
        {
            continue;
        }

        alpha *= sithStarrySky_GetVisibility(screenPos.x, screenPos.y) * sithStarField_GetTwinkle(pStar, secTime);
        sithStarrySky_DrawDot(screenPos.x, screenPos.y, width, &pStar->color, alpha);
    }
}

// The path of a shooting star is a great circle, a straight line on the screen: a strip of quads from
// the end of the tail to the head, getting wider and brighter, and a dot at the head.
static void sithStarrySky_DrawShootingStar(double secTime, float renderHeight)
{
    static const rdVector3 color = { 0.86f, 0.94f, 1.0f };

    SithShootingStar streak;
    if ( !sithStarField_GetShootingStar(secTime, &streak) )
    {
        return;
    }

    rdVector3 aPoints[SITHSTARRYSKY_STREAKSEGMENTS + 1u];
    float aAlphas[SITHSTARRYSKY_STREAKSEGMENTS + 1u];
    float aWidths[SITHSTARRYSKY_STREAKSEGMENTS + 1u];
    for ( size_t i = 0; i <= SITHSTARRYSKY_STREAKSEGMENTS; ++i )
    {
        const float part = (float)i / (float)SITHSTARRYSKY_STREAKSEGMENTS;
        rdVector3 dir;
        sithStarField_GetPathDir(&streak, streak.tailAngle + (streak.headAngle - streak.tailAngle) * part, &dir);
        if ( !sithStarrySky_ProjectDir(&dir, &aPoints[i]) )
        {
            return;
        }

        // The strip is a line, so its light goes with the width, not the width squared.
        float scale;
        aWidths[i] = sithStarField_FitSize(streak.size * (0.35f + 0.65f * part), renderHeight, &scale);
        aAlphas[i] = SITHSTARRYSKY_STREAKALPHA * streak.brightness * part * part * sqrtf(scale)
            * sithStarrySky_GetVisibility(aPoints[i].x, aPoints[i].y);
    }

    const rdVector3* pTail = &aPoints[0];
    const rdVector3* pHead = &aPoints[SITHSTARRYSKY_STREAKSEGMENTS];
    const float deltaX     = pHead->x - pTail->x;
    const float deltaY     = pHead->y - pTail->y;
    const float length     = sqrtf(deltaX * deltaX + deltaY * deltaY);
    if ( length > 1.0f )
    {
        const float sideX = -deltaY / length * 0.5f * SITHSTARRYSKY_DOTWIDTH;
        const float sideY = deltaX / length * 0.5f * SITHSTARRYSKY_DOTWIDTH;
        for ( size_t i = 0; i < SITHSTARRYSKY_STREAKSEGMENTS; ++i )
        {
            if ( aAlphas[i] < SITHSTARRYSKY_MINALPHA && aAlphas[i + 1u] < SITHSTARRYSKY_MINALPHA )
            {
                continue;
            }

            rdCacheProcEntry* pPoly = sithStarrySky_NewQuad(RD_LIGHTING_GOURAUD, &color);
            if ( !pPoly )
            {
                return;
            }

            // Along the middle of the dot texture, whose curve across is the profile of the strip.
            const rdVector3* pFrom = &aPoints[i];
            const rdVector3* pTo   = &aPoints[i + 1u];
            const float fromWidth  = aWidths[i];
            const float toWidth    = aWidths[i + 1u];
            sithStarrySky_SetVertex(pPoly, 0, pFrom->x - sideX * fromWidth, pFrom->y - sideY * fromWidth, 0.5f, 0.0f, aAlphas[i]);
            sithStarrySky_SetVertex(pPoly, 1, pFrom->x + sideX * fromWidth, pFrom->y + sideY * fromWidth, 0.5f, 1.0f, aAlphas[i]);
            sithStarrySky_SetVertex(pPoly, 2, pTo->x + sideX * toWidth, pTo->y + sideY * toWidth, 0.5f, 1.0f, aAlphas[i + 1u]);
            sithStarrySky_SetVertex(pPoly, 3, pTo->x - sideX * toWidth, pTo->y - sideY * toWidth, 0.5f, 0.0f, aAlphas[i + 1u]);
            rdCache_AddProcFace(4);
        }
    }

    sithStarrySky_DrawDot(pHead->x, pHead->y, 1.2f * aWidths[SITHSTARRYSKY_STREAKSEGMENTS], &color,
        aAlphas[SITHSTARRYSKY_STREAKSEGMENTS]);
}

void sithStarrySky_Draw(void)
{
    if ( sithStarrySky_numFaces == 0 )
    {
        return;
    }

    // In the wireframe and untextured debug views the dots would be drawn as big squares.
    const rdCamera* pCamera = rdCamera_g_pCurCamera;
    if ( sithStarrySky_bEnabled && rdroid_g_curGeometryMode == RD_GEOMETRY_FULL
        && pCamera && pCamera->pCanvas && pCamera->projectType == RDCAMERA_PROJECT_PERSPECTIVE )
    {
        const double secTime     = (double)sithTime_GetRenderGameTime();
        const float renderHeight = (float)(pCamera->pCanvas->rect.bottom - pCamera->pCanvas->rect.top);
        sithStarrySky_DrawStars(secTime, renderHeight);
        sithStarrySky_DrawShootingStar(secTime, renderHeight);
        rdCache_Flush();
    }

    sithStarrySky_ForgetFaces();
}
