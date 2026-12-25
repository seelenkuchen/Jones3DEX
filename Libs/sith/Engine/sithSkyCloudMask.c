// Added: where the clouds are in a night sky picture; see sithSkyCloudMask.h.
#include "sithSkyCloudMask.h"

#include <sith/Engine/sithSkyPicture.h>

#include <std/General/stdColor.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdMemory.h>

#include <math.h>

static_assert(SITHSKYPICTURE_MINSIZE >= SITHSKYCLOUDMASK_SIZE, "every mask cell has a texel");

static float sithSkyCloudMask_SmoothStep(float edge0, float edge1, float x)
{
    float t = (x - edge0) / (edge1 - edge0);
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

// The cover of a cell with the given mean colour. The clear night sky has next to no red, its darkest
// channel, while clouds are grey; haze that is only bright hides part of the stars.
static float sithSkyCloudMask_GetCover(float red, float green, float blue)
{
    const float grey  = J3DMIN(red, J3DMIN(green, blue));
    const float luma  = 0.2126f * red + 0.7152f * green + 0.0722f * blue;
    const float cloud = sithSkyCloudMask_SmoothStep(0.03f, 0.15f, grey);
    const float haze  = sithSkyCloudMask_SmoothStep(0.12f, 0.34f, luma);
    return 1.0f - (1.0f - cloud) * (1.0f - haze);
}

bool J3DAPI sithSkyCloudMask_Build(SithSkyCloudMask* pOut, const rdMaterial* pMaterial)
{
    tVBuffer* pBuffer = sithSkyPicture_GetBuffer(pMaterial);
    if ( !pOut || !pBuffer )
    {
        return false;
    }

    const size_t width  = pBuffer->rasterInfo.width;
    const size_t height = pBuffer->rasterInfo.height;
    uint32_t* aRow      = (uint32_t*)STDMALLOC(width * sizeof(uint32_t));
    if ( !aRow )
    {
        return false;
    }

    if ( !stdDisplay_VBufferLockReadOnly(pBuffer) )
    {
        STDFREE(aRow);
        return false;
    }

    size_t row = 0;
    for ( size_t cellRow = 0; cellRow < SITHSKYCLOUDMASK_SIZE; ++cellRow )
    {
        uint32_t aSums[SITHSKYCLOUDMASK_SIZE][3] = { { 0 } };
        uint32_t aCounts[SITHSKYCLOUDMASK_SIZE]  = { 0 };
        const size_t endRow = (cellRow + 1u) * height / SITHSKYCLOUDMASK_SIZE;
        for ( ; row < endRow; ++row )
        {
            sithSkyPicture_ReadRow(pBuffer, row, aRow);
            for ( size_t col = 0; col < width; ++col )
            {
                const size_t cellCol = col * SITHSKYCLOUDMASK_SIZE / width;
                aSums[cellCol][0] += STD_GETRED(aRow[col]);
                aSums[cellCol][1] += STD_GETGREEN(aRow[col]);
                aSums[cellCol][2] += STD_GETBLUE(aRow[col]);
                ++aCounts[cellCol];
            }
        }

        for ( size_t cellCol = 0; cellCol < SITHSKYCLOUDMASK_SIZE; ++cellCol )
        {
            const float scale = 1.0f / (255.0f * (float)aCounts[cellCol]);
            pOut->aCover[cellRow][cellCol] = sithSkyCloudMask_GetCover((float)aSums[cellCol][0] * scale,
                (float)aSums[cellCol][1] * scale, (float)aSums[cellCol][2] * scale);
        }
    }

    stdDisplay_VBufferUnlock(pBuffer);
    STDFREE(aRow);
    return true;
}

float J3DAPI sithSkyCloudMask_Sample(const SithSkyCloudMask* pMask, float tu, float tv)
{
    // Cell centres are half a cell in; the size is a power of two, so the mask wraps with an and.
    const float x      = (tu - floorf(tu)) * (float)SITHSKYCLOUDMASK_SIZE - 0.5f;
    const float y      = (tv - floorf(tv)) * (float)SITHSKYCLOUDMASK_SIZE - 0.5f;
    const float floorX = floorf(x);
    const float floorY = floorf(y);
    const float fracX  = x - floorX;
    const float fracY  = y - floorY;
    const size_t mask  = SITHSKYCLOUDMASK_SIZE - 1u;
    const size_t col0  = (size_t)((int)floorX + (int)SITHSKYCLOUDMASK_SIZE) & mask;
    const size_t row0  = (size_t)((int)floorY + (int)SITHSKYCLOUDMASK_SIZE) & mask;
    const size_t col1  = (col0 + 1u) & mask;
    const size_t row1  = (row0 + 1u) & mask;

    const float top    = pMask->aCover[row0][col0] + (pMask->aCover[row0][col1] - pMask->aCover[row0][col0]) * fracX;
    const float bottom = pMask->aCover[row1][col0] + (pMask->aCover[row1][col1] - pMask->aCover[row1][col0]) * fracX;
    return top + (bottom - top) * fracY;
}
