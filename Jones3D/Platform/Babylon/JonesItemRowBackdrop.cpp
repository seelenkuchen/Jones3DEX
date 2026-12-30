// Added: the paused frame behind the new inventory row; see JonesItemRowBackdrop.h. The game
// is paused when the row opens, so the frame is read once, reduced and blurred once on the CPU
// and kept as a small RGBA8 picture. The widget uploads it and draws it stretched over the
// canvas; a failed read leaves no picture and the widget only darkens.
#include <Jones3D/Display/JonesItemRowBackdrop.h>

#include <std/General/std.h>
#include <std/General/stdColor.h>
#include <std/General/stdDisplay.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace
{
    constexpr std::uint32_t kMaxWidth = 96u;

    std::vector<std::uint8_t> g_pixels;
    std::uint32_t g_width  = 0u;
    std::uint32_t g_height = 0u;

#ifdef J3D_TEST
    std::vector<std::uint8_t> g_testPixels;
    std::uint32_t g_testWidth  = 0u;
    std::uint32_t g_testHeight = 0u;
#endif

    std::uint32_t g_madeCount     = 0u;
    std::uint32_t g_releasedCount = 0u;

    std::uint8_t AverageChannel(std::uint64_t sum, std::uint64_t count)
    {
        if ( count == 0u )
        {
            return 0u;
        }
        return static_cast<std::uint8_t>((sum + count / 2u) / count);
    }

    // Box-reduces RGBA8 source to dstWidth x dstHeight, then runs two 3x3 box passes.
    std::vector<std::uint8_t> ReduceAndBlur(const std::uint8_t* pSrc, std::uint32_t srcWidth,
        std::uint32_t srcHeight, std::uint32_t dstWidth, std::uint32_t dstHeight)
    {
        std::vector<std::uint8_t> reduced(static_cast<std::size_t>(dstWidth) * dstHeight * 4u);
        for ( std::uint32_t dy = 0; dy < dstHeight; ++dy )
        {
            const std::uint32_t y0 = static_cast<std::uint32_t>(
                (static_cast<std::uint64_t>(dy) * srcHeight) / dstHeight);
            std::uint32_t y1 = static_cast<std::uint32_t>(
                (static_cast<std::uint64_t>(dy + 1) * srcHeight) / dstHeight);
            if ( y1 <= y0 )
            {
                y1 = y0 + 1u;
            }
            if ( y1 > srcHeight )
            {
                y1 = srcHeight;
            }

            for ( std::uint32_t dx = 0; dx < dstWidth; ++dx )
            {
                const std::uint32_t x0 = static_cast<std::uint32_t>(
                    (static_cast<std::uint64_t>(dx) * srcWidth) / dstWidth);
                std::uint32_t x1 = static_cast<std::uint32_t>(
                    (static_cast<std::uint64_t>(dx + 1) * srcWidth) / dstWidth);
                if ( x1 <= x0 )
                {
                    x1 = x0 + 1u;
                }
                if ( x1 > srcWidth )
                {
                    x1 = srcWidth;
                }

                std::uint64_t sumRed = 0u;
                std::uint64_t sumGreen = 0u;
                std::uint64_t sumBlue = 0u;
                std::uint64_t count = 0u;
                for ( std::uint32_t y = y0; y < y1; ++y )
                {
                    for ( std::uint32_t x = x0; x < x1; ++x )
                    {
                        const std::uint8_t* pPixel =
                            &pSrc[(static_cast<std::size_t>(y) * srcWidth + x) * 4u];
                        sumRed   += pPixel[0];
                        sumGreen += pPixel[1];
                        sumBlue  += pPixel[2];
                        ++count;
                    }
                }

                std::uint8_t* pDest =
                    &reduced[(static_cast<std::size_t>(dy) * dstWidth + dx) * 4u];
                pDest[0] = AverageChannel(sumRed, count);
                pDest[1] = AverageChannel(sumGreen, count);
                pDest[2] = AverageChannel(sumBlue, count);
                pDest[3] = 255u;
            }
        }

        std::vector<std::uint8_t> a = reduced;
        std::vector<std::uint8_t> b(a.size());
        for ( int pass = 0; pass < 2; ++pass )
        {
            for ( std::uint32_t y = 0; y < dstHeight; ++y )
            {
                for ( std::uint32_t x = 0; x < dstWidth; ++x )
                {
                    std::uint32_t sum[3] = { 0u, 0u, 0u };
                    std::uint32_t count = 0u;
                    for ( int oy = -1; oy <= 1; ++oy )
                    {
                        for ( int ox = -1; ox <= 1; ++ox )
                        {
                            const std::uint32_t sx = static_cast<std::uint32_t>(
                                std::clamp(static_cast<int>(x) + ox, 0,
                                    static_cast<int>(dstWidth) - 1));
                            const std::uint32_t sy = static_cast<std::uint32_t>(
                                std::clamp(static_cast<int>(y) + oy, 0,
                                    static_cast<int>(dstHeight) - 1));
                            const std::uint8_t* pPixel =
                                &a[(static_cast<std::size_t>(sy) * dstWidth + sx) * 4u];
                            sum[0] += pPixel[0];
                            sum[1] += pPixel[1];
                            sum[2] += pPixel[2];
                            ++count;
                        }
                    }

                    std::uint8_t* pDest =
                        &b[(static_cast<std::size_t>(y) * dstWidth + x) * 4u];
                    pDest[0] = AverageChannel(sum[0], count);
                    pDest[1] = AverageChannel(sum[1], count);
                    pDest[2] = AverageChannel(sum[2], count);
                    pDest[3] = 255u;
                }
            }
            a.swap(b);
        }
        return a;
    }

    bool CaptureFromRgba(const std::uint8_t* pRgba, std::uint32_t width,
        std::uint32_t height)
    {
        if ( !pRgba || width == 0u || height == 0u )
        {
            return false;
        }

        const std::uint32_t dstWidth = std::min(width, kMaxWidth);
        std::uint32_t dstHeight = static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(height) * dstWidth + width / 2u) / width);
        if ( dstHeight == 0u )
        {
            dstHeight = 1u;
        }

        g_pixels = ReduceAndBlur(pRgba, width, height, dstWidth, dstHeight);
        g_width  = dstWidth;
        g_height = dstHeight;
        ++g_madeCount;
        return true;
    }

    bool ReadBackBufferRgba(std::vector<std::uint8_t>* pOut, std::uint32_t* pWidth,
        std::uint32_t* pHeight)
    {
        void* pLocked = nullptr;
        std::uint32_t width  = 0u;
        std::uint32_t height = 0u;
        std::int32_t pitch   = 0;
        if ( stdDisplay_LockBackBufferReadOnly(&pLocked, &width, &height, &pitch) != 0
            || !pLocked || width == 0u || height == 0u )
        {
            if ( pLocked )
            {
                stdDisplay_UnlockBackBuffer();
            }
            return false;
        }

        const ColorInfo& sColor = stdDisplay_g_backBuffer.rasterInfo.colorInfo;
        if ( sColor.bpp != 16u && sColor.bpp != 24u && sColor.bpp != 32u )
        {
            stdDisplay_UnlockBackBuffer();
            return false;
        }

        const std::size_t srcRowBytes =
            static_cast<std::size_t>(width) * (sColor.bpp / 8u);
        const bool bPitchNegative = pitch < 0;
        const std::int64_t absPitch = bPitchNegative ? -static_cast<std::int64_t>(pitch)
            : static_cast<std::int64_t>(pitch);
        if ( absPitch < static_cast<std::int64_t>(srcRowBytes) )
        {
            stdDisplay_UnlockBackBuffer();
            return false;
        }

        const std::size_t rowBytes = static_cast<std::size_t>(width) * 4u;
        pOut->assign(rowBytes * height, 0u);
        const std::uint8_t* pSrc = static_cast<const std::uint8_t*>(pLocked);
        for ( std::uint32_t y = 0; y < height; ++y )
        {
            const std::uint8_t* pRow = pSrc
                + (bPitchNegative ? static_cast<std::int64_t>(height - 1u - y) : y) * absPitch;
            std::uint8_t* pDestRow = &(*pOut)[static_cast<std::size_t>(y) * rowBytes];
            stdColor_ColorConvertOneRow(pDestRow, &stdColor_cfABGR8888, pRow, &sColor,
                static_cast<int>(width), 0, nullptr);
            for ( std::uint32_t x = 0; x < width; ++x )
            {
                pDestRow[x * 4u + 3u] = 255u;
            }
        }

        stdDisplay_UnlockBackBuffer();
        *pWidth  = width;
        *pHeight = height;
        return true;
    }
}

extern "C" void JonesItemRowBackdrop_CaptureRequest(void)
{
    if ( !g_pixels.empty() )
    {
        JonesItemRowBackdrop_Release();
    }

#ifdef J3D_TEST
    if ( !g_testPixels.empty() && g_testWidth > 0u && g_testHeight > 0u )
    {
        CaptureFromRgba(g_testPixels.data(), g_testWidth, g_testHeight);
        return;
    }
#endif

    std::vector<std::uint8_t> pixels;
    std::uint32_t width  = 0u;
    std::uint32_t height = 0u;
    if ( !ReadBackBufferRgba(&pixels, &width, &height) )
    {
        return;
    }
    CaptureFromRgba(pixels.data(), width, height);
}

extern "C" const uint8_t* JonesItemRowBackdrop_GetPixels(uint32_t* pWidth,
    uint32_t* pHeight)
{
    if ( pWidth )
    {
        *pWidth = g_pixels.empty() ? 0u : g_width;
    }
    if ( pHeight )
    {
        *pHeight = g_pixels.empty() ? 0u : g_height;
    }
    return g_pixels.empty() ? nullptr : g_pixels.data();
}

extern "C" void JonesItemRowBackdrop_Release(void)
{
    if ( !g_pixels.empty() )
    {
        ++g_releasedCount;
        std::vector<std::uint8_t>().swap(g_pixels);
    }
    g_width  = 0u;
    g_height = 0u;
}

#ifdef J3D_TEST
extern "C" void JonesItemRowBackdrop_SetTestPixelsForTest(const uint8_t* pRgba,
    std::uint32_t width, std::uint32_t height)
{
    if ( !pRgba || width == 0u || height == 0u )
    {
        g_testPixels.clear();
        g_testWidth  = 0u;
        g_testHeight = 0u;
        return;
    }
    g_testPixels.assign(pRgba,
        pRgba + static_cast<std::size_t>(width) * height * 4u);
    g_testWidth  = width;
    g_testHeight = height;
}

extern "C" std::uint32_t JonesItemRowBackdrop_GetMadeCountForTest(void)
{
    return g_madeCount;
}

extern "C" std::uint32_t JonesItemRowBackdrop_GetReleasedCountForTest(void)
{
    return g_releasedCount;
}

extern "C" void JonesItemRowBackdrop_ResetCountsForTest(void)
{
    g_madeCount     = 0u;
    g_releasedCount = 0u;
}
#endif
