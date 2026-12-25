// The std3DBabylonGpuParity suite: the output chain's effects combined, over several frames. With
// J3D_TEST_PIXEL_DUMP_DIR set, the captures of a run before a renderer change can be compared byte for
// byte with those of a run after it. Every case also proves that each effect changes its picture, since
// an effect that silently doesn't run would compare equal.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

using namespace std3DBabylonTest;

TEST_GROUP(std3DBabylonGpuParity);

// The fixture of the std3DBabylonGpu group (std3DBabylonGpuTest.cpp).
void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

TEST_SETUP(std3DBabylonGpuParity)
{
    TEST_std3DBabylonGpu_SETUP();
}

TEST_TEAR_DOWN(std3DBabylonGpuParity)
{
    TEST_std3DBabylonGpu_TEAR_DOWN();
}

namespace
{
    using Image = std::vector<std::byte>;

    // The effects of a run, as bits. The first ten work on the scene, in the order they run (the level
    // shadows on the characters need the character shadows), the last four on the output image.
    enum ParityEffect : uint32_t
    {
        PARITY_WATER             = 1u << 0,
        PARITY_CONTACT_SHADOWS   = 1u << 1,
        PARITY_LEVEL_SHADOWS     = 1u << 2,
        PARITY_CHARACTER_SHADOWS = 1u << 3,
        PARITY_SSAO              = 1u << 4,
        PARITY_MOTION_BLUR       = 1u << 5,
        PARITY_DEPTH_OF_FIELD    = 1u << 6,
        PARITY_LIGHT_SHAFTS      = 1u << 7,
        PARITY_LENS_FLARE        = 1u << 8,
        PARITY_BLOOM             = 1u << 9,
        PARITY_SMAA              = 1u << 10,
        PARITY_SHARPENING        = 1u << 11,
        PARITY_VIGNETTE          = 1u << 12,
        PARITY_FILM_GRAIN        = 1u << 13,
    };

    constexpr uint32_t kNumEffects    = 14u;
    constexpr uint32_t kSceneEffects  = (1u << 10) - 1u;
    constexpr uint32_t kOutputEffects = PARITY_SMAA | PARITY_SHARPENING | PARITY_VIGNETTE | PARITY_FILM_GRAIN;
    constexpr uint32_t kAllEffects    = kSceneEffects | kOutputEffects;

    const char* const apEffectNames[kNumEffects] = { "water ripples", "contact shadows", "level shadows",
        "character shadows", "SSAO", "motion blur", "depth of field", "light shafts", "lens flare", "bloom",
        "SMAA", "sharpening", "vignette", "film grain" };

    constexpr uint32_t kWidth  = 128u;
    constexpr uint32_t kHeight = 96u;

    // The scene planes and the vertical tangent of rdCamera's 90 degree fov (horizontal at 4:3).
    constexpr float kNearPlane = 0.1f;
    constexpr float kFarPlane  = 100.0f;
    constexpr float kTanHalfY  = 0.75f;

    // What changes from frame to frame: the camera, the game time, the focus and the visible sky.
    struct ParityFrame
    {
        float yaw; // degrees about the world's up axis
        float x;
        float y;
        float deltaTime;
        float focus;
        float skyRight; // the sky's right edge in scene units
    };

    constexpr ParityFrame aFrames[] = {
        { 75.0f, 0.000f, 0.000f, 0.016f, 0.30f, 48.0f },
        { 77.0f, 0.004f, 0.002f, 0.020f, 0.40f, 40.0f },
        { 79.5f, 0.008f, 0.003f, 0.033f, 0.45f, 14.0f },
        { 77.5f, 0.011f, 0.001f, 0.016f, 0.35f, 26.0f },
        { 76.0f, 0.013f, 0.004f, 0.025f, 0.30f, 48.0f },
    };

    // The sky goes out of view and comes back, in a step, over several frames and with the game paused.
    constexpr ParityFrame aSkyFrames[] = {
        { 75.0f, 0.000f, 0.000f, 0.016f, 0.30f, 48.0f },
        { 77.0f, 0.004f, 0.002f, 0.050f, 0.40f, 20.0f },
        { 79.5f, 0.008f, 0.003f, 0.100f, 0.45f, 0.0f },
        { 77.5f, 0.011f, 0.001f, 0.033f, 0.35f, 0.0f },
        { 76.0f, 0.013f, 0.004f, 0.050f, 0.30f, 30.0f },
        { 76.0f, 0.013f, 0.004f, 0.000f, 0.30f, 48.0f },
        { 78.0f, 0.010f, 0.002f, 0.250f, 0.30f, 0.0f },
        { 75.0f, 0.006f, 0.001f, 0.016f, 0.30f, 12.0f },
    };

    // One run of the scene from a freshly opened renderer.
    struct ParityRun
    {
        std::span<const ParityFrame> aFrames = ::aFrames;
        std::span<const uint32_t> aEffects; // the effects of each frame, in place of those of the run
        uint32_t numFrames        = 1u;
        uint32_t firstCapture     = 0u; // the frames before it are presented without a capture
        uint32_t numExtraCaptures = 0u; // further captures of each frame before the last
        float renderScale         = 1.0f;
        bool bHud                 = false;
        uint32_t resizeFrame      = 0u; // the frame that starts at kResizedWidth x kResizedHeight, 0 for none
    };

    constexpr uint32_t kResizedWidth  = 160u;
    constexpr uint32_t kResizedHeight = 90u;

    void SetEffects(uint32_t effects)
    {
        const auto isOn = [effects](uint32_t effect) { return (effects & effect) != 0u; };
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(isOn(PARITY_WATER)));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(isOn(PARITY_CONTACT_SHADOWS)));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(isOn(PARITY_CHARACTER_SHADOWS)));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(isOn(PARITY_SSAO) ? 3 : 0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(isOn(PARITY_MOTION_BLUR) ? 3 : 0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, isOn(PARITY_DEPTH_OF_FIELD), 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(isOn(PARITY_LIGHT_SHAFTS) ? 3 : 0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(isOn(PARITY_LENS_FLARE)));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(isOn(PARITY_BLOOM) ? 0.5f : 0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(isOn(PARITY_SMAA)));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(isOn(PARITY_SHARPENING) ? 0.8f : 0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(isOn(PARITY_VIGNETTE)));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(isOn(PARITY_FILM_GRAIN)));

        // The Enhanced default operator, so highlights above 1 still differ in the output.
        StdRenderBabylonToneMap toneMap;
        toneMap.oper = 1u;
        stdRenderBabylon_SetToneMap(toneMap);
    }

    // rdCamera's model matrix of a camera that looks 30 degrees down, so the overhead light falls on
    // the camera-facing surfaces of the scene: right, forward and up, then the position.
    std::array<float, 12> CameraMatrix(const ParityFrame& frame)
    {
        const float yaw = frame.yaw * 3.14159265f / 180.0f;
        const float c   = std::cos(yaw);
        const float s   = std::sin(yaw);
        constexpr float kCosPitch = 0.8660254f;
        constexpr float kSinPitch = 0.5f;
        return { c, s, 0.0f,
            -s * kCosPitch, c * kCosPitch, -kSinPitch,
            -s * kSinPitch, c * kSinPitch, kCosPitch,
            frame.x, frame.y, 0.0f };
    }

    // The scene is laid out in 128 x 96 units that fill the display at any size.
    float ScreenX(float x) { return x * (float)stdRenderBabylon_GetBackBufferWidth() / 128.0f; }
    float ScreenY(float y) { return y * (float)stdRenderBabylon_GetBackBufferHeight() / 96.0f; }

    // A point of the scene in rdroid camera space: x right, y forward, z up.
    std::array<float, 3> CameraPoint(float x, float y, float eyeDepth)
    {
        const float tanHalfX = kTanHalfY * (float)stdRenderBabylon_GetBackBufferWidth()
            / (float)stdRenderBabylon_GetBackBufferHeight();
        return { (x / 64.0f - 1.0f) * tanHalfX * eyeDepth, eyeDepth, (1.0f - y / 48.0f) * kTanHalfY * eyeDepth };
    }

    void DrawRect(uint32_t state, float x0, float y0, float x1, float y1, float eyeDepth, uint32_t color)
    {
        DrawQuad(nullptr, (Std3DRenderState)state, ScreenX(x0), ScreenY(y0), ScreenX(x1), ScreenY(y1),
            SceneDepthForEyeDepth(eyeDepth, kNearPlane, kFarPlane), color);
    }

    // The character: a square in front of the floor, both drawn and casting.
    constexpr float kBodyX0    = 44.0f;
    constexpr float kBodyY0    = 44.0f;
    constexpr float kBodyX1    = 60.0f;
    constexpr float kBodyY1    = 58.0f;
    constexpr float kBodyDepth = 0.24f;

    // A level ledge 0.1 toward the light from the character's middle, for the given camera: its edge
    // shades the character's right half. It stays in the world while the camera moves.
    void SetLedge(const ParityFrame& frame)
    {
        // Toward the fixed overhead light: 35 degrees from vertical, 30 degrees azimuth.
        const float aLight[3] = { 0.4967f, 0.2868f, 0.8192f };
        const std::array<float, 12> camera = CameraMatrix(frame);
        const std::array<float, 3> middle  = CameraPoint(0.5f * (kBodyX0 + kBodyX1), 0.5f * (kBodyY0 + kBodyY1), kBodyDepth);

        float aEdge[3];
        for ( size_t i = 0; i < 3u; ++i )
        {
            aEdge[i] = camera[9u + i] + camera[i] * middle[0] + camera[3u + i] * middle[1] + camera[6u + i] * middle[2]
                + 0.1f * aLight[i];
        }

        // Corners along the camera's right vector (a) and its horizontal normal (b).
        const float aCorners[6][2] = { { 0.0f, -0.2f }, { 0.3f, -0.2f }, { 0.3f, 0.2f }, { 0.0f, -0.2f }, { 0.3f, 0.2f }, { 0.0f, 0.2f } };
        float aPositions[18];
        for ( size_t i = 0; i < 6u; ++i )
        {
            aPositions[i * 3u + 0u] = aEdge[0] + camera[0] * aCorners[i][0] - camera[1] * aCorners[i][1];
            aPositions[i * 3u + 1u] = aEdge[1] + camera[1] * aCorners[i][0] + camera[0] * aCorners[i][1];
            aPositions[i * 3u + 2u] = aEdge[2];
        }
        std3D_SetStaticShadowCasters(aPositions, 6u);
    }

    // A far striped wall and a nearer panel (depth of field), a bright sky (light shafts, lens flare,
    // bloom), a floor with a box just in front of it (contact shadows, SSAO), the character (its shadow
    // and the ledge's), striped water and a dark beam (SMAA). Depths are at the game's scale: the character is 0.24 away.
    void DrawParityScene(const ParityFrame& frame, bool bHud)
    {
        DrawRect(0u, 0.0f, 0.0f, 128.0f, 96.0f, 30.0f, 0xFF303848u);
        for ( uint32_t i = 0; i < 8u; ++i )
        {
            const float x = 66.0f + 8.0f * (float)i;
            DrawRect(0u, x, 0.0f, x + 3.0f, 40.0f, 30.0f, (i & 1u) ? 0xFFC09060u : 0xFF80A0C0u);
        }
        for ( uint32_t i = 0; i < 4u; ++i )
        {
            const float y = 6.0f + 6.0f * (float)i;
            DrawRect(0u, 52.0f, y, 64.0f, y + 3.0f, 5.0f, 0xFFA0A0A0u);
        }
        DrawRect(STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, frame.skyRight, 34.0f, 28.0f, 0xFFFFFFF0u);

        DrawRect(0u, 0.0f, 40.0f, 128.0f, 96.0f, 0.3f, 0xFF909090u);
        DrawRect(0u, 72.0f, 28.0f, 108.0f, 84.0f, 0.285f, 0xFF708060u);
        for ( uint32_t i = 0; i < 6u; ++i )
        {
            const float x = 6.0f * (float)i;
            DrawRect(STD3D_RS_SURFACE_WATER, x, 72.0f, x + 6.0f, 96.0f, 0.295f, (i & 1u) ? 0xFFA0B0C0u : 0xFF304050u);
        }

        // A black slanted beam: its edge stays hard enough for SMAA when a smaller scene is scaled up.
        const float beamDepth = SceneDepthForEyeDepth(0.29f, kNearPlane, kFarPlane);
        StdVertexTL aBeam[3] = { Vertex(ScreenX(114.0f), ScreenY(76.0f), beamDepth, 1.0f, 0xFF000000u),
            Vertex(ScreenX(118.0f), ScreenY(44.0f), beamDepth, 1.0f, 0xFF000000u),
            Vertex(ScreenX(126.0f), ScreenY(76.0f), beamDepth, 1.0f, 0xFF000000u) };
        uint16_t aBeamIndices[3] = { 0u, 1u, 2u };
        std3D_DrawRenderList(nullptr, (Std3DRenderState)0, aBeam, 3u, aBeamIndices, 3u);

        DrawRect(STD3D_RS_SHADOW_CASTER, kBodyX0, kBodyY0, kBodyX1, kBodyY1, kBodyDepth, 0xFFCC6040u);
        const std::array<float, 3> aBody[4] = { CameraPoint(kBodyX0, kBodyY1, kBodyDepth), CameraPoint(kBodyX1, kBodyY1, kBodyDepth),
            CameraPoint(kBodyX1, kBodyY0, kBodyDepth), CameraPoint(kBodyX0, kBodyY0, kBodyDepth) };
        std3D_AddShadowCasterPolygon(aBody[0].data(), 4u);

        if ( bHud )
        {
            std3D_BeginHudLayer();
            DrawRect(0u, 100.0f, 80.0f, 120.0f, 90.0f, 0.25f, 0xFF00FF00u);
            std3D_EndHudLayer();
        }
    }

    // Opens the renderer anew on the device of the test, so no state of an earlier run is left, and
    // renders the run's frames with effects. Returns the captures, one per frame from firstCapture on.
    std::vector<Image> RenderRun(const ParityRun& run, uint32_t effects)
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        OpenStd3D(kWidth, kHeight);
        SetEffects(effects);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(run.renderScale));
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(90.0f, kNearPlane, kFarPlane));
        if ( effects & PARITY_LEVEL_SHADOWS )
        {
            SetLedge(run.aFrames[0]);
        }
        else
        {
            std3D_SetStaticShadowCasters(nullptr, 0u);
        }

        TEST_ASSERT_TRUE(run.numFrames <= run.aFrames.size());
        TEST_ASSERT_TRUE(run.aEffects.empty() || run.numFrames <= run.aEffects.size());
        std::vector<Image> aImages;
        for ( uint32_t i = 0; i < run.numFrames; ++i )
        {
            const ParityFrame& frame = run.aFrames[i];
            if ( !run.aEffects.empty() )
            {
                SetEffects(run.aEffects[i]);
            }
            if ( i > 0u && i == run.resizeFrame )
            {
                stdDisplay_SetDefaultResolution(kResizedWidth, kResizedHeight);
                TEST_ASSERT_EQUAL_INT(0, stdDisplay_SetMode(0u, 0, 1u));
            }

            std3D_SetFrameTime(frame.deltaTime);
            std3D_SetFocus(frame.focus, false, frame.deltaTime);
            std3D_SetCameraTransform(CameraMatrix(frame).data(), false);
            std3D_ClearZBuffer();
            RenderScene([&frame, &run] { DrawParityScene(frame, run.bHud); });
            if ( i < run.firstCapture )
            {
                continue;
            }

            const uint32_t width  = stdRenderBabylon_GetBackBufferWidth();
            const uint32_t height = stdRenderBabylon_GetBackBufferHeight();
            aImages.push_back(CapturePresented(width, height));
            for ( uint32_t extra = 0; extra < run.numExtraCaptures && i + 1u < run.numFrames; ++extra )
            {
                AssertBytes(aImages.back(), CapturePresented(width, height));
            }
        }
        return aImages;
    }

    size_t NumDifferentPixels(const Image& a, const Image& b)
    {
        TEST_ASSERT_EQUAL_size_t(a.size(), b.size());
        size_t numDifferent = 0;
        for ( size_t at = 0; at + 4u <= a.size(); at += 4u )
        {
            numDifferent += std::memcmp(&a[at], &b[at], 4u) != 0 ? 1u : 0u;
        }
        return numDifferent;
    }

    // Every frame from first on differs between the captures with and without the named effect.
    void AssertEffectShows(const char* pName, const std::vector<Image>& aOn, const std::vector<Image>& aOff, size_t first = 0)
    {
        TEST_ASSERT_EQUAL_size_t(aOn.size(), aOff.size());
        TEST_ASSERT_TRUE(first < aOn.size());
        std::printf("parity: %s changes", pName);
        for ( size_t i = first; i < aOn.size(); ++i )
        {
            const size_t numDifferent = NumDifferentPixels(aOn[i], aOff[i]);
            char aMessage[96];
            std::snprintf(aMessage, sizeof(aMessage), "%s changes nothing in capture %zu", pName, i);
            TEST_ASSERT_TRUE_MESSAGE(numDifferent > 0u, aMessage);
            std::printf(" %zu", numDifferent);
        }
        std::printf(" pixels\n");
    }

    // Proves that each of effects changes every capture of the run: aOn holds the run's captures with
    // all of them on, and the run is repeated once without each effect.
    void AssertEveryEffectShows(const ParityRun& run, uint32_t effects, const std::vector<Image>& aOn)
    {
        for ( uint32_t i = 0; i < kNumEffects; ++i )
        {
            const uint32_t effect = 1u << i;
            if ( !(effects & effect) || effect == PARITY_CHARACTER_SHADOWS )
            {
                continue;
            }

            // The first frame after opening has no previous camera, so it is never blurred.
            const size_t first = effect == PARITY_MOTION_BLUR && run.firstCapture == 0u ? 1u : 0u;
            AssertEffectShows(apEffectNames[i], aOn, RenderRun(run, effects & ~effect), first);
        }

        // The character shadows also carry the level shadows and keep the contact shadows off the
        // character. Without those two only their own darkening is left to tell the pictures apart.
        const uint32_t others = effects & ~(PARITY_LEVEL_SHADOWS | PARITY_CONTACT_SHADOWS);
        AssertEffectShows("character shadows", RenderRun(run, others), RenderRun(run, others & ~PARITY_CHARACTER_SHADOWS));
    }
}

TEST(std3DBabylonGpuParity, ParityAllSceneEffectsOverFiveFrames)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    ParityRun run;
    run.numFrames = 5u;
    const std::vector<Image> aOn = RenderRun(run, kSceneEffects);
    TEST_ASSERT_EQUAL_size_t(5u, aOn.size());
    for ( size_t i = 1; i < aOn.size(); ++i )
    {
        TEST_ASSERT_TRUE(aOn[i] != aOn[i - 1u]);
    }
    AssertEveryEffectShows(run, kSceneEffects, aOn);
}

TEST(std3DBabylonGpuParity, ParityEveryCombinationOfTheOutputEffects)
{
    if ( !OpenGpuStd3D(64u, 48u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    // One presented frame with straight, thin and slanted edges in mid tones.
    SetEffects(0u);
    std3D_SetFrameTime(0.016f);
    RenderScene([]
    {
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 64.0f, 48.0f, 0.9f, 0xFF505860u);
        DrawQuad(nullptr, (Std3DRenderState)0, 6.0f, 6.0f, 26.0f, 20.0f, 0.8f, 0xFFB09070u);
        DrawQuad(nullptr, (Std3DRenderState)0, 40.0f, 4.0f, 41.0f, 44.0f, 0.8f, 0xFFD0D0D0u);
        StdVertexTL aVerts[3] = { Vertex(10.0f, 44.0f, 0.7f, 1.0f, 0xFFC0B040u),
            Vertex(60.0f, 30.0f, 0.7f, 1.0f, 0xFF4080C0u), Vertex(34.0f, 16.0f, 0.7f, 1.0f, 0xFFA0C0A0u) };
        uint16_t aIndices[3] = { 0u, 1u, 2u };
        std3D_DrawRenderList(nullptr, (Std3DRenderState)0, aVerts, 3u, aIndices, 3u);
    });

    std::array<Image, 16> aImages;
    for ( uint32_t combination = 0; combination < 16u; ++combination )
    {
        SetEffects(combination * PARITY_SMAA);
        aImages[combination] = CapturePresented(64u, 48u);
    }

    // Each effect shows in all eight combinations of the other three.
    for ( uint32_t bit = 0; bit < 4u; ++bit )
    {
        std::vector<Image> aOn;
        std::vector<Image> aOff;
        for ( uint32_t combination = 0; combination < 16u; ++combination )
        {
            ((combination >> bit) & 1u ? aOn : aOff).push_back(aImages[combination]);
        }
        AssertEffectShows(apEffectNames[10u + bit], aOn, aOff);
    }
}

TEST(std3DBabylonGpuParity, ParityEverythingOnWithTheHudAtTwoRenderScales)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    const float aScales[2] = { 0.5f, 1.0f };
    std::vector<Image> aByScale[2];
    for ( size_t i = 0; i < 2u; ++i )
    {
        ParityRun run;
        run.numFrames   = 3u;
        run.renderScale = aScales[i];
        run.bHud        = true;
        aByScale[i]     = RenderRun(run, kAllEffects);
        TEST_ASSERT_EQUAL_UINT32((uint32_t)std::lround((float)kWidth * aScales[i]), stdRenderBabylon_GetRenderWidth());
        AssertEveryEffectShows(run, kAllEffects, aByScale[i]);

        // The HUD layer is drawn, and no effect touches it.
        for ( const Image& image : aByScale[i] )
        {
            const size_t at = (85u * kWidth + 110u) * 4u;
            TEST_ASSERT_EQUAL_HEX8(0x00, (uint8_t)image[at + 0u]);
            TEST_ASSERT_EQUAL_HEX8(0xFF, (uint8_t)image[at + 1u]);
            TEST_ASSERT_EQUAL_HEX8(0x00, (uint8_t)image[at + 2u]);
        }
    }
    AssertEffectShows("render scale", aByScale[1], aByScale[0]);
}

TEST(std3DBabylonGpuParity, ParityACaptureAdvancesNoEffect)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    // Three captures of each of the first three frames, which RenderRun requires to be equal.
    ParityRun often;
    often.numFrames        = 4u;
    often.numExtraCaptures = 2u;
    const std::vector<Image> aOften = RenderRun(often, kAllEffects);
    TEST_ASSERT_EQUAL_size_t(4u, aOften.size());

    // The last frame is the one of a run that captured nothing before it.
    ParityRun once;
    once.numFrames    = 4u;
    once.firstCapture = 3u;
    const std::vector<Image> aOnce = RenderRun(once, kAllEffects);
    TEST_ASSERT_EQUAL_size_t(1u, aOnce.size());
    AssertBytes(aOnce[0], aOften[3]);
    AssertEveryEffectShows(once, kAllEffects, aOnce);
}

TEST(std3DBabylonGpuParity, ParityEverythingOnAcrossABackBufferResize)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    ParityRun run;
    run.numFrames   = 4u;
    run.resizeFrame = 2u;
    const std::vector<Image> aOn = RenderRun(run, kAllEffects);
    TEST_ASSERT_EQUAL_size_t(4u, aOn.size());
    TEST_ASSERT_EQUAL_size_t((size_t)kWidth * kHeight * 4u, aOn[1].size());
    TEST_ASSERT_EQUAL_size_t((size_t)kResizedWidth * kResizedHeight * 4u, aOn[2].size());
    AssertEveryEffectShows(run, kAllEffects, aOn);
}

TEST(std3DBabylonGpuParity, ParityLightShaftsAndLensFlareWhileTheSkyComesAndGoes)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    constexpr uint32_t kBoth = PARITY_LIGHT_SHAFTS | PARITY_LENS_FLARE;
    ParityRun run;
    run.aFrames   = aSkyFrames;
    run.numFrames = (uint32_t)std::size(aSkyFrames);
    const std::vector<Image> aOff = RenderRun(run, 0u);

    // Each frame with a sky shows the effects that are on, and none without one does.
    const auto check = [&run, &aOff](uint32_t effects)
    {
        const std::vector<Image> aImages = RenderRun(run, effects);
        for ( size_t i = 0; i < aImages.size(); ++i )
        {
            const uint32_t on = run.aEffects.empty() ? effects : run.aEffects[i];
            char aMessage[64];
            std::snprintf(aMessage, sizeof(aMessage), "effects 0x%x, frame %zu", on, i);
            TEST_ASSERT_EQUAL_INT_MESSAGE(on != 0u && aSkyFrames[i].skyRight > 0.0f,
                NumDifferentPixels(aImages[i], aOff[i]) > 0u, aMessage);
        }
    };
    check(PARITY_LIGHT_SHAFTS);
    check(PARITY_LENS_FLARE);
    check(kBoth);

    // Each option switched on and off, alone, together and in either order.
    const uint32_t aSwitched[] = { PARITY_LIGHT_SHAFTS, kBoth, PARITY_LENS_FLARE, 0u, PARITY_LENS_FLARE, kBoth, 0u,
        PARITY_LIGHT_SHAFTS };
    run.aEffects = aSwitched;
    check(0u);
}

TEST_GROUP_RUNNER(std3DBabylonGpuParity)
{
    RUN_TEST_CASE(std3DBabylonGpuParity, ParityAllSceneEffectsOverFiveFrames);
    RUN_TEST_CASE(std3DBabylonGpuParity, ParityEveryCombinationOfTheOutputEffects);
    RUN_TEST_CASE(std3DBabylonGpuParity, ParityEverythingOnWithTheHudAtTwoRenderScales);
    RUN_TEST_CASE(std3DBabylonGpuParity, ParityACaptureAdvancesNoEffect);
    RUN_TEST_CASE(std3DBabylonGpuParity, ParityEverythingOnAcrossABackBufferResize);
    RUN_TEST_CASE(std3DBabylonGpuParity, ParityLightShaftsAndLensFlareWhileTheSkyComesAndGoes);
    RUN_TEST_CASE(std3DBabylonGpuParity, MotionBlurFollowsTheCameraFromFrameToFrame);
    RUN_TEST_CASE(std3DBabylonGpuParity, DepthOfFieldFollowsTheFocusOverSeveralFrames);
    RUN_TEST_CASE(std3DBabylonGpuParity, EachDepthOfFieldRowBlursOnlyItsOwnCamera);
    RUN_TEST_CASE(std3DBabylonGpuParity, ASharpSkyStaysOutOfTheDepthOfField);
    RUN_TEST_CASE(std3DBabylonGpuParity, MotionBlurAndDepthOfFieldRunWithTheEffectsAfterThem);
    RUN_TEST_CASE(std3DBabylonGpuParity, OcclusionAtEveryLevelAndScaleOnNearAndFarGeometry);
    RUN_TEST_CASE(std3DBabylonGpuParity, OcclusionKeepsNothingFromTheFrameBefore);
    RUN_TEST_CASE(std3DBabylonGpuParity, OcclusionRunsWithMotionBlurAndDepthOfFieldWhileTheCameraMoves);
    RUN_TEST_CASE(std3DBabylonGpuParity, ContactShadowHistoryFollowsMovingFramesAndEndsWithACut);
    RUN_TEST_CASE(std3DBabylonGpuParity, ContactShadowHistoryEndsWithTheOptionAndTheBackBufferButNotWithACapture);
    RUN_TEST_CASE(std3DBabylonGpuParity, CharacterAndLevelShadowsFollowCastersThatComeAndGo);
    RUN_TEST_CASE(std3DBabylonGpuParity, EveryCombinationOfTheShadowsWithAndWithoutOcclusion);
    RUN_TEST_CASE(std3DBabylonGpuParity, TheCasterMaskKeepsContactShadowsOffCharactersOnlyInFramesThatRecordedIt);
    RUN_TEST_CASE(std3DBabylonGpuParity, WaterRipplesAloneAndWithEachOtherEffect);
    RUN_TEST_CASE(std3DBabylonGpuParity, EveryEffectRunsInItsOrderInTheWindowAndInACapture);
}
