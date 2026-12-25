// Added: tests of the night sky's cloud mask (ADR-0049), read from synthetic pictures.
#include <unity_fixture.h>

#include <sith/Engine/sithSkyCloudMask.h>
#include <std/General/std.h>
#include <std/General/stdColor.h>
#include <std/General/stdUtil.h>

#include <stdlib.h>
#include <string.h>

#define SITHSKYCLOUDMASKTEST_SIZE 512u // as the game's picture: 8 texels per mask cell
#define SITHSKYCLOUDMASKTEST_CELL (SITHSKYCLOUDMASKTEST_SIZE / SITHSKYCLOUDMASK_SIZE)

static uint16_t sithSkyCloudMaskTest_aPixels[SITHSKYCLOUDMASKTEST_SIZE * SITHSKYCLOUDMASKTEST_SIZE];
static tVBuffer sithSkyCloudMaskTest_buffer;
static tVBuffer* sithSkyCloudMaskTest_apLevels[1];
static tSystemTexture sithSkyCloudMaskTest_texture;
static rdMaterial sithSkyCloudMaskTest_material;
static SithSkyCloudMask sithSkyCloudMaskTest_mask;
static tHostServices sithSkyCloudMaskTest_hostServices;
static tHostServices* sithSkyCloudMaskTest_pSavedStdHS;

static void* J3DAPI sithSkyCloudMaskTest_Malloc(size_t size)
{
    return malloc(size);
}

static void J3DAPI sithSkyCloudMaskTest_Free(void* pData)
{
    free(pData);
}

static uint16_t sithSkyCloudMaskTest_Pack565(uint32_t red, uint32_t green, uint32_t blue)
{
    return (uint16_t)((red >> 3) << 11 | (green >> 2) << 5 | blue >> 3);
}

static void sithSkyCloudMaskTest_Fill(size_t firstRow, size_t endRow, size_t firstCol, size_t endCol, uint16_t color)
{
    for ( size_t row = firstRow; row < endRow; ++row )
    {
        for ( size_t col = firstCol; col < endCol; ++col )
        {
            sithSkyCloudMaskTest_aPixels[row * SITHSKYCLOUDMASKTEST_SIZE + col] = color;
        }
    }
}

TEST_GROUP(sithSkyCloudMask);

TEST_SETUP(sithSkyCloudMask)
{
    memset(&sithSkyCloudMaskTest_hostServices, 0, sizeof(sithSkyCloudMaskTest_hostServices));
    sithSkyCloudMaskTest_hostServices.pMalloc = sithSkyCloudMaskTest_Malloc;
    sithSkyCloudMaskTest_hostServices.pFree   = sithSkyCloudMaskTest_Free;
    sithSkyCloudMaskTest_pSavedStdHS = std_g_pHS;
    std_g_pHS = &sithSkyCloudMaskTest_hostServices;

    memset(&sithSkyCloudMaskTest_buffer, 0, sizeof(sithSkyCloudMaskTest_buffer));
    sithSkyCloudMaskTest_buffer.type                 = VBUFFER_SOFTWARE;
    sithSkyCloudMaskTest_buffer.pPixels              = (uint8_t*)sithSkyCloudMaskTest_aPixels;
    sithSkyCloudMaskTest_buffer.rasterInfo.width     = SITHSKYCLOUDMASKTEST_SIZE;
    sithSkyCloudMaskTest_buffer.rasterInfo.height    = SITHSKYCLOUDMASKTEST_SIZE;
    sithSkyCloudMaskTest_buffer.rasterInfo.rowWidth  = SITHSKYCLOUDMASKTEST_SIZE;
    sithSkyCloudMaskTest_buffer.rasterInfo.rowSize   = SITHSKYCLOUDMASKTEST_SIZE * sizeof(uint16_t);
    sithSkyCloudMaskTest_buffer.rasterInfo.size      = sizeof(sithSkyCloudMaskTest_aPixels);
    sithSkyCloudMaskTest_buffer.rasterInfo.colorInfo = stdColor_cfRGB565;

    memset(&sithSkyCloudMaskTest_texture, 0, sizeof(sithSkyCloudMaskTest_texture));
    sithSkyCloudMaskTest_apLevels[0]          = &sithSkyCloudMaskTest_buffer;
    sithSkyCloudMaskTest_texture.apMipmaps    = sithSkyCloudMaskTest_apLevels;
    sithSkyCloudMaskTest_texture.numMipLevels = 1;

    memset(&sithSkyCloudMaskTest_material, 0, sizeof(sithSkyCloudMaskTest_material));
    sithSkyCloudMaskTest_material.numCels   = 1;
    sithSkyCloudMaskTest_material.aTextures = &sithSkyCloudMaskTest_texture;

    // Clear night sky everywhere.
    sithSkyCloudMaskTest_Fill(0, SITHSKYCLOUDMASKTEST_SIZE, 0, SITHSKYCLOUDMASKTEST_SIZE,
        sithSkyCloudMaskTest_Pack565(0, 16, 48));
}

TEST_TEAR_DOWN(sithSkyCloudMask)
{
    std_g_pHS = sithSkyCloudMaskTest_pSavedStdHS;
}

TEST(sithSkyCloudMask, ClearSkyAndPaintedStarsDontCover)
{
    // One bright grey texel in every cell.
    for ( size_t row = 3; row < SITHSKYCLOUDMASKTEST_SIZE; row += SITHSKYCLOUDMASKTEST_CELL )
    {
        for ( size_t col = 5; col < SITHSKYCLOUDMASKTEST_SIZE; col += SITHSKYCLOUDMASKTEST_CELL )
        {
            sithSkyCloudMaskTest_Fill(row, row + 1u, col, col + 1u, sithSkyCloudMaskTest_Pack565(200, 200, 200));
        }
    }
    TEST_ASSERT_TRUE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));
    for ( size_t row = 0; row < SITHSKYCLOUDMASK_SIZE; ++row )
    {
        for ( size_t col = 0; col < SITHSKYCLOUDMASK_SIZE; ++col )
        {
            TEST_ASSERT_TRUE(sithSkyCloudMaskTest_mask.aCover[row][col] < 0.02f);
        }
    }
    TEST_ASSERT_EQUAL_UINT(0u, sithSkyCloudMaskTest_buffer.lockRefCount);
}

TEST(sithSkyCloudMask, GreyCloudsCoverAndHazeCoversPartly)
{
    // Upper half clear, then a grey cloud and at the bottom a bluish haze without red.
    sithSkyCloudMaskTest_Fill(256, 384, 0, SITHSKYCLOUDMASKTEST_SIZE, sithSkyCloudMaskTest_Pack565(64, 96, 128));
    sithSkyCloudMaskTest_Fill(384, 512, 0, SITHSKYCLOUDMASKTEST_SIZE, sithSkyCloudMaskTest_Pack565(0, 64, 96));
    TEST_ASSERT_TRUE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));

    TEST_ASSERT_TRUE(sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 0.3f, 0.25f) < 0.02f);
    TEST_ASSERT_TRUE(sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 0.3f, 0.62f) > 0.98f);
    const float haze = sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 0.3f, 0.87f);
    TEST_ASSERT_TRUE(haze > 0.1f && haze < 0.8f);
}

TEST(sithSkyCloudMask, SamplesBlendAndRepeat)
{
    // A cloud in the first cell column only.
    sithSkyCloudMaskTest_Fill(0, SITHSKYCLOUDMASKTEST_SIZE, 0, SITHSKYCLOUDMASKTEST_CELL, sithSkyCloudMaskTest_Pack565(128, 128, 128));
    TEST_ASSERT_TRUE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));

    const float cell = 1.0f / (float)SITHSKYCLOUDMASK_SIZE;
    TEST_ASSERT_FLOAT_WITHIN(0.02f, 1.0f, sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 0.5f * cell, 0.4f));
    TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.5f, sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, cell, 0.4f));
    TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.5f, sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 0.0f, 0.4f)); // over the seam
    TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.0f, sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 1.5f * cell, 0.4f));

    TEST_ASSERT_FLOAT_WITHIN(1e-3f, sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 0.8f * cell, 0.4f),
        sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, 0.8f * cell + 3.0f, 0.4f - 2.0f));
    TEST_ASSERT_TRUE(sithSkyCloudMask_Sample(&sithSkyCloudMaskTest_mask, -1e-9f, -1e-9f) <= 1.0f);
}

TEST(sithSkyCloudMask, UnreadablePicturesFailAndLeaveTheMask)
{
    memset(&sithSkyCloudMaskTest_mask, 0x3C, sizeof(sithSkyCloudMaskTest_mask));
    const SithSkyCloudMask before = sithSkyCloudMaskTest_mask;

    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(NULL, &sithSkyCloudMaskTest_material));
    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, NULL));

    sithSkyCloudMaskTest_buffer.pPixels = NULL;
    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));
    sithSkyCloudMaskTest_buffer.pPixels = (uint8_t*)sithSkyCloudMaskTest_aPixels;

    sithSkyCloudMaskTest_buffer.rasterInfo.colorInfo.colorMode = STDCOLOR_PAL;
    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));
    sithSkyCloudMaskTest_buffer.rasterInfo.colorInfo = stdColor_cfRGB565;

    sithSkyCloudMaskTest_buffer.rasterInfo.width = SITHSKYCLOUDMASK_SIZE - 1u;
    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));
    sithSkyCloudMaskTest_buffer.rasterInfo.width = SITHSKYCLOUDMASKTEST_SIZE * 2u; // more than a row holds
    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));
    sithSkyCloudMaskTest_buffer.rasterInfo.width = SITHSKYCLOUDMASKTEST_SIZE;

    sithSkyCloudMaskTest_texture.numMipLevels = 0;
    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));
    sithSkyCloudMaskTest_material.numCels = 0;
    TEST_ASSERT_FALSE(sithSkyCloudMask_Build(&sithSkyCloudMaskTest_mask, &sithSkyCloudMaskTest_material));

    TEST_ASSERT_EQUAL_MEMORY(&before, &sithSkyCloudMaskTest_mask, sizeof(before));
}

TEST_GROUP_RUNNER(sithSkyCloudMask)
{
    RUN_TEST_CASE(sithSkyCloudMask, ClearSkyAndPaintedStarsDontCover);
    RUN_TEST_CASE(sithSkyCloudMask, GreyCloudsCoverAndHazeCoversPartly);
    RUN_TEST_CASE(sithSkyCloudMask, SamplesBlendAndRepeat);
    RUN_TEST_CASE(sithSkyCloudMask, UnreadablePicturesFailAndLeaveTheMask);
}
