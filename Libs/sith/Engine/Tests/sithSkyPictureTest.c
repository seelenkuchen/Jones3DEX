// Added: tests of the night sky picture's clean copy (ADR-0049), made from synthetic pictures.
#include <unity_fixture.h>

#include <sith/Engine/sithSkyPicture.h>
#include <std/General/std.h>
#include <std/General/stdColor.h>
#include <std/General/stdDisplay.h>
#include <std/General/stdUtil.h>

#include <stdlib.h>
#include <string.h>

#define SITHSKYPICTURETEST_WIDTH  96u // no power of two, and not square
#define SITHSKYPICTURETEST_HEIGHT 80u
#define SITHSKYPICTURETEST_SKY    0xFF081030u
#define SITHSKYPICTURETEST_CLOUD  0xFF607080u
#define SITHSKYPICTURETEST_STAR   0xFF8BB2DEu

static uint32_t sithSkyPictureTest_aPixels[SITHSKYPICTURETEST_HEIGHT * SITHSKYPICTURETEST_WIDTH];
static uint32_t sithSkyPictureTest_aOther[SITHSKYPICTURETEST_HEIGHT * SITHSKYPICTURETEST_WIDTH];
static uint16_t sithSkyPictureTest_a565[SITHSKYPICTURETEST_HEIGHT * SITHSKYPICTURETEST_WIDTH];
static tVBuffer sithSkyPictureTest_buffer;
static tVBuffer* sithSkyPictureTest_apLevels[1];
static tSystemTexture sithSkyPictureTest_texture;
static rdMaterial sithSkyPictureTest_material;
static tHostServices sithSkyPictureTest_hostServices;
static tHostServices* sithSkyPictureTest_pSavedStdHS;
static int sithSkyPictureTest_numBlocks;     // allocated and not freed
static int sithSkyPictureTest_numUntilFail;  // allocations that still work, below 0 for all

static void* J3DAPI sithSkyPictureTest_Malloc(size_t size)
{
    if ( sithSkyPictureTest_numUntilFail == 0 )
    {
        return NULL;
    }

    if ( sithSkyPictureTest_numUntilFail > 0 )
    {
        --sithSkyPictureTest_numUntilFail;
    }
    ++sithSkyPictureTest_numBlocks;
    return malloc(size);
}

static void J3DAPI sithSkyPictureTest_Free(void* pData)
{
    --sithSkyPictureTest_numBlocks;
    free(pData);
}

static int J3DAPI sithSkyPictureTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static uint32_t* sithSkyPictureTest_At(size_t row, size_t col)
{
    return &sithSkyPictureTest_aPixels[(row % SITHSKYPICTURETEST_HEIGHT) * SITHSKYPICTURETEST_WIDTH + col % SITHSKYPICTURETEST_WIDTH];
}

static void sithSkyPictureTest_Fill(size_t firstRow, size_t numRows, size_t firstCol, size_t numCols, uint32_t color)
{
    for ( size_t row = 0; row < numRows; ++row )
    {
        for ( size_t col = 0; col < numCols; ++col )
        {
            *sithSkyPictureTest_At(firstRow + row, firstCol + col) = color;
        }
    }
}

static bool sithSkyPictureTest_Clean(void)
{
    return sithSkyPicture_CleanPixels(sithSkyPictureTest_aPixels, SITHSKYPICTURETEST_WIDTH, SITHSKYPICTURETEST_HEIGHT);
}

static void sithSkyPictureTest_To565(void)
{
    for ( size_t i = 0; i < STD_ARRAYLEN(sithSkyPictureTest_a565); ++i )
    {
        const uint32_t color = sithSkyPictureTest_aPixels[i];
        sithSkyPictureTest_a565[i] = (uint16_t)(STD_GETRED(color) >> 3 << 11 | STD_GETGREEN(color) >> 2 << 5 | STD_GETBLUE(color) >> 3);
    }
}

TEST_GROUP(sithSkyPicture);

TEST_SETUP(sithSkyPicture)
{
    memset(&sithSkyPictureTest_hostServices, 0, sizeof(sithSkyPictureTest_hostServices));
    sithSkyPictureTest_hostServices.pMalloc       = sithSkyPictureTest_Malloc;
    sithSkyPictureTest_hostServices.pFree         = sithSkyPictureTest_Free;
    sithSkyPictureTest_hostServices.pStatusPrint  = sithSkyPictureTest_Print;
    sithSkyPictureTest_hostServices.pMessagePrint = sithSkyPictureTest_Print;
    sithSkyPictureTest_hostServices.pWarningPrint = sithSkyPictureTest_Print;
    sithSkyPictureTest_hostServices.pErrorPrint   = sithSkyPictureTest_Print;
    sithSkyPictureTest_hostServices.pDebugPrint   = sithSkyPictureTest_Print;
    sithSkyPictureTest_pSavedStdHS  = std_g_pHS;
    sithSkyPictureTest_numBlocks    = 0;
    sithSkyPictureTest_numUntilFail = -1;
    std_g_pHS = &sithSkyPictureTest_hostServices;

    memset(&sithSkyPictureTest_buffer, 0, sizeof(sithSkyPictureTest_buffer));
    sithSkyPictureTest_buffer.type                 = VBUFFER_SOFTWARE;
    sithSkyPictureTest_buffer.pPixels              = (uint8_t*)sithSkyPictureTest_a565;
    sithSkyPictureTest_buffer.rasterInfo.width     = SITHSKYPICTURETEST_WIDTH;
    sithSkyPictureTest_buffer.rasterInfo.height    = SITHSKYPICTURETEST_HEIGHT;
    sithSkyPictureTest_buffer.rasterInfo.rowSize   = SITHSKYPICTURETEST_WIDTH * sizeof(uint16_t);
    sithSkyPictureTest_buffer.rasterInfo.size      = sizeof(sithSkyPictureTest_a565);
    sithSkyPictureTest_buffer.rasterInfo.colorInfo = stdColor_cfRGB565;

    memset(&sithSkyPictureTest_texture, 0, sizeof(sithSkyPictureTest_texture));
    sithSkyPictureTest_apLevels[0]          = &sithSkyPictureTest_buffer;
    sithSkyPictureTest_texture.apMipmaps    = sithSkyPictureTest_apLevels;
    sithSkyPictureTest_texture.numMipLevels = 1;

    memset(&sithSkyPictureTest_material, 0, sizeof(sithSkyPictureTest_material));
    sithSkyPictureTest_material.numCels   = 1;
    sithSkyPictureTest_material.aTextures = &sithSkyPictureTest_texture;

    sithSkyPictureTest_Fill(0, SITHSKYPICTURETEST_HEIGHT, 0, SITHSKYPICTURETEST_WIDTH, SITHSKYPICTURETEST_SKY);
}

TEST_TEAR_DOWN(sithSkyPicture)
{
    TEST_ASSERT_EQUAL_INT(0, sithSkyPictureTest_numBlocks);
    TEST_ASSERT_EQUAL_UINT(0u, sithSkyPictureTest_buffer.lockRefCount);
    std_g_pHS = sithSkyPictureTest_pSavedStdHS;
}

TEST(sithSkyPicture, PaintedStarsAreGone)
{
    // One texel, two, a cross with a halo, a square, and stars on the borders and in a corner.
    *sithSkyPictureTest_At(20, 20) = SITHSKYPICTURETEST_STAR;
    sithSkyPictureTest_Fill(40, 1, 30, 2, SITHSKYPICTURETEST_STAR);
    sithSkyPictureTest_Fill(59, 3, 50, 1, 0xFF405880u);
    sithSkyPictureTest_Fill(60, 1, 49, 3, 0xFF405880u);
    *sithSkyPictureTest_At(60, 50) = 0xFFFFFFFFu;
    sithSkyPictureTest_Fill(30, 3, 70, 3, SITHSKYPICTURETEST_STAR);
    *sithSkyPictureTest_At(0, 45)  = SITHSKYPICTURETEST_STAR;
    *sithSkyPictureTest_At(50, SITHSKYPICTURETEST_WIDTH - 1u) = SITHSKYPICTURETEST_STAR;
    sithSkyPictureTest_Fill(SITHSKYPICTURETEST_HEIGHT - 1u, 2, SITHSKYPICTURETEST_WIDTH - 1u, 2, SITHSKYPICTURETEST_STAR);

    TEST_ASSERT_TRUE(sithSkyPictureTest_Clean());
    TEST_ASSERT_EACH_EQUAL_HEX32(SITHSKYPICTURETEST_SKY, sithSkyPictureTest_aPixels, STD_ARRAYLEN(sithSkyPictureTest_aPixels));
}

TEST(sithSkyPicture, CloudsStay)
{
    // A cloud with a painted star in it, that reaches over the right border.
    sithSkyPictureTest_Fill(20, 30, 80, 40, SITHSKYPICTURETEST_CLOUD);
    *sithSkyPictureTest_At(35, 90) = 0xFFFFFFFFu;
    TEST_ASSERT_TRUE(sithSkyPictureTest_Clean());

    // Untouched four texels and more away from its border, blended in between without a step over.
    for ( size_t row = 24; row < 46; ++row )
    {
        for ( size_t col = 84; col < 116; ++col )
        {
            TEST_ASSERT_EQUAL_HEX32(SITHSKYPICTURETEST_CLOUD, *sithSkyPictureTest_At(row, col));
        }
    }
    for ( size_t col = 70; col < 90; ++col )
    {
        TEST_ASSERT_TRUE(STD_GETRED(*sithSkyPictureTest_At(35, col)) <= STD_GETRED(*sithSkyPictureTest_At(35, col + 1u)));
    }
    TEST_ASSERT_EQUAL_HEX32(SITHSKYPICTURETEST_SKY, *sithSkyPictureTest_At(35, 75));
    TEST_ASSERT_EQUAL_HEX32(SITHSKYPICTURETEST_SKY, *sithSkyPictureTest_At(15, 100));
    const uint32_t edge = STD_GETRED(*sithSkyPictureTest_At(35, 79)) + STD_GETRED(*sithSkyPictureTest_At(35, 80));
    TEST_ASSERT_UINT32_WITHIN(1u, 0x08u + 0x60u, edge);
}

TEST(sithSkyPicture, DitherBecomesASmoothColor)
{
    // One texel in 16 a step of RGB565 brighter, as the game's picture is dithered.
    for ( size_t row = 0; row < SITHSKYPICTURETEST_HEIGHT; ++row )
    {
        for ( size_t col = 0; col < SITHSKYPICTURETEST_WIDTH; ++col )
        {
            if ( row % 4u == 0 && col % 4u == row / 4u % 4u )
            {
                *sithSkyPictureTest_At(row, col) = 0xFF101438u;
            }
        }
    }
    TEST_ASSERT_TRUE(sithSkyPictureTest_Clean());
    for ( size_t i = 0; i < STD_ARRAYLEN(sithSkyPictureTest_aPixels); ++i )
    {
        const uint32_t color = sithSkyPictureTest_aPixels[i];
        TEST_ASSERT_UINT32_WITHIN(1u, 0x08u, STD_GETRED(color));
        TEST_ASSERT_UINT32_WITHIN(1u, 0x10u, STD_GETGREEN(color));
        TEST_ASSERT_UINT32_WITHIN(1u, 0x30u, STD_GETBLUE(color));
        TEST_ASSERT_EQUAL_UINT32(255u, STD_GETALPHA(color));
    }
}

TEST(sithSkyPicture, TheResultTiles)
{
    // Noise with stars; the picture moved by some texels must give the same result, moved.
    uint32_t state = 12345u;
    for ( size_t i = 0; i < STD_ARRAYLEN(sithSkyPictureTest_aPixels); ++i )
    {
        state = state * 1664525u + 1013904223u;
        const uint32_t noise = state >> 28;
        sithSkyPictureTest_aPixels[i] = (state >> 8) % 97u == 0u ? 0xFFE0E0E0u
            : STD_COLOR_ARGB(255u, 8u + noise, 16u + noise, 48u + noise + (uint32_t)(i / SITHSKYPICTURETEST_WIDTH));
    }

    const size_t rowShift = 37;
    const size_t colShift = 53;
    for ( size_t row = 0; row < SITHSKYPICTURETEST_HEIGHT; ++row )
    {
        for ( size_t col = 0; col < SITHSKYPICTURETEST_WIDTH; ++col )
        {
            sithSkyPictureTest_aOther[row * SITHSKYPICTURETEST_WIDTH + col] = *sithSkyPictureTest_At(row + rowShift, col + colShift);
        }
    }
    TEST_ASSERT_TRUE(sithSkyPictureTest_Clean());
    TEST_ASSERT_TRUE(sithSkyPicture_CleanPixels(sithSkyPictureTest_aOther, SITHSKYPICTURETEST_WIDTH, SITHSKYPICTURETEST_HEIGHT));
    for ( size_t row = 0; row < SITHSKYPICTURETEST_HEIGHT; ++row )
    {
        for ( size_t col = 0; col < SITHSKYPICTURETEST_WIDTH; ++col )
        {
            TEST_ASSERT_EQUAL_HEX32(*sithSkyPictureTest_At(row + rowShift, col + colShift),
                sithSkyPictureTest_aOther[row * SITHSKYPICTURETEST_WIDTH + col]);
        }
    }
}

TEST(sithSkyPicture, ACleanBufferIsANew32BitPicture)
{
    *sithSkyPictureTest_At(20, 20) = SITHSKYPICTURETEST_STAR;
    sithSkyPictureTest_Fill(40, 30, 10, 60, SITHSKYPICTURETEST_CLOUD);
    sithSkyPictureTest_To565();
    const uint16_t star = sithSkyPictureTest_a565[20u * SITHSKYPICTURETEST_WIDTH + 20u];

    tVBuffer* pClean = sithSkyPicture_NewCleanBuffer(&sithSkyPictureTest_material);
    TEST_ASSERT_NOT_NULL(pClean);
    TEST_ASSERT_EQUAL_UINT32(SITHSKYPICTURETEST_WIDTH, pClean->rasterInfo.width);
    TEST_ASSERT_EQUAL_UINT32(SITHSKYPICTURETEST_HEIGHT, pClean->rasterInfo.height);
    TEST_ASSERT_EQUAL_MEMORY(&stdColor_cfRGB8888, &pClean->rasterInfo.colorInfo, sizeof(ColorInfo));

    uint32_t aRow[SITHSKYPICTURETEST_WIDTH];
    uint32_t aSourceRow[SITHSKYPICTURETEST_WIDTH];
    stdDisplay_VBufferLock(pClean);
    memcpy(aRow, &pClean->pPixels[20u * pClean->rasterInfo.rowSize], sizeof(aRow));
    sithSkyPicture_ReadRow(&sithSkyPictureTest_buffer, 20, aSourceRow);
    TEST_ASSERT_EQUAL_HEX32(aSourceRow[0] | 0xFF000000u, aRow[20]);
    TEST_ASSERT_EQUAL_HEX32(aSourceRow[0] | 0xFF000000u, aRow[0]);
    memcpy(aRow, &pClean->pPixels[55u * pClean->rasterInfo.rowSize], sizeof(aRow));
    sithSkyPicture_ReadRow(&sithSkyPictureTest_buffer, 55, aSourceRow);
    TEST_ASSERT_EQUAL_HEX32(aSourceRow[40] | 0xFF000000u, aRow[40]);
    stdDisplay_VBufferUnlock(pClean);
    stdDisplay_VBufferFree(pClean);

    TEST_ASSERT_EQUAL_HEX16(star, sithSkyPictureTest_a565[20u * SITHSKYPICTURETEST_WIDTH + 20u]); // the source stays
}

TEST(sithSkyPicture, WrongSizesAreRefused)
{
    memcpy(sithSkyPictureTest_aOther, sithSkyPictureTest_aPixels, sizeof(sithSkyPictureTest_aOther));
    TEST_ASSERT_FALSE(sithSkyPicture_CleanPixels(NULL, 64, 64));
    TEST_ASSERT_FALSE(sithSkyPicture_CleanPixels(sithSkyPictureTest_aPixels, SITHSKYPICTURE_MINSIZE - 1u, 64));
    TEST_ASSERT_FALSE(sithSkyPicture_CleanPixels(sithSkyPictureTest_aPixels, 64, SITHSKYPICTURE_MINSIZE - 1u));
    TEST_ASSERT_FALSE(sithSkyPicture_CleanPixels(sithSkyPictureTest_aPixels, 0, 0));
    TEST_ASSERT_FALSE(sithSkyPicture_CleanPixels(sithSkyPictureTest_aPixels, SITHSKYPICTURE_MAXCLEANSIZE + 1u, 64));
    TEST_ASSERT_FALSE(sithSkyPicture_CleanPixels(sithSkyPictureTest_aPixels, 64, SIZE_MAX));
    TEST_ASSERT_EQUAL_MEMORY(sithSkyPictureTest_aOther, sithSkyPictureTest_aPixels, sizeof(sithSkyPictureTest_aOther));
}

TEST(sithSkyPicture, UnreadablePicturesAreRefused)
{
    tRasterInfo* pInfo = &sithSkyPictureTest_buffer.rasterInfo;
    const tRasterInfo info = *pInfo;
    TEST_ASSERT_EQUAL_PTR(&sithSkyPictureTest_buffer, sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));

    TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(NULL));
    TEST_ASSERT_NULL(sithSkyPicture_NewCleanBuffer(NULL));

    static const uint32_t aBadSizes[] = { 0u, SITHSKYPICTURE_MINSIZE - 1u, SITHSKYPICTURE_MAXSIZE + 1u, 0xFFFFFFFFu };
    for ( size_t i = 0; i < STD_ARRAYLEN(aBadSizes); ++i )
    {
        pInfo->rowSize = 0x40000000u;
        pInfo->width   = aBadSizes[i];
        TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
        pInfo->width  = info.width;
        pInfo->height = aBadSizes[i];
        TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
        *pInfo = info;
    }

    pInfo->rowSize = info.rowSize - 1u;
    TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
    *pInfo = info;
    pInfo->colorInfo.colorMode = STDCOLOR_PAL;
    TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
    *pInfo = info;
    pInfo->colorInfo.bpp = 8u;
    TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
    *pInfo = info;
    sithSkyPictureTest_buffer.pPixels = NULL;
    TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
    sithSkyPictureTest_buffer.pPixels = (uint8_t*)sithSkyPictureTest_a565;

    // Readable, but not for a copy: too large for it, with alpha, animated.
    pInfo->width   = SITHSKYPICTURE_MAXCLEANSIZE + 1u;
    pInfo->rowSize = pInfo->width * sizeof(uint16_t);
    TEST_ASSERT_NOT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
    TEST_ASSERT_NULL(sithSkyPicture_NewCleanBuffer(&sithSkyPictureTest_material));
    *pInfo = info;
    pInfo->colorInfo = stdColor_cfARGB5551;
    TEST_ASSERT_NOT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
    TEST_ASSERT_NULL(sithSkyPicture_NewCleanBuffer(&sithSkyPictureTest_material));
    *pInfo = info;
    sithSkyPictureTest_material.numCels = 2;
    TEST_ASSERT_NULL(sithSkyPicture_NewCleanBuffer(&sithSkyPictureTest_material));
    sithSkyPictureTest_material.numCels = 0;
    TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
    sithSkyPictureTest_material.numCels = 1;
    sithSkyPictureTest_texture.numMipLevels = 0;
    TEST_ASSERT_NULL(sithSkyPicture_GetBuffer(&sithSkyPictureTest_material));
}

TEST(sithSkyPicture, NoMemoryMeansNoCopyAndNoLeak)
{
    sithSkyPictureTest_To565();
    int numFailures = 0;
    for ( ;; ++numFailures )
    {
        TEST_ASSERT_TRUE(numFailures < 16);
        sithSkyPictureTest_numUntilFail = numFailures;
        tVBuffer* pClean = sithSkyPicture_NewCleanBuffer(&sithSkyPictureTest_material);
        if ( pClean )
        {
            stdDisplay_VBufferFree(pClean);
            break;
        }
        TEST_ASSERT_EQUAL_INT(0, sithSkyPictureTest_numBlocks);
    }
    TEST_ASSERT_TRUE(numFailures >= 4); // the pixels and three work buffers at least
}

TEST_GROUP_RUNNER(sithSkyPicture)
{
    RUN_TEST_CASE(sithSkyPicture, PaintedStarsAreGone);
    RUN_TEST_CASE(sithSkyPicture, CloudsStay);
    RUN_TEST_CASE(sithSkyPicture, DitherBecomesASmoothColor);
    RUN_TEST_CASE(sithSkyPicture, TheResultTiles);
    RUN_TEST_CASE(sithSkyPicture, ACleanBufferIsANew32BitPicture);
    RUN_TEST_CASE(sithSkyPicture, WrongSizesAreRefused);
    RUN_TEST_CASE(sithSkyPicture, UnreadablePicturesAreRefused);
    RUN_TEST_CASE(sithSkyPicture, NoMemoryMeansNoCopyAndNoLeak);
}
