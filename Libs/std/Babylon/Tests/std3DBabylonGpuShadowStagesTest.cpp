// The contact shadows, the level shadows and the character shadows over several frames: the contact shadows'
// history, casters that come and go, every combination of the three with and without ambient occlusion, and the
// caster mask. Tests of the std3DBabylonGpuParity group, whose fixture and runner are in
// std3DBabylonGpuParityTest.cpp.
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
    constexpr float kTanHalfY  = 0.75f; // of rdCamera's 90 degree fov, which is horizontal at 4:3
    constexpr float kFrameTime = 0.016f;

    struct Options
    {
        bool bContact     = false;
        bool bLevel       = false; // needs the character shadows to show
        bool bCharacter   = false;
        int occlusion     = 0;
        float renderScale = 1.0f;
    };

    // One frame: the camera, what is in the scene, and what happens before it.
    struct Frame
    {
        float yaw         = 75.0f; // degrees about the world's up axis
        float x           = 0.0f;
        float deltaTime   = kFrameTime;
        float boxLeft     = 72.0f; // the left edge of the box whose contact shadow falls on the floor beside it
        bool bCut         = false;
        bool bCaster      = true;  // the character is submitted as a caster, not only drawn
        bool bCapture     = true;  // the frame is captured, and not only presented
    };

    void SetContact(bool bOn)
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(bOn));
    }

    // rdCamera's model matrix of a camera that looks 30 degrees down, so the overhead light falls on the
    // camera-facing surfaces: right, forward and up, then the position.
    std::array<float, 12> CameraMatrix(float yawDegrees, float x)
    {
        const float yaw = yawDegrees * 3.14159265f / 180.0f;
        const float c   = std::cos(yaw);
        const float s   = std::sin(yaw);
        constexpr float kCosPitch = 0.8660254f;
        constexpr float kSinPitch = 0.5f;
        return { c, s, 0.0f, -s * kCosPitch, c * kCosPitch, -kSinPitch, -s * kSinPitch, c * kSinPitch, kCosPitch,
            x, 0.0f, 0.0f };
    }

    // The scene is laid out in 128 x 96 units; this is such a point in rdroid camera space (x right, y forward,
    // z up).
    std::array<float, 3> CameraPoint(float x, float y, float eyeDepth)
    {
        return { (x / 64.0f - 1.0f) * eyeDepth, eyeDepth, (1.0f - y / 48.0f) * kTanHalfY * eyeDepth };
    }

    void DrawRect(uint32_t state, float x0, float y0, float x1, float y1, float eyeDepth, uint32_t color)
    {
        DrawQuad(nullptr, (Std3DRenderState)state, x0, y0, x1, y1,
            SceneDepthForEyeDepth(eyeDepth, kNearPlane, kFarPlane), color);
    }

    // The body of the character: a square in front of the floor. Its feet stand on the floor beside the box, in
    // its contact shadow.
    constexpr float kBodyX0    = 40.0f;
    constexpr float kBodyY0    = 44.0f;
    constexpr float kBodyX1    = 56.0f;
    constexpr float kBodyY1    = 58.0f;
    constexpr float kBodyDepth = 0.24f;
    constexpr float kFeetX0    = 64.0f;
    constexpr float kFeetY0    = 60.0f;
    constexpr float kFeetX1    = 72.0f;
    constexpr float kFeetY1    = 68.0f;

    // A level ledge 0.1 toward the light from the middle of the body, for the first frame's camera: its edge
    // shades the body's right half. It stays in the world while the camera moves.
    void SetLedge()
    {
        const float aLight[3] = { 0.4967f, 0.2868f, 0.8192f }; // 35 degrees from vertical, 30 degrees azimuth
        const std::array<float, 12> camera = CameraMatrix(75.0f, 0.0f);
        const std::array<float, 3> middle  = CameraPoint(0.5f * (kBodyX0 + kBodyX1), 0.5f * (kBodyY0 + kBodyY1), kBodyDepth);

        float aEdge[3];
        for ( size_t i = 0; i < 3u; ++i )
        {
            aEdge[i] = camera[9u + i] + camera[i] * middle[0] + camera[3u + i] * middle[1] + camera[6u + i] * middle[2]
                + 0.1f * aLight[i];
        }

        // Corners along the camera's right vector and its horizontal normal.
        const float aCorners[6][2] = { { 0.0f, -0.2f }, { 0.3f, -0.2f }, { 0.3f, 0.2f }, { 0.0f, -0.2f }, { 0.3f, 0.2f },
            { 0.0f, 0.2f } };
        float aPositions[18];
        for ( size_t i = 0; i < 6u; ++i )
        {
            aPositions[i * 3u + 0u] = aEdge[0] + camera[0] * aCorners[i][0] - camera[1] * aCorners[i][1];
            aPositions[i * 3u + 1u] = aEdge[1] + camera[1] * aCorners[i][0] + camera[0] * aCorners[i][1];
            aPositions[i * 3u + 2u] = aEdge[2];
        }
        std3D_SetStaticShadowCasters(aPositions, 6u);
    }

    // A freshly opened renderer on the device of the test with nothing but options on.
    void OpenWith(const Options& options)
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        OpenStd3D(kWidth, kHeight);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        SetContact(options.bContact);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(options.bCharacter));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(options.occlusion));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(options.renderScale));
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(90.0f, kNearPlane, kFarPlane));
        if ( options.bLevel )
        {
            SetLedge();
        }
        else
        {
            std3D_SetStaticShadowCasters(nullptr, 0u);
        }
    }

    // Presents frame and returns its capture, empty when it asks for none.
    Image Present(const Frame& frame)
    {
        std3D_SetFrameTime(frame.deltaTime);
        std3D_SetCameraTransform(CameraMatrix(frame.yaw, frame.x).data(), frame.bCut);
        std3D_ClearZBuffer();
        RenderScene([&frame]
        {
            DrawRect(0u, 0.0f, 0.0f, 128.0f, 96.0f, 30.0f, 0xFF303848u);
            DrawRect(STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 48.0f, 34.0f, 28.0f, 0xFFFFFFF0u);
            DrawRect(0u, 0.0f, 40.0f, 128.0f, 96.0f, 0.3f, 0xFF909090u);
            DrawRect(0u, frame.boxLeft, 28.0f, frame.boxLeft + 36.0f, 84.0f, 0.285f, 0xFF708060u);
            DrawRect(STD3D_RS_SURFACE_WATER, 0.0f, 72.0f, 36.0f, 96.0f, 0.295f, 0xFFA0B0C0u);
            DrawRect(STD3D_RS_SHADOW_CASTER, kBodyX0, kBodyY0, kBodyX1, kBodyY1, kBodyDepth, 0xFFCC6040u);
            DrawRect(STD3D_RS_SHADOW_CASTER, kFeetX0, kFeetY0, kFeetX1, kFeetY1, 0.2999f, 0xFF4060CCu);
            if ( frame.bCaster )
            {
                const std::array<float, 3> aBody[4] = { CameraPoint(kBodyX0, kBodyY1, kBodyDepth),
                    CameraPoint(kBodyX1, kBodyY1, kBodyDepth), CameraPoint(kBodyX1, kBodyY0, kBodyDepth),
                    CameraPoint(kBodyX0, kBodyY0, kBodyDepth) };
                std3D_AddShadowCasterPolygon(aBody[0].data(), 4u);
            }
        });
        return frame.bCapture ? CapturePresented(kWidth, kHeight) : Image{};
    }

    // The captures of aFrames in a row from a freshly opened renderer.
    std::vector<Image> PresentAll(const Options& options, std::span<const Frame> aFrames)
    {
        OpenWith(options);
        std::vector<Image> aImages;
        for ( const Frame& frame : aFrames )
        {
            aImages.push_back(Present(frame));
        }
        return aImages;
    }

    // frame as the only one of a freshly opened renderer.
    Image PresentAlone(const Options& options, const Frame& frame)
    {
        return PresentAll(options, std::span<const Frame>(&frame, 1u))[0];
    }

    // Whether a and b differ in the rectangle of the capture.
    bool Differs(const Image& a, const Image& b, float x0, float y0, float x1, float y1)
    {
        for ( uint32_t y = (uint32_t)y0; y < (uint32_t)y1; ++y )
        {
            const size_t at = ((size_t)y * kWidth + (uint32_t)x0) * 4u;
            if ( std::memcmp(&a[at], &b[at], ((size_t)x1 - (size_t)x0) * 4u) != 0 )
            {
                return true;
            }
        }
        return false;
    }

    bool BodyDiffers(const Image& a, const Image& b)
    {
        return Differs(a, b, kBodyX0, kBodyY0, kBodyX1, kBodyY1);
    }

    bool FeetDiffer(const Image& a, const Image& b)
    {
        return Differs(a, b, kFeetX0, kFeetY0, kFeetX1, kFeetY1);
    }

    // A camera and a box that move a little from frame to frame.
    std::array<Frame, 5> MovingFrames()
    {
        std::array<Frame, 5> aFrames;
        for ( size_t i = 0; i < aFrames.size(); ++i )
        {
            aFrames[i].yaw     = 75.0f + 0.8f * (float)i;
            aFrames[i].x       = 0.002f * (float)i;
            aFrames[i].boxLeft = 72.0f + 3.0f * (float)i;
        }
        return aFrames;
    }

    Options ContactOnly()
    {
        Options options;
        options.bContact = true;
        return options;
    }
}

TEST(std3DBabylonGpuParity, ContactShadowHistoryFollowsMovingFramesAndEndsWithACut)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    for ( const float scale : { 1.0f, 0.75f } )
    {
        Options options     = ContactOnly();
        options.renderScale = scale;
        std::array<Frame, 5> aFrames = MovingFrames();

        // Every frame but the first shows some of the shadow of the frames before it.
        std::vector<Image> aImages = PresentAll(options, aFrames);
        for ( size_t i = 0; i < aFrames.size(); ++i )
        {
            TEST_ASSERT_EQUAL_INT(i > 0u, aImages[i] != PresentAlone(options, aFrames[i]));
        }

        // A cut, a jump of the camera's position or direction, and a frame without game time start it anew; the
        // frame after them has a history again.
        const auto assertThirdStartsAnew = [&options, &aFrames](const char* pName)
        {
            const std::vector<Image> aRestarted = PresentAll(options, aFrames);
            TEST_ASSERT_TRUE_MESSAGE(aRestarted[1] != PresentAlone(options, aFrames[1]), pName);
            TEST_ASSERT_TRUE_MESSAGE(aRestarted[2] == PresentAlone(options, aFrames[2]), pName);
            TEST_ASSERT_TRUE_MESSAGE(aRestarted[4] != PresentAlone(options, aFrames[4]), pName);
        };
        aFrames[2].bCut = true;
        assertThirdStartsAnew("cut");
        aFrames[2].bCut = false;
        aFrames[2].x    = 20.0f;
        assertThirdStartsAnew("jump");
        aFrames[2].x   = 0.0f;
        aFrames[2].yaw = 135.0f;
        assertThirdStartsAnew("turn");
        aFrames[2].yaw       = 76.6f;
        aFrames[2].deltaTime = 0.0f;
        assertThirdStartsAnew("pause");
    }
}

TEST(std3DBabylonGpuParity, ContactShadowHistoryEndsWithTheOptionAndTheBackBufferButNotWithACapture)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    const Options options = ContactOnly();
    const std::array<Frame, 5> aFrames = MovingFrames();
    const std::vector<Image> aExpected = PresentAll(options, aFrames);
    const Image last = PresentAlone(options, aFrames[4]);

    // Captures between the presents, none, one or three, change nothing.
    for ( const int numCaptures : { 0, 1, 3 } )
    {
        OpenWith(options);
        for ( size_t i = 0; i < aFrames.size(); ++i )
        {
            Frame frame    = aFrames[i];
            frame.bCapture = i == 4u;
            const Image image = Present(frame);
            for ( int capture = 0; capture < numCaptures && i < 4u; ++capture )
            {
                TEST_ASSERT_TRUE(CapturePresented(kWidth, kHeight) == aExpected[i]);
            }
            TEST_ASSERT_TRUE(i < 4u || image == aExpected[4]);
        }
    }

    // Switched off and on with nothing presented in between, or a frame without it, the history starts anew.
    for ( const bool bPresentOff : { false, true } )
    {
        OpenWith(options);
        for ( size_t i = 0; i < 4u; ++i )
        {
            if ( i == 3u )
            {
                SetContact(false);
            }
            if ( i < 3u || bPresentOff )
            {
                const Image image = Present(aFrames[i]);
                TEST_ASSERT_EQUAL_INT(i < 3u, image == aExpected[i]);
            }
        }
        // The capture between them shows the frame before, whatever the option is.
        const Image shown = CapturePresented(kWidth, kHeight);
        SetContact(true);
        TEST_ASSERT_TRUE(CapturePresented(kWidth, kHeight) == shown);
        TEST_ASSERT_TRUE(Present(aFrames[4]) == last);
    }

    // So does setting it on again, and a new back buffer of the same size. A capture of that one, cleared and
    // not presented yet, starts no history either.
    OpenWith(options);
    for ( size_t i = 0; i < 4u; ++i )
    {
        (void)Present(aFrames[i]);
    }
    SetContact(true);
    TEST_ASSERT_TRUE(Present(aFrames[4]) == last);

    OpenWith(options);
    for ( size_t i = 0; i < 4u; ++i )
    {
        (void)Present(aFrames[i]);
    }
    TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(0.5f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(1.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }));
    TEST_ASSERT_TRUE(stdRenderBabylon_FlushFrame());
    (void)CapturePresented(kWidth, kHeight);
    TEST_ASSERT_TRUE(Present(aFrames[4]) == last);
}

TEST(std3DBabylonGpuParity, CharacterAndLevelShadowsFollowCastersThatComeAndGo)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    enum class Casters { Always, Never, EveryOther };
    for ( const Casters casters : { Casters::Always, Casters::Never, Casters::EveryOther } )
    {
        std::array<Frame, 5> aFrames = MovingFrames();
        for ( size_t i = 0; i < aFrames.size(); ++i )
        {
            aFrames[i].bCaster = casters == Casters::Always || (casters == Casters::EveryOther && i % 2u == 0u);
        }

        for ( const bool bContact : { false, true } )
        {
            Options options;
            options.bContact = bContact;
            const std::vector<Image> aNone = PresentAll(options, aFrames);
            options.bCharacter = true;
            const std::vector<Image> aCharacter = PresentAll(options, aFrames);
            options.bLevel = true;
            const std::vector<Image> aBoth = PresentAll(options, aFrames);
            for ( size_t i = 0; i < aFrames.size(); ++i )
            {
                // Without a caster a frame is the same as without the option, unless the contact shadows still
                // have a history of the frames with the caster mask.
                if ( aFrames[i].bCaster )
                {
                    TEST_ASSERT_TRUE(aCharacter[i] != aNone[i]);
                    TEST_ASSERT_TRUE(BodyDiffers(aBoth[i], aCharacter[i]));
                }
                else
                {
                    TEST_ASSERT_TRUE(aBoth[i] == aCharacter[i]);
                    TEST_ASSERT_TRUE(bContact || aCharacter[i] == aNone[i]);
                }

                // The body receives only the ledge's shadow, not its own.
                TEST_ASSERT_TRUE(bContact || !BodyDiffers(aCharacter[i], aNone[i]));
            }
        }
    }
}

TEST(std3DBabylonGpuParity, EveryCombinationOfTheShadowsWithAndWithoutOcclusion)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    const std::array<Frame, 5> aMoving = MovingFrames();
    const std::span<const Frame> aFrames = std::span<const Frame>(aMoving).first(2u);
    for ( const float scale : { 1.0f, 0.75f } )
    {
        for ( const int occlusion : { 0, 3 } )
        {
            // Bit 0 the contact shadows, bit 1 the level's casters, bit 2 the character shadows.
            std::array<std::vector<Image>, 8> aBySet;
            for ( uint32_t set = 0; set < aBySet.size(); ++set )
            {
                Options options;
                options.bContact    = (set & 1u) != 0u;
                options.bLevel      = (set & 2u) != 0u;
                options.bCharacter  = (set & 4u) != 0u;
                options.occlusion   = occlusion;
                options.renderScale = scale;
                aBySet[set] = PresentAll(options, aFrames);

                // Only the level's casters without the character shadows show nothing.
                for ( uint32_t other = 0; other < set; ++other )
                {
                    const auto seen = [](uint32_t of) { return (of & 4u) != 0u ? of : of & 1u; };
                    for ( size_t i = 0; i < aFrames.size(); ++i )
                    {
                        char aMessage[96];
                        std::snprintf(aMessage, sizeof(aMessage), "sets %u and %u, occlusion %d, scale %g, frame %zu",
                            other, set, occlusion, (double)scale, i);
                        TEST_ASSERT_EQUAL_INT_MESSAGE(seen(other) == seen(set), aBySet[other][i] == aBySet[set][i],
                            aMessage);
                    }
                }
            }
        }
    }
}

TEST(std3DBabylonGpuParity, TheCasterMaskKeepsContactShadowsOffCharactersOnlyInFramesThatRecordedIt)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    // Each frame is a cut, so it has no history and compares with one on its own.
    std::array<Frame, 5> aFrames;
    for ( size_t i = 0; i < aFrames.size(); ++i )
    {
        aFrames[i].bCut    = true;
        aFrames[i].bCaster = i % 2u == 0u;
    }
    Options contact   = ContactOnly();
    Options character;
    character.bCharacter = true;
    Options both     = contact;
    both.bCharacter  = true;

    const Image plain       = PresentAlone({}, aFrames[0]);
    const Image contactOnly = PresentAlone(contact, aFrames[0]);
    TEST_ASSERT_TRUE(FeetDiffer(contactOnly, plain));

    const std::vector<Image> aCharacter = PresentAll(character, aFrames);
    const std::vector<Image> aBoth      = PresentAll(both, aFrames);
    for ( size_t i = 0; i < aFrames.size(); ++i )
    {
        if ( aFrames[i].bCaster )
        {
            TEST_ASSERT_FALSE(FeetDiffer(aBoth[i], plain));
            TEST_ASSERT_TRUE(aBoth[i] != aCharacter[i]); // the floor beside the box still has its shadow
        }
        else
        {
            TEST_ASSERT_TRUE(aBoth[i] == contactOnly);
        }
    }

    // With the character shadows switched off the last mask is not used any more.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(false));
    TEST_ASSERT_TRUE(Present(aFrames[0]) == contactOnly);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    TEST_ASSERT_TRUE(Present(aFrames[0]) == aBoth[0]);
}
