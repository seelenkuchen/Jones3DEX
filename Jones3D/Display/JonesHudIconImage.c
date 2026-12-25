// Added: CPU-only helpers that cut and resize the flat item icon images.
#include "JonesHudIconImage.h"

#include <std/General/stdMemory.h>

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static void JonesHudIconImage_Clear(JonesHudIconImage* pImage)
{
    if ( pImage )
    {
        pImage->width   = 0;
        pImage->height  = 0;
        pImage->pPixels = NULL;
    }
}

void JonesHudIconImage_Free(JonesHudIconImage* pImage)
{
    if ( !pImage )
    {
        return;
    }

    if ( pImage->pPixels )
    {
        STDFREE(pImage->pPixels);
    }
    JonesHudIconImage_Clear(pImage);
}

static bool JonesHudIconImage_Allocate(uint32_t width, uint32_t height, JonesHudIconImage* pOut)
{
    if ( !pOut || width == 0 || height == 0 )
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

    pOut->width   = width;
    pOut->height  = height;
    pOut->pPixels = pPixels;
    return true;
}

bool JonesHudIconImage_Crop(const JonesHudIconImage* pSheet,
    uint32_t cellX, uint32_t cellY, uint32_t cellWidth, uint32_t cellHeight,
    JonesHudIconImage* pOutCrop)
{
    if ( !pOutCrop )
    {
        return false;
    }
    JonesHudIconImage_Clear(pOutCrop);

    if ( !pSheet || !pSheet->pPixels || pSheet->width == 0 || pSheet->height == 0
        || cellWidth == 0 || cellHeight == 0 )
    {
        return false;
    }

    if ( (uint64_t)pSheet->width * (uint64_t)pSheet->height > (uint64_t)SIZE_MAX / 4u )
    {
        return false;
    }

    if ( cellX >= pSheet->width || cellY >= pSheet->height
        || cellWidth > pSheet->width - cellX || cellHeight > pSheet->height - cellY )
    {
        return false;
    }

    uint32_t minX = cellWidth;
    uint32_t minY = cellHeight;
    uint32_t maxX = 0;
    uint32_t maxY = 0;
    bool bFound   = false;

    for ( uint32_t y = 0; y < cellHeight; ++y )
    {
        const uint8_t* pRow = pSheet->pPixels + ((size_t)(cellY + y) * pSheet->width + cellX) * 4u;
        for ( uint32_t x = 0; x < cellWidth; ++x )
        {
            if ( pRow[x * 4u + 3u] > 8u )
            {
                if ( !bFound )
                {
                    minX = maxX = x;
                    minY = maxY = y;
                    bFound = true;
                }
                else
                {
                    if ( x < minX )
                    {
                        minX = x;
                    }
                    if ( x > maxX )
                    {
                        maxX = x;
                    }
                    if ( y < minY )
                    {
                        minY = y;
                    }
                    if ( y > maxY )
                    {
                        maxY = y;
                    }
                }
            }
        }
    }

    if ( !bFound )
    {
        return false;
    }

    const uint32_t cropWidth  = maxX - minX + 1u;
    const uint32_t cropHeight = maxY - minY + 1u;
    if ( !JonesHudIconImage_Allocate(cropWidth, cropHeight, pOutCrop) )
    {
        return false;
    }

    for ( uint32_t y = 0; y < cropHeight; ++y )
    {
        const uint8_t* pSrc = pSheet->pPixels
            + ((size_t)(cellY + minY + y) * pSheet->width + (cellX + minX)) * 4u;
        uint8_t* pDst = pOutCrop->pPixels + (size_t)y * cropWidth * 4u;
        memcpy(pDst, pSrc, (size_t)cropWidth * 4u);
    }

    return true;
}

static uint8_t JonesHudIconImage_ClampByte(float value)
{
    if ( !(value > 0.0f) )
    {
        return 0;
    }
    if ( value >= 255.0f )
    {
        return 255;
    }
    return (uint8_t)(value + 0.5f);
}

// Averages the premultiplied RGBA8 source over the destination pixel's source box.
static void JonesHudIconImage_AreaSample(const JonesHudIconImage* pSrc, uint32_t dstX, uint32_t dstY,
    uint32_t dstWidth, uint32_t dstHeight, float aOut[4])
{
    const double srcX0 = (double)dstX * pSrc->width / dstWidth;
    const double srcX1 = (double)(dstX + 1u) * pSrc->width / dstWidth;
    const double srcY0 = (double)dstY * pSrc->height / dstHeight;
    const double srcY1 = (double)(dstY + 1u) * pSrc->height / dstHeight;
    const double area  = (srcX1 - srcX0) * (srcY1 - srcY0);

    double aSum[4] = { 0.0, 0.0, 0.0, 0.0 };
    const int x0 = (int)floor(srcX0);
    const int x1 = (int)ceil(srcX1);
    const int y0 = (int)floor(srcY0);
    const int y1 = (int)ceil(srcY1);
    for ( int sy = y0; sy < y1; ++sy )
    {
        if ( sy < 0 || sy >= (int)pSrc->height )
        {
            continue;
        }
        const double overlapY = fmin((double)(sy + 1), srcY1) - fmax((double)sy, srcY0);
        if ( overlapY <= 0.0 )
        {
            continue;
        }
        for ( int sx = x0; sx < x1; ++sx )
        {
            if ( sx < 0 || sx >= (int)pSrc->width )
            {
                continue;
            }
            const double overlapX = fmin((double)(sx + 1), srcX1) - fmax((double)sx, srcX0);
            if ( overlapX <= 0.0 )
            {
                continue;
            }
            const double weight = overlapX * overlapY;
            const uint8_t* pPixel = pSrc->pPixels + ((size_t)sy * pSrc->width + (size_t)sx) * 4u;
            for ( size_t channel = 0; channel < 4u; ++channel )
            {
                aSum[channel] += pPixel[channel] * weight;
            }
        }
    }

    for ( size_t channel = 0; channel < 4u; ++channel )
    {
        aOut[channel] = (float)(aSum[channel] / area);
    }
}

// Bilinearly samples the premultiplied RGBA8 source at the destination pixel's centre.
static void JonesHudIconImage_BilinearSample(const JonesHudIconImage* pSrc, uint32_t dstX, uint32_t dstY,
    uint32_t dstWidth, uint32_t dstHeight, float aOut[4])
{
    double u = ((double)dstX + 0.5) * pSrc->width / dstWidth - 0.5;
    double v = ((double)dstY + 0.5) * pSrc->height / dstHeight - 0.5;
    if ( u < 0.0 )
    {
        u = 0.0;
    }
    if ( v < 0.0 )
    {
        v = 0.0;
    }
    if ( u > (double)(pSrc->width - 1u) )
    {
        u = (double)(pSrc->width - 1u);
    }
    if ( v > (double)(pSrc->height - 1u) )
    {
        v = (double)(pSrc->height - 1u);
    }

    const uint32_t x0 = (uint32_t)floor(u);
    const uint32_t y0 = (uint32_t)floor(v);
    const uint32_t x1 = x0 + 1u < pSrc->width ? x0 + 1u : x0;
    const uint32_t y1 = y0 + 1u < pSrc->height ? y0 + 1u : y0;
    const float tx = (float)(u - x0);
    const float ty = (float)(v - y0);

    const uint8_t* p00 = pSrc->pPixels + ((size_t)y0 * pSrc->width + x0) * 4u;
    const uint8_t* p10 = pSrc->pPixels + ((size_t)y0 * pSrc->width + x1) * 4u;
    const uint8_t* p01 = pSrc->pPixels + ((size_t)y1 * pSrc->width + x0) * 4u;
    const uint8_t* p11 = pSrc->pPixels + ((size_t)y1 * pSrc->width + x1) * 4u;
    for ( size_t channel = 0; channel < 4u; ++channel )
    {
        const float top    = p00[channel] + (p10[channel] - p00[channel]) * tx;
        const float bottom = p01[channel] + (p11[channel] - p01[channel]) * tx;
        aOut[channel] = top + (bottom - top) * ty;
    }
}

static void JonesHudIconImage_StraightRgba(const float aPremul[4], uint8_t aOut[4])
{
    const uint8_t alpha = JonesHudIconImage_ClampByte(aPremul[3]);
    if ( alpha == 0u || aPremul[3] <= 0.0f )
    {
        aOut[0] = aOut[1] = aOut[2] = aOut[3] = 0u;
        return;
    }

    aOut[3] = alpha;
    for ( size_t channel = 0; channel < 3u; ++channel )
    {
        const float straight = aPremul[channel] * 255.0f / aPremul[3];
        aOut[channel] = JonesHudIconImage_ClampByte(straight);
    }
}

bool JonesHudIconImage_Make(const JonesHudIconImage* pSrc, JonesHudIconStyle style,
    uint32_t size, JonesHudIconImage* pOutRgba)
{
    if ( !pOutRgba )
    {
        return false;
    }
    JonesHudIconImage_Clear(pOutRgba);

    if ( !pSrc || !pSrc->pPixels || pSrc->width == 0 || pSrc->height == 0 || size == 0
        || (style != JONESHUDICON_SHADED && style != JONESHUDICON_SILHOUETTE) )
    {
        return false;
    }

    if ( (uint64_t)pSrc->width * (uint64_t)pSrc->height > (uint64_t)SIZE_MAX / 4u )
    {
        return false;
    }

    if ( !JonesHudIconImage_Allocate(size, size, pOutRgba) )
    {
        return false;
    }

    if ( style == JONESHUDICON_SILHOUETTE )
    {
        for ( uint64_t i = 0; i < (uint64_t)size * size; ++i )
        {
            uint8_t* pPixel = pOutRgba->pPixels + (size_t)i * 4u;
            pPixel[0] = 242u;
            pPixel[1] = 234u;
            pPixel[2] = 215u;
            pPixel[3] = 0u;
        }
    }
    else
    {
        memset(pOutRgba->pPixels, 0, (size_t)size * size * 4u);
    }

    if ( size <= 2u )
    {
        return true;
    }

    const uint32_t inner = size - 2u;
    double scale = (double)inner / (double)pSrc->width;
    if ( (double)inner / (double)pSrc->height < scale )
    {
        scale = (double)inner / (double)pSrc->height;
    }

    uint32_t dstWidth  = (uint32_t)lround((double)pSrc->width * scale);
    uint32_t dstHeight = (uint32_t)lround((double)pSrc->height * scale);
    if ( dstWidth < 1u )
    {
        dstWidth = 1u;
    }
    if ( dstHeight < 1u )
    {
        dstHeight = 1u;
    }
    if ( dstWidth > inner )
    {
        dstWidth = inner;
    }
    if ( dstHeight > inner )
    {
        dstHeight = inner;
    }

    const uint32_t offsetX = (size - dstWidth) / 2u;
    const uint32_t offsetY = (size - dstHeight) / 2u;

    double sumAlpha   = 0.0;
    double sumLuma    = 0.0;
    const bool bArea  = dstWidth < pSrc->width || dstHeight < pSrc->height;
    for ( uint32_t y = 0; y < dstHeight; ++y )
    {
        for ( uint32_t x = 0; x < dstWidth; ++x )
        {
            float aPremul[4];
            if ( bArea )
            {
                JonesHudIconImage_AreaSample(pSrc, x, y, dstWidth, dstHeight, aPremul);
            }
            else
            {
                JonesHudIconImage_BilinearSample(pSrc, x, y, dstWidth, dstHeight, aPremul);
            }

            uint8_t* pPixel = pOutRgba->pPixels
                + ((size_t)(offsetY + y) * size + (offsetX + x)) * 4u;
            if ( style == JONESHUDICON_SILHOUETTE )
            {
                pPixel[3] = JonesHudIconImage_ClampByte(aPremul[3]);
            }
            else
            {
                uint8_t aStraight[4];
                JonesHudIconImage_StraightRgba(aPremul, aStraight);
                memcpy(pPixel, aStraight, 4u);
                if ( aStraight[3] > 0u )
                {
                    const double alpha = aStraight[3] / 255.0;
                    const double luma  = (0.299 * aStraight[0] + 0.587 * aStraight[1]
                        + 0.114 * aStraight[2]) / 255.0;
                    sumAlpha += alpha;
                    sumLuma  += alpha * luma;
                }
            }
        }
    }

    if ( style == JONESHUDICON_SHADED && sumAlpha > 0.0 )
    {
        const double mean = sumLuma / sumAlpha;
        if ( mean < 0.30 )
        {
            double factor = 2.2;
            if ( mean > 0.0 )
            {
                factor = 0.30 / mean;
                if ( factor > 2.2 )
                {
                    factor = 2.2;
                }
            }

            for ( uint64_t i = 0; i < (uint64_t)size * size; ++i )
            {
                uint8_t* pPixel = pOutRgba->pPixels + (size_t)i * 4u;
                if ( pPixel[3] == 0u )
                {
                    pPixel[0] = pPixel[1] = pPixel[2] = 0u;
                    continue;
                }
                for ( size_t channel = 0; channel < 3u; ++channel )
                {
                    pPixel[channel] = JonesHudIconImage_ClampByte((float)(pPixel[channel] * factor));
                }
            }
        }
    }

    return true;
}
