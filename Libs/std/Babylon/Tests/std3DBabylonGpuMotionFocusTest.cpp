// Motion blur and depth of field over several frames, each following the camera and the focus the game gave
// it, and both together with the effects after them. Tests of the std3DBabylonGpuParity group, whose fixture
// and runner are in std3DBabylonGpuParityTest.cpp.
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

    struct Options
    {
        int motionBlur    = 0;
        bool bCutscenes   = false; // the depth-of-field rows
        bool bGameplay    = false;
        float dofStrength = 1.0f;
        int lightShafts   = 0;
        bool bLensFlare   = false;
        float bloom       = 0.0f;
        float renderScale = 1.0f;
    };

    // A freshly opened renderer on the device of the test with nothing but options on.
    void OpenWith(const Options& options)
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        OpenStd3D(kWidth, kHeight);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(options.motionBlur));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(options.bCutscenes, options.bGameplay,
            options.dofStrength));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(options.lightShafts));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(options.bLensFlare));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(options.bloom));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(options.renderScale));
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(90.0f, kNearPlane, kFarPlane));
    }

    void SetCamera(float yawDegrees, float x, bool bCut)
    {
        const float yaw = yawDegrees * 3.14159265f / 180.0f;
        const float aMatrix[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
            0.0f, 0.0f, 1.0f, x, 0.0f, 0.0f };
        std3D_SetCameraTransform(aMatrix, bCut);
    }

    void DrawStripes(float x0, float y0, float x1, float y1, float eyeDepth, uint32_t color, uint32_t otherColor)
    {
        const float z = SceneDepthForEyeDepth(eyeDepth, kNearPlane, kFarPlane);
        for ( float x = x0; x < x1; x += 4.0f )
        {
            const bool bOther = ((int)(x - x0) / 4) % 2 != 0;
            DrawQuad(nullptr, (Std3DRenderState)0, x, y0, x + 4.0f, y1, z, bOther ? otherColor : color);
        }
    }

    // A bright sky and stripes at four depths, so a change of the focus or the camera shows in a frame.
    // Presents it and returns the captured frame.
    Image Present()
    {
        RenderScene([]
        {
            DrawStripes(0.0f, 0.0f, 128.0f, 96.0f, 40.0f, 0xFF303848u, 0xFFC09060u);
            DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 48.0f, 32.0f,
                SceneDepthForEyeDepth(35.0f, kNearPlane, kFarPlane), 0xFFFFFFF0u);
            DrawStripes(64.0f, 16.0f, 128.0f, 48.0f, 8.0f, 0xFF204020u, 0xFFA0D0A0u);
            DrawStripes(0.0f, 48.0f, 64.0f, 96.0f, 3.0f, 0xFF402020u, 0xFFD0A0A0u);
            DrawStripes(72.0f, 56.0f, 112.0f, 96.0f, 0.5f, 0xFF202040u, 0xFFA0A0D0u);
        });
        return CapturePresented(kWidth, kHeight);
    }

    // Presents with a camera that turns, moves by the frame and holds the focus, numFrames times.
    std::vector<Image> PresentTurning(const Options& options, uint32_t numFrames)
    {
        OpenWith(options);
        std::vector<Image> aImages;
        for ( uint32_t i = 0; i < numFrames; ++i )
        {
            std3D_SetFrameTime(kFrameTime);
            std3D_SetFocus(0.4f + 0.2f * (float)i, false, kFrameTime);
            SetCamera(3.0f * (float)i, 0.05f * (float)(i * i), false);
            aImages.push_back(Present());
        }
        return aImages;
    }
}

TEST(std3DBabylonGpuParity, MotionBlurFollowsTheCameraFromFrameToFrame)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    // One camera frame. The scene is the same in each, so only a blurred one differs from the crisp one.
    struct CameraFrame
    {
        const char* pName;
        float yaw;
        float x;
        float deltaTime;
        bool bCut;
        int newLevel; // set before the frame, -1 leaves the option alone
        bool bBlurred;
    };
    const CameraFrame aFrames[] = {
        { "first", 0.0f, 0.0f, kFrameTime, false, -1, false },
        { "moving", 4.0f, 0.1f, kFrameTime, false, -1, true },
        { "moving on", 9.0f, 0.3f, kFrameTime, false, -1, true },
        { "cut", 14.0f, 0.4f, kFrameTime, true, -1, false },
        { "after the cut", 18.0f, 0.4f, kFrameTime, false, -1, true },
        { "teleport", 21.0f, 30.0f, kFrameTime, false, -1, false },
        { "after the teleport", 24.0f, 30.1f, kFrameTime, false, -1, true },
        { "fast turn below the limit", 68.0f, 30.1f, kFrameTime, false, -1, true },
        { "turn above the limit", 114.0f, 30.1f, kFrameTime, false, -1, false },
        { "after the turn", 110.0f, 30.0f, kFrameTime, false, -1, true },
        { "paused", 106.0f, 30.0f, 0.0f, false, -1, false },
        { "resumed", 102.0f, 30.0f, kFrameTime, false, -1, true },
        { "lower level", 98.0f, 30.0f, kFrameTime, false, 1, false },
        { "after the level", 92.0f, 30.0f, kFrameTime, false, -1, true },
        { "at rest", 92.0f, 30.0f, kFrameTime, false, -1, false },
        { "off", 88.0f, 30.0f, kFrameTime, false, 0, false },
        { "on again", 84.0f, 30.0f, kFrameTime, false, 2, false },
        { "after on", 80.0f, 30.0f, kFrameTime, false, -1, true },
    };

    OpenWith({});
    const Image crisp = Present();
    Options options;
    options.motionBlur = 3;
    OpenWith(options);
    Image last;
    for ( const CameraFrame& frame : aFrames )
    {
        if ( frame.newLevel >= 0 )
        {
            TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(frame.newLevel));
        }
        std3D_SetFrameTime(frame.deltaTime);
        SetCamera(frame.yaw, frame.x, frame.bCut);
        last = Present();
        TEST_ASSERT_EQUAL_INT_MESSAGE(frame.bBlurred, last != crisp, frame.pName);
    }

    // A present without a new camera keeps the motion of the last one.
    TEST_ASSERT_TRUE(Present() == last);
}

TEST(std3DBabylonGpuParity, DepthOfFieldFollowsTheFocusOverSeveralFrames)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    for ( const bool bCutscene : { false, true } )
    {
        Options options;
        options.bCutscenes = true;
        options.bGameplay  = true;
        OpenWith({});
        const Image crisp = Present();
        OpenWith(options);
        TEST_ASSERT_TRUE(Present() == crisp); // no focus yet

        // The first focus counts at once. A new one takes several frames, unless no game time passes.
        std3D_SetFocus(0.5f, bCutscene, kFrameTime);
        Image last = Present();
        TEST_ASSERT_FALSE(last == crisp);
        for ( int frame = 0; frame < 4; ++frame )
        {
            std3D_SetFocus(3.0f, bCutscene, 2.0f * kFrameTime);
            const Image image = Present();
            TEST_ASSERT_FALSE(image == last);
            last = image;
        }
        TEST_ASSERT_TRUE(stdRenderBabylon_GetFocusDistance() < 2.99f);
        TEST_ASSERT_TRUE(Present() == last); // a present without a new focus keeps it

        std3D_SetFocus(3.0f, bCutscene, 0.0f);
        const Image snapped = Present();
        TEST_ASSERT_FALSE(snapped == last);
        TEST_ASSERT_EQUAL_FLOAT(3.0f, stdRenderBabylon_GetFocusDistance());
        std3D_SetFocus(3.0f, bCutscene, kFrameTime);
        TEST_ASSERT_TRUE(Present() == snapped);
    }
}

TEST(std3DBabylonGpuParity, EachDepthOfFieldRowBlursOnlyItsOwnCamera)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    OpenWith({});
    const Image crisp = Present();
    for ( uint32_t rows = 0; rows < 4u; ++rows )
    {
        Options options;
        options.bCutscenes = (rows & 1u) != 0;
        options.bGameplay  = (rows & 2u) != 0;
        for ( const float strength : { 0.5f, 2.0f } )
        {
            options.dofStrength = strength;
            OpenWith(options);
            for ( const bool bCutscene : { false, true, false } )
            {
                std3D_SetFocus(0.5f, bCutscene, 0.0f);
                char aMessage[64];
                std::snprintf(aMessage, sizeof(aMessage), "rows %u, cutscene %d", rows, bCutscene);
                TEST_ASSERT_EQUAL_INT_MESSAGE(bCutscene ? options.bCutscenes : options.bGameplay,
                    Present() != crisp, aMessage);
            }
        }
    }
}

TEST(std3DBabylonGpuParity, ASharpSkyStaysOutOfTheDepthOfField)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    // The upper half is a sky with bright dots at the depth the game draws it and a post in focus, the lower
    // half far ground. The blur reaches 12 pixels at strength 1, so the sky above kSharpRows is sharp.
    const uint32_t kSkyRows   = kHeight / 2u;
    const uint32_t kSharpRows = kSkyRows - 13u;
    const auto present = []
    {
        RenderScene([]
        {
            constexpr float kSkyDepth = 0.99996948f;
            DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 128.0f, 48.0f, kSkyDepth, 0xFF101830u);
            for ( float x = 10.0f; x < 120.0f; x += 12.0f )
            {
                DrawQuad(nullptr, STD3D_RS_ZWRITE_DISABLED, x, 20.0f, x + 2.0f, 22.0f, kSkyDepth, 0xFFE0E0E0u);
            }
            DrawQuad(nullptr, (Std3DRenderState)0, 60.0f, 4.0f, 66.0f, 48.0f,
                SceneDepthForEyeDepth(0.5f, kNearPlane, kFarPlane), 0xFF806040u);
            DrawStripes(0.0f, 48.0f, 128.0f, 96.0f, 60.0f, 0xFF303848u, 0xFFC09060u);
        });
        return CapturePresented(kWidth, kHeight);
    };
    const auto rowsAreEqual = [](const Image& a, const Image& b, uint32_t first, uint32_t last)
    {
        const size_t rowSize = a.size() / kHeight;
        return a.size() == b.size()
            && std::equal(a.begin() + (std::ptrdiff_t)(first * rowSize), a.begin() + (std::ptrdiff_t)(last * rowSize),
                b.begin() + (std::ptrdiff_t)(first * rowSize));
    };

    OpenWith({});
    const Image crisp = present();
    std3D_SetSharpSky(true);
    TEST_ASSERT_TRUE(present() == crisp); // nothing without the depth of field

    Options options;
    options.bCutscenes = true;
    options.bGameplay  = true;
    for ( const bool bCutscene : { false, true } )
    {
        OpenWith(options);
        TEST_ASSERT_FALSE(stdRenderBabylon_GetSharpSky()); // off after opening
        std3D_SetFocus(0.5f, bCutscene, 0.0f);
        const Image blurred = present();
        TEST_ASSERT_FALSE(rowsAreEqual(blurred, crisp, 0u, kSharpRows));

        std3D_SetSharpSky(true);
        const Image sharp = present();
        TEST_ASSERT_TRUE(rowsAreEqual(sharp, crisp, 0u, kSharpRows)); // beside the post too
        TEST_ASSERT_FALSE(rowsAreEqual(sharp, crisp, kSharpRows, kSkyRows));
        TEST_ASSERT_TRUE(rowsAreEqual(sharp, blurred, kSkyRows - 1u, kSkyRows)); // the soft edge of the ground
        TEST_ASSERT_FALSE(rowsAreEqual(sharp, crisp, kSkyRows, kHeight));
        TEST_ASSERT_TRUE(rowsAreEqual(sharp, blurred, kSkyRows, kHeight));

        std3D_SetSharpSky(false);
        TEST_ASSERT_TRUE(present() == blurred);
    }
}

TEST(std3DBabylonGpuParity, MotionBlurAndDepthOfFieldRunWithTheEffectsAfterThem)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    for ( const float scale : { 1.0f, 0.75f, 1.5f } )
    {
        Options options;
        options.motionBlur  = 3;
        options.bGameplay   = true;
        options.lightShafts = 3;
        options.bLensFlare  = true;
        options.bloom       = 0.5f;
        options.renderScale = scale;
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
        Options without    = options;
        without.motionBlur = 0;
        assertShows(without, "motion blur", 1u);
        without           = options;
        without.bGameplay = false;
        assertShows(without, "depth of field", 0u);
        without             = options;
        without.lightShafts = 0;
        assertShows(without, "light shafts", 0u);
        without            = options;
        without.bLensFlare = false;
        assertShows(without, "lens flare", 0u);
        without       = options;
        without.bloom = 0.0f;
        assertShows(without, "bloom", 0u);
    }
}
