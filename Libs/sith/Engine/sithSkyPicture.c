// Added: the picture of a night sky and its copy without painted stars; see sithSkyPicture.h.
#include "sithSkyPicture.h"

#include <std/General/stdColor.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdMemory.h>
#include <std/General/stdUtil.h>

// A painted star is 1 to 3 texels wide, so it never fills half of the window and the median is the sky's.
#define SITHSKYPICTURE_WINDOWRADIUS 3u
#define SITHSKYPICTURE_WINDOWAREA   49u

// How much brighter than the median a texel must be, of 255. The dither of an RGB565 picture reaches 5.
#define SITHSKYPICTURE_STARLUMA     10u

#define SITHSKYPICTURE_FILTERRADIUS 4u
static const uint32_t sithSkyPicture_aFilter[2u * SITHSKYPICTURE_FILTERRADIUS + 1u] = { 1, 8, 28, 56, 70, 56, 28, 8, 1 }; // sum 256

tVBuffer* J3DAPI sithSkyPicture_GetBuffer(const rdMaterial* pMaterial)
{
    if ( !pMaterial || pMaterial->numCels == 0 || !pMaterial->aTextures
        || pMaterial->aTextures[0].numMipLevels == 0 || !pMaterial->aTextures[0].apMipmaps )
    {
        return NULL;
    }

    tVBuffer* pBuffer = pMaterial->aTextures[0].apMipmaps[0];
    if ( !pBuffer || !pBuffer->pPixels )
    {
        return NULL;
    }

    const tRasterInfo* pInfo = &pBuffer->rasterInfo;
    const ColorInfo* pColor  = &pInfo->colorInfo;
    const bool bReadable = pInfo->width >= SITHSKYPICTURE_MINSIZE && pInfo->width <= SITHSKYPICTURE_MAXSIZE
        && pInfo->height >= SITHSKYPICTURE_MINSIZE && pInfo->height <= SITHSKYPICTURE_MAXSIZE
        && (pColor->colorMode == STDCOLOR_RGB || pColor->colorMode == STDCOLOR_RGBA)
        && (pColor->bpp == 16u || pColor->bpp == 24u || pColor->bpp == 32u)
        && pInfo->rowSize >= (size_t)pInfo->width * (pColor->bpp / 8u);
    return bReadable ? pBuffer : NULL;
}

void J3DAPI sithSkyPicture_ReadRow(const tVBuffer* pBuffer, size_t row, uint32_t* aOut)
{
    stdColor_ColorConvertOneRow((uint8_t*)aOut, &stdColor_cfARGB8888,
        &pBuffer->pPixels[row * pBuffer->rasterInfo.rowSize], &pBuffer->rasterInfo.colorInfo,
        (int)pBuffer->rasterInfo.width, 0, NULL);
}

static uint8_t sithSkyPicture_GetLuma(uint32_t texel)
{
    return (uint8_t)((54u * STD_GETRED(texel) + 183u * STD_GETGREEN(texel) + 19u * STD_GETBLUE(texel)) >> 8);
}

// The mean of the texels in the window around (row, col) that are no brighter than limit.
static uint32_t sithSkyPicture_GetMean(const uint32_t* aPixels, const uint8_t* aLuma, size_t width, size_t height, size_t row, size_t col, uint32_t limit)
{
    uint32_t aSums[3] = { 0 };
    uint32_t count    = 0;
    for ( size_t i = 0; i <= 2u * SITHSKYPICTURE_WINDOWRADIUS; ++i )
    {
        const size_t line = (row + height + i - SITHSKYPICTURE_WINDOWRADIUS) % height * width;
        for ( size_t j = 0; j <= 2u * SITHSKYPICTURE_WINDOWRADIUS; ++j )
        {
            const size_t texel = line + (col + width + j - SITHSKYPICTURE_WINDOWRADIUS) % width;
            if ( aLuma[texel] <= limit )
            {
                aSums[0] += STD_GETRED(aPixels[texel]);
                aSums[1] += STD_GETGREEN(aPixels[texel]);
                aSums[2] += STD_GETBLUE(aPixels[texel]);
                ++count;
            }
        }
    }

    // Never 0: at least half of the window is no brighter than its median.
    const uint32_t half = count / 2u;
    return STD_COLOR_ARGB(255u, (aSums[0] + half) / count, (aSums[1] + half) / count, (aSums[2] + half) / count);
}

// Writes aPixels without its stars to aOut. The median comes from a histogram that slides along the row.
static void sithSkyPicture_RemoveStars(const uint32_t* aPixels, const uint8_t* aLuma, size_t width, size_t height, uint32_t* aOut)
{
    const size_t radius = SITHSKYPICTURE_WINDOWRADIUS;
    for ( size_t row = 0; row < height; ++row )
    {
        const uint8_t* apLines[2u * SITHSKYPICTURE_WINDOWRADIUS + 1u];
        uint8_t aHistogram[256] = { 0 };
        for ( size_t i = 0; i < STD_ARRAYLEN(apLines); ++i )
        {
            apLines[i] = &aLuma[(row + height + i - radius) % height * width];
            for ( size_t j = 0; j < 2u * radius + 1u; ++j )
            {
                ++aHistogram[apLines[i][(width + j - radius) % width]];
            }
        }

        // numBelow: the texels of the window darker than median
        size_t median   = 0;
        size_t numBelow = 0;
        for ( size_t col = 0; col < width; ++col )
        {
            while ( numBelow > SITHSKYPICTURE_WINDOWAREA / 2u )
            {
                --median;
                numBelow -= aHistogram[median];
            }
            while ( numBelow + aHistogram[median] <= SITHSKYPICTURE_WINDOWAREA / 2u )
            {
                numBelow += aHistogram[median];
                ++median;
            }

            const size_t texel   = row * width + col;
            const uint32_t limit = (uint32_t)median + SITHSKYPICTURE_STARLUMA;
            aOut[texel] = aLuma[texel] > limit
                ? sithSkyPicture_GetMean(aPixels, aLuma, width, height, row, col, limit)
                : aPixels[texel];

            const size_t oldCol = (col + width - radius) % width;
            const size_t newCol = (col + radius + 1u) % width;
            for ( size_t i = 0; i < STD_ARRAYLEN(apLines); ++i )
            {
                const uint8_t oldLuma = apLines[i][oldCol];
                const uint8_t newLuma = apLines[i][newCol];
                --aHistogram[oldLuma];
                ++aHistogram[newLuma];
                numBelow -= oldLuma < median ? 1u : 0u;
                numBelow += newLuma < median ? 1u : 0u;
            }
        }
    }
}

// The binomial filter along the rows of aPixels, times 256, three values a texel.
static void sithSkyPicture_FilterRows(const uint32_t* aPixels, size_t width, size_t height, uint16_t* aOut)
{
    for ( size_t row = 0; row < height; ++row )
    {
        const uint32_t* pRow = &aPixels[row * width];
        for ( size_t col = 0; col < width; ++col )
        {
            uint32_t aSums[3] = { 0 };
            for ( size_t i = 0; i < STD_ARRAYLEN(sithSkyPicture_aFilter); ++i )
            {
                const uint32_t color = pRow[(col + width + i - SITHSKYPICTURE_FILTERRADIUS) % width];
                aSums[0] += sithSkyPicture_aFilter[i] * STD_GETRED(color);
                aSums[1] += sithSkyPicture_aFilter[i] * STD_GETGREEN(color);
                aSums[2] += sithSkyPicture_aFilter[i] * STD_GETBLUE(color);
            }

            uint16_t* pOut = &aOut[3u * (row * width + col)];
            pOut[0] = (uint16_t)aSums[0];
            pOut[1] = (uint16_t)aSums[1];
            pOut[2] = (uint16_t)aSums[2];
        }
    }
}

// The same filter along the columns; aRows is what sithSkyPicture_FilterRows wrote.
static void sithSkyPicture_FilterColumns(const uint16_t* aRows, size_t width, size_t height, uint32_t* aOut)
{
    for ( size_t row = 0; row < height; ++row )
    {
        const uint16_t* apLines[STD_ARRAYLEN(sithSkyPicture_aFilter)];
        for ( size_t i = 0; i < STD_ARRAYLEN(apLines); ++i )
        {
            apLines[i] = &aRows[3u * width * ((row + height + i - SITHSKYPICTURE_FILTERRADIUS) % height)];
        }

        for ( size_t col = 0; col < width; ++col )
        {
            uint32_t aSums[3] = { 0x8000u, 0x8000u, 0x8000u }; // rounds
            for ( size_t i = 0; i < STD_ARRAYLEN(apLines); ++i )
            {
                aSums[0] += sithSkyPicture_aFilter[i] * apLines[i][3u * col];
                aSums[1] += sithSkyPicture_aFilter[i] * apLines[i][3u * col + 1u];
                aSums[2] += sithSkyPicture_aFilter[i] * apLines[i][3u * col + 2u];
            }
            aOut[row * width + col] = STD_COLOR_ARGB(255u, aSums[0] >> 16, aSums[1] >> 16, aSums[2] >> 16);
        }
    }
}

bool J3DAPI sithSkyPicture_CleanPixels(uint32_t* aPixels, size_t width, size_t height)
{
    if ( !aPixels || width < SITHSKYPICTURE_MINSIZE || width > SITHSKYPICTURE_MAXCLEANSIZE
        || height < SITHSKYPICTURE_MINSIZE || height > SITHSKYPICTURE_MAXCLEANSIZE )
    {
        return false;
    }

    const size_t numTexels = width * height;
    uint8_t* aLuma      = (uint8_t*)STDMALLOC(numTexels);
    uint32_t* aStarless = (uint32_t*)STDMALLOC(numTexels * sizeof(uint32_t));
    uint16_t* aRows     = (uint16_t*)STDMALLOC(numTexels * 3u * sizeof(uint16_t));
    const bool bMemory  = aLuma && aStarless && aRows;
    if ( bMemory )
    {
        for ( size_t i = 0; i < numTexels; ++i )
        {
            aLuma[i] = sithSkyPicture_GetLuma(aPixels[i]);
        }
        sithSkyPicture_RemoveStars(aPixels, aLuma, width, height, aStarless);
        sithSkyPicture_FilterRows(aStarless, width, height, aRows);
        sithSkyPicture_FilterColumns(aRows, width, height, aPixels);
    }

    if ( aRows )
    {
        STDFREE(aRows);
    }
    if ( aStarless )
    {
        STDFREE(aStarless);
    }
    if ( aLuma )
    {
        STDFREE(aLuma);
    }
    return bMemory;
}

tVBuffer* J3DAPI sithSkyPicture_NewCleanBuffer(const rdMaterial* pMaterial)
{
    tVBuffer* pSource = sithSkyPicture_GetBuffer(pMaterial);
    if ( !pSource || pMaterial->numCels != 1u || pSource->rasterInfo.colorInfo.colorMode != STDCOLOR_RGB
        || pSource->rasterInfo.width > SITHSKYPICTURE_MAXCLEANSIZE || pSource->rasterInfo.height > SITHSKYPICTURE_MAXCLEANSIZE )
    {
        return NULL;
    }

    const size_t width  = pSource->rasterInfo.width;
    const size_t height = pSource->rasterInfo.height;
    uint32_t* aPixels   = (uint32_t*)STDMALLOC(width * height * sizeof(uint32_t));
    if ( !aPixels )
    {
        return NULL;
    }

    bool bClean = false;
    if ( stdDisplay_VBufferLockReadOnly(pSource) )
    {
        for ( size_t row = 0; row < height; ++row )
        {
            sithSkyPicture_ReadRow(pSource, row, &aPixels[row * width]);
        }
        stdDisplay_VBufferUnlock(pSource);
        bClean = sithSkyPicture_CleanPixels(aPixels, width, height);
    }

    tVBuffer* pClean = NULL;
    if ( bClean )
    {
        tRasterInfo rasterInfo = { 0 };
        rasterInfo.width     = pSource->rasterInfo.width;
        rasterInfo.height    = pSource->rasterInfo.height;
        rasterInfo.colorInfo = stdColor_cfRGB8888;
        pClean = stdDisplay_VBufferNew(&rasterInfo, /*bUseVSurface=*/0, /*bUseVideoMemory=*/0);
    }

    if ( pClean )
    {
        stdDisplay_VBufferLock(pClean);
        for ( size_t row = 0; row < height; ++row )
        {
            memcpy(&pClean->pPixels[row * pClean->rasterInfo.rowSize], &aPixels[row * width], width * sizeof(uint32_t));
        }
        stdDisplay_VBufferUnlock(pClean);
    }

    STDFREE(aPixels);
    return pClean;
}
