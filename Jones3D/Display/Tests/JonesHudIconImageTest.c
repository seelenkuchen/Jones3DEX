// Added: the flat item icon CPU image helpers: crop, resize and styles. Pure CPU, no engine state.
#include <unity_fixture.h>

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <j3dcore/j3d.h>
#include <std/General/stdMemory.h>
#include <std/General/stdUtil.h>

#include <Jones3D/Display/JonesHudIconImage.h>

#include "stdGeneralTest.h"

// ---- Image tests ----

static void SetPixel(uint8_t* pPixels, uint32_t width, uint32_t x, uint32_t y,
    uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    uint8_t* p = pPixels + ((size_t)y * width + x) * 4u;
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
}

static void InitImage(JonesHudIconImage* pImage, uint32_t width, uint32_t height, uint8_t* pPixels)
{
    pImage->width   = width;
    pImage->height  = height;
    pImage->pPixels = pPixels;
}

TEST_GROUP(JonesHudIconImage);

TEST_SETUP(JonesHudIconImage)
{
    StdGeneralTest_Startup();
}

TEST_TEAR_DOWN(JonesHudIconImage)
{
    StdGeneralTest_Shutdown();
}

TEST(JonesHudIconImage, CropFindsOnePixel)
{
    uint8_t aPixels[4u * 4u * 4u];
    memset(aPixels, 0, sizeof(aPixels));
    SetPixel(aPixels, 4u, 2u, 1u, 10u, 20u, 30u, 255u);

    JonesHudIconImage sheet;
    InitImage(&sheet, 4u, 4u, aPixels);
    JonesHudIconImage crop;
    memset(&crop, 0x7F, sizeof(crop));
    TEST_ASSERT_TRUE(JonesHudIconImage_Crop(&sheet, 0u, 0u, 4u, 4u, &crop));
    TEST_ASSERT_EQUAL_UINT32(1u, crop.width);
    TEST_ASSERT_EQUAL_UINT32(1u, crop.height);
    TEST_ASSERT_NOT_NULL(crop.pPixels);
    TEST_ASSERT_EQUAL_UINT8(10u, crop.pPixels[0]);
    TEST_ASSERT_EQUAL_UINT8(20u, crop.pPixels[1]);
    TEST_ASSERT_EQUAL_UINT8(30u, crop.pPixels[2]);
    TEST_ASSERT_EQUAL_UINT8(255u, crop.pPixels[3]);
    JonesHudIconImage_Free(&crop);
}

TEST(JonesHudIconImage, CropFindsTheCellCornersAndWholeCell)
{
    uint8_t aPixels[5u * 5u * 5u * 4u];
    memset(aPixels, 0, sizeof(aPixels));
    // A cell at (1, 1), 3 x 3, with pixels at its opposite corners.
    SetPixel(aPixels, 5u, 1u, 1u, 1u, 2u, 3u, 200u);
    SetPixel(aPixels, 5u, 3u, 3u, 4u, 5u, 6u, 250u);

    JonesHudIconImage sheet;
    InitImage(&sheet, 5u, 5u, aPixels);
    JonesHudIconImage crop;
    TEST_ASSERT_TRUE(JonesHudIconImage_Crop(&sheet, 1u, 1u, 3u, 3u, &crop));
    TEST_ASSERT_EQUAL_UINT32(3u, crop.width);
    TEST_ASSERT_EQUAL_UINT32(3u, crop.height);
    TEST_ASSERT_EQUAL_MEMORY(aPixels + ((size_t)1u * 5u + 1u) * 4u, crop.pPixels, 4u * 4u);
    TEST_ASSERT_EQUAL_MEMORY(aPixels + ((size_t)3u * 5u + 3u) * 4u, crop.pPixels + 8u * 4u, 4u);
    JonesHudIconImage_Free(&crop);

    // A nonzero border around the whole cell keeps every pixel.
    uint8_t aWhole[3u * 2u * 4u];
    for ( size_t i = 0; i < STD_ARRAYLEN(aWhole); ++i )
    {
        aWhole[i] = (uint8_t)(i + 1u);
    }
    for ( size_t i = 3u; i < STD_ARRAYLEN(aWhole); i += 4u )
    {
        aWhole[i] = 9u;
    }
    InitImage(&sheet, 3u, 2u, aWhole);
    TEST_ASSERT_TRUE(JonesHudIconImage_Crop(&sheet, 0u, 0u, 3u, 2u, &crop));
    TEST_ASSERT_EQUAL_UINT32(3u, crop.width);
    TEST_ASSERT_EQUAL_UINT32(2u, crop.height);
    TEST_ASSERT_EQUAL_MEMORY(aWhole, crop.pPixels, sizeof(aWhole));
    JonesHudIconImage_Free(&crop);
}

TEST(JonesHudIconImage, CropRejectsEmptyAndInvalidCells)
{
    uint8_t aPixels[2u * 2u * 4u];
    memset(aPixels, 0, sizeof(aPixels));
    for ( size_t i = 3u; i < sizeof(aPixels); i += 4u )
    {
        aPixels[i] = 8u; // the threshold is alpha > 8
    }

    JonesHudIconImage sheet;
    InitImage(&sheet, 2u, 2u, aPixels);
    JonesHudIconImage crop = { 1u, 1u, aPixels };
    TEST_ASSERT_FALSE(JonesHudIconImage_Crop(&sheet, 0u, 0u, 2u, 2u, &crop));
    TEST_ASSERT_EQUAL_UINT32(0u, crop.width);
    TEST_ASSERT_EQUAL_UINT32(0u, crop.height);
    TEST_ASSERT_NULL(crop.pPixels);

    TEST_ASSERT_FALSE(JonesHudIconImage_Crop(NULL, 0u, 0u, 2u, 2u, &crop));
    TEST_ASSERT_FALSE(JonesHudIconImage_Crop(&sheet, 0u, 0u, 2u, 2u, NULL));
    TEST_ASSERT_FALSE(JonesHudIconImage_Crop(&sheet, 0u, 0u, 0u, 2u, &crop));
    TEST_ASSERT_FALSE(JonesHudIconImage_Crop(&sheet, 1u, 1u, 2u, 2u, &crop));
    TEST_ASSERT_FALSE(JonesHudIconImage_Crop(&sheet, 0xFFFFFFFFu, 0u, 1u, 1u, &crop));
}

static uint8_t* InitMakeOutput(JonesHudIconImage* pOut)
{
    pOut->width   = 0xDEADBEEFu;
    pOut->height  = 0xDEADBEEFu;
    pOut->pPixels = (uint8_t*)(uintptr_t)1u;
    return pOut->pPixels;
}

TEST(JonesHudIconImage, MakeWideAndTallImagesStayAspectCorrectWithABorder)
{
    const uint8_t aWidePixels[4u * 4u] = {
        255u, 0u, 0u, 255u, // premultiplied red
        0u, 255u, 0u, 255u, // green
        0u, 0u, 255u, 255u, // blue
        255u, 255u, 255u, 255u,
    };
    JonesHudIconImage wide;
    InitImage(&wide, 4u, 1u, (uint8_t*)aWidePixels);
    JonesHudIconImage out;
    InitMakeOutput(&out);
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&wide, JONESHUDICON_SHADED, 6u, &out));
    TEST_ASSERT_EQUAL_UINT32(6u, out.width);
    TEST_ASSERT_EQUAL_UINT32(6u, out.height);
    for ( uint32_t y = 0; y < 6u; ++y )
    {
        for ( uint32_t x = 0; x < 6u; ++x )
        {
            const uint8_t* p = out.pPixels + ((size_t)y * 6u + x) * 4u;
            if ( y == 2u && x >= 1u && x <= 4u )
            {
                TEST_ASSERT_EQUAL_MEMORY(aWidePixels + (size_t)(x - 1u) * 4u, p, 4u);
            }
            else
            {
                TEST_ASSERT_EQUAL_UINT8(0u, p[0]);
                TEST_ASSERT_EQUAL_UINT8(0u, p[1]);
                TEST_ASSERT_EQUAL_UINT8(0u, p[2]);
                TEST_ASSERT_EQUAL_UINT8(0u, p[3]);
            }
        }
    }
    JonesHudIconImage_Free(&out);

    const uint8_t aTallPixels[4u * 4u] = {
        255u, 0u, 0u, 255u,
        0u, 255u, 0u, 255u,
        0u, 0u, 255u, 255u,
        255u, 255u, 255u, 255u,
    };
    JonesHudIconImage tall;
    InitImage(&tall, 1u, 4u, (uint8_t*)aTallPixels);
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&tall, JONESHUDICON_SHADED, 6u, &out));
    for ( uint32_t y = 0; y < 6u; ++y )
    {
        for ( uint32_t x = 0; x < 6u; ++x )
        {
            const uint8_t* p = out.pPixels + ((size_t)y * 6u + x) * 4u;
            if ( x == 2u && y >= 1u && y <= 4u )
            {
                TEST_ASSERT_EQUAL_MEMORY(aTallPixels + (size_t)(y - 1u) * 4u, p, 4u);
            }
            else
            {
                TEST_ASSERT_EQUAL_UINT8(0u, p[3]);
            }
        }
    }
    JonesHudIconImage_Free(&out);
}

TEST(JonesHudIconImage, MakeUnpremultipliesToStraightAlpha)
{
    const uint8_t aPixels[4] = { 128u, 64u, 32u, 128u };
    JonesHudIconImage src;
    InitImage(&src, 1u, 1u, (uint8_t*)aPixels);
    JonesHudIconImage out;
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 3u, &out));
    const uint8_t* p = out.pPixels + (1u * 3u + 1u) * 4u;
    TEST_ASSERT_EQUAL_UINT8(255u, p[0]);
    TEST_ASSERT_EQUAL_UINT8(128u, p[1]);
    TEST_ASSERT_EQUAL_UINT8(64u, p[2]);
    TEST_ASSERT_EQUAL_UINT8(128u, p[3]);
    TEST_ASSERT_EQUAL_UINT8(0u, out.pPixels[3]);
    JonesHudIconImage_Free(&out);
}

TEST(JonesHudIconImage, MakeShadedBrightensDarkMeanAndClampsTheBoost)
{
    const uint8_t aBright[4] = { 200u, 100u, 50u, 255u };
    JonesHudIconImage src;
    InitImage(&src, 1u, 1u, (uint8_t*)aBright);
    JonesHudIconImage out;
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 3u, &out));
    const uint8_t* p = out.pPixels + (1u * 3u + 1u) * 4u;
    TEST_ASSERT_EQUAL_UINT8(200u, p[0]);
    TEST_ASSERT_EQUAL_UINT8(100u, p[1]);
    TEST_ASSERT_EQUAL_UINT8(50u, p[2]);
    JonesHudIconImage_Free(&out);

    const uint8_t aDark[4] = { 60u, 60u, 60u, 255u };
    InitImage(&src, 1u, 1u, (uint8_t*)aDark);
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 3u, &out));
    p = out.pPixels + (1u * 3u + 1u) * 4u;
    TEST_ASSERT_EQUAL_UINT8(77u, p[0]);
    TEST_ASSERT_EQUAL_UINT8(77u, p[1]);
    TEST_ASSERT_EQUAL_UINT8(77u, p[2]);
    TEST_ASSERT_EQUAL_UINT8(255u, p[3]);
    JonesHudIconImage_Free(&out);

    const uint8_t aVeryDark[4] = { 10u, 10u, 10u, 255u };
    InitImage(&src, 1u, 1u, (uint8_t*)aVeryDark);
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 3u, &out));
    p = out.pPixels + (1u * 3u + 1u) * 4u;
    TEST_ASSERT_EQUAL_UINT8(22u, p[0]);
    JonesHudIconImage_Free(&out);
}

TEST(JonesHudIconImage, MakeSilhouetteUsesTheConstantColourAndSourceAlpha)
{
    const uint8_t aPixels[4] = { 64u, 64u, 64u, 128u };
    JonesHudIconImage src;
    InitImage(&src, 1u, 1u, (uint8_t*)aPixels);
    JonesHudIconImage out;
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SILHOUETTE, 3u, &out));
    for ( size_t i = 0; i < 9u; ++i )
    {
        const uint8_t* p = out.pPixels + i * 4u;
        TEST_ASSERT_EQUAL_UINT8(242u, p[0]);
        TEST_ASSERT_EQUAL_UINT8(234u, p[1]);
        TEST_ASSERT_EQUAL_UINT8(215u, p[2]);
        TEST_ASSERT_EQUAL_UINT8(i == 4u ? 128u : 0u, p[3]);
    }
    JonesHudIconImage_Free(&out);
}

TEST(JonesHudIconImage, MakeDownscaleAveragesAreasAndUpscaleUsesBilinear)
{
    const uint8_t aDown[4u * 4u] = {
        255u, 0u, 0u, 255u,
        0u, 255u, 0u, 255u,
        0u, 0u, 255u, 255u,
        255u, 255u, 255u, 255u,
    };
    JonesHudIconImage src;
    InitImage(&src, 4u, 1u, (uint8_t*)aDown);
    JonesHudIconImage out;
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 4u, &out));
    const uint8_t* p = out.pPixels + ((size_t)1u * 4u + 1u) * 4u;
    TEST_ASSERT_EQUAL_UINT8(128u, p[0]);
    TEST_ASSERT_EQUAL_UINT8(128u, p[1]);
    TEST_ASSERT_EQUAL_UINT8(0u, p[2]);
    TEST_ASSERT_EQUAL_UINT8(255u, p[3]);
    p = out.pPixels + ((size_t)1u * 4u + 2u) * 4u;
    TEST_ASSERT_EQUAL_UINT8(128u, p[0]);
    TEST_ASSERT_EQUAL_UINT8(128u, p[1]);
    TEST_ASSERT_EQUAL_UINT8(255u, p[2]);
    TEST_ASSERT_EQUAL_UINT8(255u, p[3]);
    TEST_ASSERT_EQUAL_UINT8(0u, out.pPixels[3]); // x = 0, the left border
    TEST_ASSERT_EQUAL_UINT8(0u, out.pPixels[((size_t)3u * 4u) * 4u + 3u]); // bottom border
    JonesHudIconImage_Free(&out);

    const uint8_t aUp[2u * 4u] = { 255u, 0u, 0u, 255u, 0u, 255u, 0u, 255u };
    InitImage(&src, 2u, 1u, (uint8_t*)aUp);
    TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 6u, &out));
    const uint32_t aExpected[4][2] = { { 255u, 0u }, { 191u, 64u }, { 64u, 191u }, { 0u, 255u } };
    for ( uint32_t x = 0; x < 4u; ++x )
    {
        p = out.pPixels + ((size_t)2u * 6u + 1u + x) * 4u;
        TEST_ASSERT_EQUAL_UINT8((uint8_t)aExpected[x][0], p[0]);
        TEST_ASSERT_EQUAL_UINT8((uint8_t)aExpected[x][1], p[1]);
        TEST_ASSERT_EQUAL_UINT8(0u, p[2]);
        TEST_ASSERT_EQUAL_UINT8(255u, p[3]);
        TEST_ASSERT_EQUAL_MEMORY(p, p + 6u * 4u, 4u); // second content row is the same
    }
    JonesHudIconImage_Free(&out);
}

TEST(JonesHudIconImage, MakeRefusesZeroAndHandlesSizesOneAndTwo)
{
    const uint8_t aPixel[4] = { 60u, 60u, 60u, 255u };
    JonesHudIconImage src;
    InitImage(&src, 1u, 1u, (uint8_t*)aPixel);
    JonesHudIconImage out = { 1u, 1u, (uint8_t*)aPixel };

    TEST_ASSERT_FALSE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 0u, &out));
    TEST_ASSERT_EQUAL_UINT32(0u, out.width);
    TEST_ASSERT_NULL(out.pPixels);
    TEST_ASSERT_FALSE(JonesHudIconImage_Make(NULL, JONESHUDICON_SHADED, 1u, &out));
    src.width = 0;
    TEST_ASSERT_FALSE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 1u, &out));
    InitImage(&src, 1u, 1u, (uint8_t*)aPixel);
    TEST_ASSERT_FALSE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, 0xFFFFFFFFu, &out));
    TEST_ASSERT_FALSE(JonesHudIconImage_Make(&src, (JonesHudIconStyle)99, 3u, &out));

    for ( uint32_t size = 1u; size <= 2u; ++size )
    {
        TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SHADED, size, &out));
        TEST_ASSERT_EQUAL_UINT32(size, out.width);
        TEST_ASSERT_EQUAL_UINT32(size, out.height);
        for ( size_t i = 0; i < (size_t)size * size * 4u; ++i )
        {
            TEST_ASSERT_EQUAL_UINT8(0u, out.pPixels[i]);
        }
        JonesHudIconImage_Free(&out);

        TEST_ASSERT_TRUE(JonesHudIconImage_Make(&src, JONESHUDICON_SILHOUETTE, size, &out));
        for ( size_t i = 0; i < (size_t)size * size; ++i )
        {
            const uint8_t* p = out.pPixels + i * 4u;
            TEST_ASSERT_EQUAL_UINT8(242u, p[0]);
            TEST_ASSERT_EQUAL_UINT8(234u, p[1]);
            TEST_ASSERT_EQUAL_UINT8(215u, p[2]);
            TEST_ASSERT_EQUAL_UINT8(0u, p[3]);
        }
        JonesHudIconImage_Free(&out);
    }
}


TEST_GROUP_RUNNER(JonesHudIconImage)
{
    RUN_TEST_CASE(JonesHudIconImage, CropFindsOnePixel);
    RUN_TEST_CASE(JonesHudIconImage, CropFindsTheCellCornersAndWholeCell);
    RUN_TEST_CASE(JonesHudIconImage, CropRejectsEmptyAndInvalidCells);
    RUN_TEST_CASE(JonesHudIconImage, MakeWideAndTallImagesStayAspectCorrectWithABorder);
    RUN_TEST_CASE(JonesHudIconImage, MakeUnpremultipliesToStraightAlpha);
    RUN_TEST_CASE(JonesHudIconImage, MakeShadedBrightensDarkMeanAndClampsTheBoost);
    RUN_TEST_CASE(JonesHudIconImage, MakeSilhouetteUsesTheConstantColourAndSourceAlpha);
    RUN_TEST_CASE(JonesHudIconImage, MakeDownscaleAveragesAreasAndUpscaleUsesBilinear);
    RUN_TEST_CASE(JonesHudIconImage, MakeRefusesZeroAndHandlesSizesOneAndTwo);
}
