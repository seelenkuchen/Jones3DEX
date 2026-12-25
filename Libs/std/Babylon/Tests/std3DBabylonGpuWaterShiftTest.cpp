// The std3DBabylonGpu tests of how far the water ripples shift what is seen under water: by the same fraction
// of the height at every size, and never across a shoreline.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

using namespace std3DBabylonTest;

TEST_GROUP(std3DBabylonGpu);

void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

namespace
{
    using Image = std::vector<std::byte>;

    constexpr uint32_t kDark   = 0xFF202020u;
    constexpr uint32_t kBright = 0xFFA0A0A0u;
    constexpr int kDarkLevel   = 0x20;
    constexpr int kBrightLevel = 0xA0;
    constexpr float kContrast  = (float)(kBrightLevel - kDarkLevel);

    struct Size
    {
        uint32_t width;
        uint32_t height;
    };

    // Opens std3D anew at size, so the waves start at time 0, with the water ripples alone on.
    void OpenWater(const Size& size, float renderScale)
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        OpenStd3D(size.width, size.height);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(true));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(renderScale));
    }

    void DrawRect(uint32_t state, float x0, float y0, float x1, float y1, uint32_t color)
    {
        DrawQuad(nullptr, (Std3DRenderState)state, x0, y0, x1, y1, 0.5f, color);
    }

    // Presents draws, with deltaTime of game time passing, and captures it.
    template <class F>
    Image Present(const Size& size, float deltaTime, F draws)
    {
        std3D_SetFrameTime(deltaTime);
        std3D_ClearZBuffer();
        RenderScene(draws);
        return CapturePresented(size.width, size.height);
    }

    // Water that fills the image: dark, and bright from (x, y) on to the right and down.
    Image PresentWater(const Size& size, float x, float y, float deltaTime = 0.0f)
    {
        return Present(size, deltaTime, [&]
        {
            DrawRect(STD3D_RS_SURFACE_WATER, 0.0f, 0.0f, (float)size.width, (float)size.height, kDark);
            DrawRect(STD3D_RS_SURFACE_WATER, x, y, (float)size.width, (float)size.height, kBright);
        });
    }

    int Green(const Image& image, const Size& size, uint32_t x, uint32_t y)
    {
        return (int)image[((size_t)y * size.width + x) * 4u + 1u];
    }

    // The documented waves: two sine layers over the image, whose summed slope times 0.0015 of the height
    // is the shift in pixels, the same in x and y. The largest expected shift, at the 480-high image, is
    // 1.7 * 0.0015 * 480 = 1.224 pixels; with amplitude 0 the measured shifts are 0 and the tolerance
    // check below fails.
    std::array<float, 2> ExpectedShift(const Size& size, float x, float y, float time)
    {
        const float u = 7.0f * x / (float)size.width;
        const float v = 7.0f * y / (float)size.height;
        const float first  = std::cos(u * 1.0f + v * 0.6f + time * 0.9f);
        const float second = std::cos(u * -0.7f + v * 1.0f - time * 1.3f);
        const float pixels = 0.0015f * (float)size.height;
        return { pixels * (first * 1.0f - second * 0.7f), pixels * (first * 0.6f + second * 1.0f) };
    }
}

// The highlight only adds light. So a pixel that gets darker took its color from another place.
TEST(std3DBabylonGpu, WaterRipplesMoveADarkEdgeOverBrightWater)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    // Larger than the other images so the shift still crosses the edge by more than the highlight.
    constexpr Size kSize{ 960u, 720u };
    constexpr uint32_t kEdge = 480u;
    OpenWater(kSize, 1.0f);
    const Image on = PresentWater(kSize, (float)kEdge, 0.0f);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
    const Image off = PresentWater(kSize, (float)kEdge, 0.0f);

    uint32_t numDarker = 0;
    for ( uint32_t y = 0; y < kSize.height; ++y )
    {
        TEST_ASSERT_INT_WITHIN(1, kBrightLevel, Green(off, kSize, kEdge, y));
        numDarker += Green(on, kSize, kEdge, y) < (kBrightLevel + kDarkLevel) / 2 ? 1u : 0u;
    }
    std::printf("water ripples: the dark side covers the first bright pixel in %u of %u rows\n", numDarker, kSize.height);
    TEST_ASSERT_TRUE(numDarker > kSize.height / 10u);
}

TEST(std3DBabylonGpu, WaterRipplesShiftByTheSameFractionOfTheHeightAtEverySize)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    struct Case
    {
        Size size;
        float renderScale;
        float time;
    };
    // The wide image tells a fraction of the height from one of the width.
    constexpr Case aCases[] = { { { 320u, 240u }, 1.0f, 0.0f }, { { 640u, 480u }, 1.0f, 0.0f },
        { { 960u, 240u }, 1.0f, 0.0f }, { { 640u, 480u }, 0.5f, 0.0f }, { { 640u, 480u }, 2.0f, 0.0f },
        { { 640u, 480u }, 1.0f, 0.25f } };
    constexpr uint32_t kReach = 8u; // pixels on each side of the edge, more than it moves
    for ( const Case& test : aCases )
    {
        const Size& size = test.size;
        OpenWater(size, test.renderScale);
        const float edgeX = (float)(size.width / 2u);
        const float edgeY = (float)(size.height / 2u);

        // The image without an edge has only the highlight, which is the same in the images with one.
        const Image flat       = PresentWater(size, (float)size.width, (float)size.height, test.time);
        const Image vertical   = PresentWater(size, edgeX, 0.0f);
        const Image horizontal = PresentWater(size, 0.0f, edgeY);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        const Image stillVertical   = PresentWater(size, edgeX, 0.0f);
        const Image stillHorizontal = PresentWater(size, 0.0f, edgeY);

        float maxShift = 0.0f;
        for ( uint32_t i = 1; i < 16u; ++i )
        {
            const uint32_t x = size.width * i / 16u;
            const uint32_t y = size.height * i / 16u;

            // How many pixels the bright side gains around the edge, in parts of a pixel.
            float shiftX = 0.0f;
            float shiftY = 0.0f;
            for ( uint32_t at = 0; at < 2u * kReach; ++at )
            {
                const uint32_t atX = size.width / 2u - kReach + at;
                const uint32_t atY = size.height / 2u - kReach + at;
                shiftX += (float)(Green(vertical, size, atX, y) - Green(flat, size, atX, y)
                    - Green(stillVertical, size, atX, y) + kDarkLevel) / kContrast;
                shiftY += (float)(Green(horizontal, size, x, atY) - Green(flat, size, x, atY)
                    - Green(stillHorizontal, size, x, atY) + kDarkLevel) / kContrast;
            }

            const float expectedX = ExpectedShift(size, edgeX, (float)y + 0.5f, test.time)[0];
            const float expectedY = ExpectedShift(size, (float)x + 0.5f, edgeY, test.time)[1];
            char aMessage[160];
            std::snprintf(aMessage, sizeof(aMessage), "%ux%u, render scale %g, time %g, row %u and column %u", size.width,
                size.height, (double)test.renderScale, (double)test.time, y, x);
            TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.15f, expectedX, shiftX, aMessage);
            TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.15f, expectedY, shiftY, aMessage);
            maxShift = std::max({ maxShift, std::fabs(expectedX), std::fabs(expectedY) });
        }
        TEST_ASSERT_TRUE(maxShift > 0.5f); // well above the tolerance
    }
}

// Dark water around bright land and beside it. Every water pixel keeps the color of water, also where a
// linear sample would mix in the land next to it, and the land stays as it is.
TEST(std3DBabylonGpu, WaterRipplesNeverSmearTheShoreIntoTheWater)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    constexpr Size kSize{ 640u, 480u };
    const auto isLand = [](uint32_t x, uint32_t y)
    {
        return x < 40u || y >= 440u || (x >= 200u && x < 203u) || (x >= 320u && x < 480u && y >= 100u && y < 300u);
    };
    const auto drawShore = [&]
    {
        DrawRect(STD3D_RS_SURFACE_WATER, 0.0f, 0.0f, 640.0f, 480.0f, kDark);
        DrawRect(0u, 0.0f, 0.0f, 40.0f, 480.0f, kBright);
        DrawRect(0u, 0.0f, 440.0f, 640.0f, 480.0f, kBright);
        DrawRect(0u, 200.0f, 0.0f, 203.0f, 480.0f, kBright);
        DrawRect(0u, 320.0f, 100.0f, 480.0f, 300.0f, kBright);
    };

    OpenWater(kSize, 1.0f);
    const Image flat  = PresentWater(kSize, 640.0f, 480.0f);
    const Image shore = Present(kSize, 0.0f, drawShore);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
    const Image off = Present(kSize, 0.0f, drawShore);

    uint32_t numSmeared = 0;
    uint32_t numLandChanged = 0;
    for ( uint32_t y = 0; y < kSize.height; ++y )
    {
        for ( uint32_t x = 0; x < kSize.width; ++x )
        {
            if ( isLand(x, y) )
            {
                const size_t at = ((size_t)y * kSize.width + x) * 4u;
                TEST_ASSERT_INT_WITHIN(1, kBrightLevel, Green(off, kSize, x, y));
                numLandChanged += std::memcmp(&shore[at], &off[at], 4u) != 0 ? 1u : 0u;
            }
            else
            {
                numSmeared += std::abs(Green(shore, kSize, x, y) - Green(flat, kSize, x, y)) > 1 ? 1u : 0u;
            }
        }
    }
    std::printf("water ripples at a shore: %u water pixels smeared, %u land pixels changed\n", numSmeared, numLandChanged);
    TEST_ASSERT_EQUAL_UINT32(0u, numSmeared);
    TEST_ASSERT_EQUAL_UINT32(0u, numLandChanged);
}
