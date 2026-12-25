// The ambient occlusion at every level and render scale, on near and far geometry, and together with motion
// blur and depth of field while the camera moves. Tests of the std3DBabylonGpuParity group, whose fixture and
// runner are in std3DBabylonGpuParityTest.cpp.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

using namespace std3DBabylonTest;

TEST_GROUP(std3DBabylonGpuParity);

void TEST_std3DBabylonGpuParity_SETUP(void);
void TEST_std3DBabylonGpuParity_TEAR_DOWN(void);

namespace
{
    using Image = std::vector<std::byte>;

    constexpr uint32_t kWidth  = 128u;
    constexpr uint32_t kHeight = 96u;
    constexpr float kNearPlane = 0.1f;
    constexpr float kFarPlane  = 100.0f;
    constexpr float kFrameTime = 0.016f;
    constexpr int kNumLevels   = 4;

    struct Options
    {
        int occlusion      = 0;
        int motionBlur     = 0;
        bool bDepthOfField = false;
        bool bRest         = false; // the light shafts, the lens flare and the bloom
        float renderScale  = 1.0f;
    };

    // A freshly opened renderer on the device of the test with nothing but options on.
    void OpenWith(const Options& options, uint32_t width = kWidth, uint32_t height = kHeight)
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        OpenStd3D(width, height);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(options.occlusion));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(options.motionBlur));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, options.bDepthOfField, 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(options.bRest ? 3 : 0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(options.bRest));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(options.bRest ? 0.5f : 0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(options.renderScale));
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(75.0f, kNearPlane, kFarPlane));
    }

    // A rectangle in units of 1/128 of the display's width and 1/96 of its height.
    void DrawRect(uint32_t state, float x0, float y0, float x1, float y1, float sceneDepth, uint32_t color)
    {
        const float scaleX = (float)stdRenderBabylon_GetBackBufferWidth() / 128.0f;
        const float scaleY = (float)stdRenderBabylon_GetBackBufferHeight() / 96.0f;
        DrawQuad(nullptr, (Std3DRenderState)state, x0 * scaleX, y0 * scaleY, x1 * scaleX, y1 * scaleY, sceneDepth, color);
    }

    float Depth(float eyeDepth)
    {
        return SceneDepthForEyeDepth(eyeDepth, kNearPlane, kFarPlane);
    }

    // Steps of 0.02, less than the smallest radius reaches, at the distance of the game's character (y above 48)
    // and five times as far (below), a far wall, a sky and a first-person overlay in front of the near step.
    // Presents it and returns the captured frame.
    Image Present()
    {
        RenderScene([]
        {
            DrawRect(0u, 0.0f, 0.0f, 128.0f, 96.0f, Depth(30.0f), 0xFF705030u);
            DrawRect(STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 40.0f, 32.0f, Depth(28.0f), 0xFFF0F8FFu);
            DrawRect(0u, 48.0f, 8.0f, 88.0f, 44.0f, Depth(1.00f), 0xFFA0A0A0u);
            DrawRect(0u, 88.0f, 8.0f, 120.0f, 44.0f, Depth(1.02f), 0xFFA0A0A0u);
            DrawRect(0u, 0.0f, 48.0f, 64.0f, 96.0f, Depth(0.20f), 0xFFA0A0A0u);
            DrawRect(0u, 64.0f, 48.0f, 128.0f, 96.0f, Depth(0.22f), 0xFFA0A0A0u);
            DrawRect(0u, 56.0f, 76.0f, 80.0f, 96.0f, 0.05f, 0xFFE0C0A0u);
        });
        return CapturePresented(stdRenderBabylon_GetBackBufferWidth(), stdRenderBabylon_GetBackBufferHeight());
    }

    void SetCamera(float yawDegrees, float x)
    {
        const float yaw = yawDegrees * 3.14159265f / 180.0f;
        const float aMatrix[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
            0.0f, 0.0f, 1.0f, x, 0.0f, 0.0f };
        std3D_SetCameraTransform(aMatrix, false);
    }

    // Presents with a camera that turns, moves by the frame and changes the focus, numFrames times.
    std::vector<Image> PresentTurning(const Options& options, uint32_t numFrames)
    {
        OpenWith(options);
        std::vector<Image> aImages;
        for ( uint32_t i = 0; i < numFrames; ++i )
        {
            std3D_SetFrameTime(kFrameTime);
            std3D_SetFocus(0.2f + 0.02f * (float)i, false, kFrameTime);
            SetCamera(3.0f * (float)i, 0.002f * (float)(i * i));
            aImages.push_back(Present());
        }
        return aImages;
    }

    // The mean of a rectangle of a kWidth x kHeight capture.
    float Mean(const Image& image, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)
    {
        return SsaoMeanBrightness(image, kWidth, x0, y0, x1, y1);
    }
}

TEST(std3DBabylonGpuParity, OcclusionAtEveryLevelAndScaleOnNearAndFarGeometry)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    // The odd size and the smaller scale make the half-size targets round up.
    struct Size
    {
        uint32_t width;
        uint32_t height;
        float renderScale;
    };
    const Size aSizes[] = { { kWidth, kHeight, 1.0f }, { kWidth, kHeight, 0.75f }, { 131u, 97u, 1.0f },
        { 131u, 97u, 0.75f }, { kWidth, kHeight, 1.5f } };
    for ( const Size& size : aSizes )
    {
        std::array<Image, kNumLevels> aByLevel;
        for ( int level = 0; level < kNumLevels; ++level )
        {
            Options options;
            options.occlusion   = level;
            options.renderScale = size.renderScale;
            OpenWith(options, size.width, size.height);
            aByLevel[level] = Present();
            for ( int other = 0; other < level; ++other )
            {
                char aMessage[96];
                std::snprintf(aMessage, sizeof(aMessage), "%ux%u at %g: levels %d and %d look the same", size.width,
                    size.height, (double)size.renderScale, other, level);
                TEST_ASSERT_TRUE_MESSAGE(aByLevel[level] != aByLevel[other], aMessage);
            }
        }
        if ( size.width != kWidth || size.renderScale != 1.0f )
        {
            continue;
        }

        for ( int level = 1; level < kNumLevels; ++level )
        {
            // Darker beside the near step and beside the far one, on the farther side.
            TEST_ASSERT_TRUE(Mean(aByLevel[level], 65u, 50u, 69u, 74u) < Mean(aByLevel[0], 65u, 50u, 69u, 74u));
            TEST_ASSERT_TRUE(Mean(aByLevel[level], 88u, 12u, 90u, 40u) < Mean(aByLevel[0], 88u, 12u, 90u, 40u));
            // The sky and the overlay, inside its edge, keep every byte.
            for ( uint32_t y = 0; y < kHeight; ++y )
            {
                for ( uint32_t x = 0; x < kWidth; ++x )
                {
                    const bool bSky     = x < 40u && y < 32u;
                    const bool bOverlay = x >= 58u && x < 78u && y >= 78u;
                    if ( bSky || bOverlay )
                    {
                        const size_t at = ((size_t)y * kWidth + x) * 4u;
                        TEST_ASSERT_EQUAL_MEMORY(&aByLevel[0][at], &aByLevel[level][at], 4u);
                    }
                }
            }
        }
    }
}

TEST(std3DBabylonGpuParity, OcclusionKeepsNothingFromTheFrameBefore)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    std::array<Image, kNumLevels> aFirst;
    for ( int level = 0; level < kNumLevels; ++level )
    {
        Options options;
        options.occlusion = level;
        OpenWith(options);
        aFirst[level] = Present();
    }

    // Whatever level the frames before had, and whether they moved, a frame looks as one on its own.
    OpenWith({});
    float yaw = 0.0f;
    for ( const int level : { 0, 1, 3, 0, 2, 2, 1, 0, 3, 3 } )
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(level));
        TEST_ASSERT_EQUAL_INT(level, stdRenderBabylon_GetSsao());
        std3D_SetFrameTime(kFrameTime);
        SetCamera(yaw, 0.0f);
        yaw += 5.0f;
        TEST_ASSERT_TRUE(Present() == aFirst[level]);
    }
}

TEST(std3DBabylonGpuParity, OcclusionRunsWithMotionBlurAndDepthOfFieldWhileTheCameraMoves)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    for ( const float scale : { 1.0f, 0.75f } )
    {
        for ( const bool bRest : { false, true } )
        {
            Options options;
            options.occlusion     = bRest ? 1 : 3;
            options.motionBlur    = 3;
            options.bDepthOfField = true;
            options.bRest         = bRest;
            options.renderScale   = scale;
            const std::vector<Image> aOn = PresentTurning(options, 4u);

            // Each effect left out changes every frame, but the motion blur not the first one.
            const auto assertShows = [&aOn](const Options& without, const char* pName, size_t first)
            {
                const std::vector<Image> aOff = PresentTurning(without, 4u);
                for ( size_t i = 0; i < aOn.size(); ++i )
                {
                    TEST_ASSERT_EQUAL_INT_MESSAGE(i >= first, aOn[i] != aOff[i], pName);
                }
            };
            Options without   = options;
            without.occlusion = 0;
            assertShows(without, "ambient occlusion", 0u);
            without            = options;
            without.motionBlur = 0;
            assertShows(without, "motion blur", 1u);
            without               = options;
            without.bDepthOfField = false;
            assertShows(without, "depth of field", 0u);
        }
    }
}
