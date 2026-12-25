// The water ripples over several frames, alone and with each other Hdr effect, while the game time runs and
// while it stands still, and every effect in one frame, in its order, in the window and in a capture. Tests of
// the std3DBabylonGpuParity group, whose fixture and runner are in std3DBabylonGpuParityTest.cpp.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

#include "../stdRenderBabylonInternal.h"

#include <string_view>

using namespace std3DBabylonTest;
using namespace stdRenderBabylonInternal;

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

    // An Hdr effect after the water ripples.
    struct OtherEffect
    {
        const char* pName;
        void (*pfSet)(bool bOn);
    };

    const OtherEffect aOtherEffects[] = {
        { "contact shadows", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(bOn)); } },
        // The level's too, which need the characters'.
        { "shadows", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(bOn)); } },
        { "ambient occlusion", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(bOn ? 3 : 0)); } },
        { "motion blur", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(bOn ? 3 : 0)); } },
        { "depth of field",
            [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(bOn, bOn, 1.0f)); } },
        { "light shafts", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(bOn ? 3 : 0)); } },
        { "lens flare", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(bOn)); } },
        { "bloom", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(bOn ? 0.5f : 0.0f)); } },
    };

    struct Frame
    {
        float yaw; // degrees about the world's up axis
        float deltaTime;
    };

    // The camera and the time move, then both stand still, then they move again.
    constexpr Frame aFrames[] = { { 75.0f, 0.1f }, { 76.0f, 0.25f }, { 76.0f, 0.0f }, { 78.0f, 0.2f } };
    constexpr size_t kPausedFrame = 2u;

    void DrawRect(uint32_t state, float x0, float y0, float x1, float y1, float eyeDepth, uint32_t color)
    {
        DrawQuad(nullptr, (Std3DRenderState)state, x0, y0, x1, y1,
            SceneDepthForEyeDepth(eyeDepth, kNearPlane, kFarPlane), color);
    }

    // A point of the 128 x 96 scene in rdroid camera space: x right, y forward, z up.
    std::array<float, 3> CameraPoint(float x, float y, float eyeDepth)
    {
        return { (x / 64.0f - 1.0f) * eyeDepth, eyeDepth, (0.75f - y / 64.0f) * eyeDepth };
    }

    // rdCamera's model matrix of a camera that looks 30 degrees down: right, forward and up, then the position.
    std::array<float, 12> CameraMatrix(float yawDegrees)
    {
        const float yaw = yawDegrees * 3.14159265f / 180.0f;
        const float c   = std::cos(yaw);
        const float s   = std::sin(yaw);
        constexpr float kCosPitch = 0.8660254f;
        constexpr float kSinPitch = 0.5f;
        return { c, s, 0.0f, -s * kCosPitch, c * kCosPitch, -kSinPitch, -s * kSinPitch, c * kSinPitch, kCosPitch,
            0.0f, 0.0f, 0.0f };
    }

    // A bright sky over a striped wall, a floor with a box, striped water beside and below the box, and a
    // character that casts a shadow over floor and water.
    void DrawScene()
    {
        DrawRect(0u, 0.0f, 0.0f, 128.0f, 96.0f, 30.0f, 0xFF303848u);
        for ( uint32_t i = 0; i < 8u; ++i )
        {
            const float x = 66.0f + 8.0f * (float)i;
            DrawRect(0u, x, 0.0f, x + 3.0f, 40.0f, 30.0f, (i & 1u) ? 0xFFC09060u : 0xFF80A0C0u);
        }
        DrawRect(STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 48.0f, 34.0f, 28.0f, 0xFFFFFFF0u);
        DrawRect(0u, 0.0f, 40.0f, 128.0f, 96.0f, 0.3f, 0xFF909090u);
        DrawRect(0u, 72.0f, 28.0f, 100.0f, 76.0f, 0.285f, 0xFF708060u);
        for ( uint32_t i = 0; i < 12u; ++i )
        {
            const float x = 10.0f * (float)i;
            DrawRect(STD3D_RS_SURFACE_WATER, x, 62.0f, x + 10.0f, 96.0f, 0.295f, (i & 1u) ? 0xFFA0B0C0u : 0xFF304050u);
        }

        constexpr float kBodyDepth = 0.24f;
        DrawRect(STD3D_RS_SHADOW_CASTER, 44.0f, 44.0f, 60.0f, 58.0f, kBodyDepth, 0xFFCC6040u);
        const std::array<float, 3> aBody[4] = { CameraPoint(44.0f, 58.0f, kBodyDepth),
            CameraPoint(60.0f, 58.0f, kBodyDepth), CameraPoint(60.0f, 44.0f, kBodyDepth),
            CameraPoint(44.0f, 44.0f, kBodyDepth) };
        std3D_AddShadowCasterPolygon(aBody[0].data(), 4u);
    }

    // A level ledge over the character, toward the fixed overhead light, in the world of the first frame.
    void SetLedge()
    {
        const float aLight[3] = { 0.4967f, 0.2868f, 0.8192f }; // 35 degrees from vertical, 30 degrees azimuth
        const std::array<float, 12> camera = CameraMatrix(aFrames[0].yaw);
        const std::array<float, 3> middle  = CameraPoint(52.0f, 51.0f, 0.24f);
        const float aCorners[6][2] = { { 0.0f, -0.2f }, { 0.3f, -0.2f }, { 0.3f, 0.2f }, { 0.0f, -0.2f },
            { 0.3f, 0.2f }, { 0.0f, 0.2f } };
        float aPositions[18];
        for ( size_t i = 0; i < 6u; ++i )
        {
            for ( size_t axis = 0; axis < 3u; ++axis )
            {
                aPositions[i * 3u + axis] = camera[axis] * middle[0] + camera[3u + axis] * middle[1]
                    + camera[6u + axis] * middle[2] + 0.1f * aLight[axis] + camera[axis] * aCorners[i][0];
            }
            aPositions[i * 3u + 0u] -= camera[1] * aCorners[i][1];
            aPositions[i * 3u + 1u] += camera[0] * aCorners[i][1];
        }
        std3D_SetStaticShadowCasters(aPositions, 6u);
    }

    // std3D opened anew on the device of the test, with every effect off.
    void OpenScene()
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        OpenStd3D(kWidth, kHeight);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        for ( const OtherEffect& other : aOtherEffects )
        {
            other.pfSet(false);
        }
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(90.0f, kNearPlane, kFarPlane));
        SetLedge();
    }

    void PresentFrame(const Frame& frame)
    {
        std3D_SetFrameTime(frame.deltaTime);
        std3D_SetFocus(0.3f, false, frame.deltaTime);
        std3D_SetCameraTransform(CameraMatrix(frame.yaw).data(), false);
        std3D_ClearZBuffer();
        RenderScene(DrawScene);
    }

    // Presents and captures aFrames from a new open, with pOther on when it is given.
    std::vector<Image> RenderFrames(bool bWater, const OtherEffect* pOther)
    {
        OpenScene();
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(bWater));
        if ( pOther )
        {
            pOther->pfSet(true);
        }

        std::vector<Image> aImages;
        for ( const Frame& frame : aFrames )
        {
            PresentFrame(frame);
            aImages.push_back(CapturePresented(kWidth, kHeight));
        }
        return aImages;
    }
}

TEST(std3DBabylonGpuParity, WaterRipplesAloneAndWithEachOtherEffect)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    const std::vector<Image> aNothing = RenderFrames(false, nullptr);
    const std::vector<Image> aWater   = RenderFrames(true, nullptr);
    for ( size_t i = 0; i < std::size(aFrames); ++i )
    {
        TEST_ASSERT_TRUE(aWater[i] != aNothing[i]);

        // The scene is the same in every frame, so only the game time changes the picture.
        TEST_ASSERT_TRUE(aNothing[i] == aNothing[0]);
        if ( i > 0u )
        {
            TEST_ASSERT_EQUAL_INT(i == kPausedFrame, aWater[i] == aWater[i - 1u]);
        }
    }

    for ( const OtherEffect& other : aOtherEffects )
    {
        const std::vector<Image> aOther = RenderFrames(false, &other);
        const std::vector<Image> aBoth  = RenderFrames(true, &other);
        for ( size_t i = 0; i < std::size(aFrames); ++i )
        {
            // The camera doesn't move into the first and the paused frame, so nothing is blurred there.
            const bool bOther = std::string_view(other.pName) != "motion blur" || (i > 0u && i != kPausedFrame);
            TEST_ASSERT_EQUAL_INT_MESSAGE(bOther, aBoth[i] != aWater[i], other.pName);
            TEST_ASSERT_TRUE_MESSAGE(aBoth[i] != aOther[i], other.pName);
        }
    }
}

TEST(std3DBabylonGpuParity, EveryEffectRunsInItsOrderInTheWindowAndInACapture)
{
    std3DBabylonGpuTest_pPlatform = babylon::platform::createSdlPlatform();
    if ( !std3DBabylonGpuTest_pPlatform )
    {
        if ( GpuRequired() )
        {
            TEST_FAIL_MESSAGE("no SDL platform (run with SDL_VIDEO_DRIVER=offscreen)");
        }
        TEST_IGNORE_MESSAGE("no SDL platform");
    }
    std3DBabylonGpuTest_pWindow = std3DBabylonGpuTest_pPlatform->createWindow(
        babylon::platform::WindowDesc{ "std3DBabylonTest", { (int)kWidth, (int)kHeight } });
    TEST_ASSERT_NOT_NULL(std3DBabylonGpuTest_pWindow.get());
    UseDevice(CreateGpuDevice(std3DBabylonGpuTest_pWindow.get()));
    if ( !std3DBabylonTest_pDevice )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }
    TEST_ASSERT_TRUE(std3DBabylonTest_pDevice->info().hasSwapchain);

    OpenScene();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(true));
    for ( const OtherEffect& other : aOtherEffects )
    {
        other.pfSet(true);
    }
    TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.8f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));

    // The level's shadows on the characters come before the characters' own.
    const std::vector<std::string_view> aOrder = { "water ripples", "contact shadows", "shadow receive",
        "shadow receive", "ambient occlusion", "motion blur", "depth of field", "light shafts", "lens flare",
        "bloom", "tone map", "SMAA", "sharpening", "vignette", "film grain" };
    const postfx::Chain& chain = stdRenderBabylon_state.pOutput->chain;
    const float aYaws[] = { 75.0f, 76.0f, 78.0f, 77.0f };
    for ( size_t i = 0; i < std::size(aYaws); ++i )
    {
        // RenderScene fails the test for any warning.
        PresentFrame(Frame{ aYaws[i], 0.1f });
        const bool bWindow = chain.lastRun() == aOrder;
        CapturePresented(kWidth, kHeight);
        if ( i > 0u ) // the first frame has no motion
        {
            TEST_ASSERT_TRUE(bWindow);
            TEST_ASSERT_TRUE(chain.lastRun() == aOrder);
        }
    }
}
