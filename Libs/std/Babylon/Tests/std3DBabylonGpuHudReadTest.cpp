// The std3D_ReadHudLayer suites: the HUD layer read back to the CPU, its failure cases and its
// effect on the next normal frame.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

using namespace std3DBabylonTest;

TEST_GROUP(std3DBabylonGpu);

void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

namespace
{
    void BeginHudPassWithQuad()
    {
        TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
        std3D_BeginHudLayer();
        DrawQuad(nullptr, (Std3DRenderState)0, 2.0f, 2.0f, 8.0f, 8.0f, 0.25f, 0xFFFF4020u);
        std3D_EndHudLayer();
        std3D_EndScene();
    }

    void FillSentinel(std::vector<uint8_t>& bytes)
    {
        std::fill(bytes.begin(), bytes.end(), (uint8_t)0xCDu);
    }

    void AssertSentinel(const std::vector<uint8_t>& bytes)
    {
        for ( uint8_t value : bytes )
        {
            TEST_ASSERT_EQUAL_UINT8(0xCDu, value);
        }
    }

    void AssertOneLogLine()
    {
        const char* pOutput = StdGeneralTest_GetDebugOutput();
        TEST_ASSERT_NOT_EQUAL('\0', pOutput[0]);
        size_t newlines = 0;
        for ( const char* p = pOutput; *p; ++p )
        {
            if ( *p == '\n' )
            {
                ++newlines;
            }
        }
        TEST_ASSERT_EQUAL_size_t(1u, newlines);
    }

    void ReadPixel(const std::vector<uint8_t>& bgra, uint32_t width, uint32_t x, uint32_t y,
        int aExpected[4])
    {
        const size_t at = ((size_t)y * width + x) * 4u;
        aExpected[0] = bgra[at + 2]; // R
        aExpected[1] = bgra[at + 1]; // G
        aExpected[2] = bgra[at + 0]; // B
        aExpected[3] = bgra[at + 3]; // A
    }
}

TEST(std3DBabylonGpu, ReadHudLayerReturnsPremultipliedBgraTopRowFirst)
{
    if ( !OpenGpuStd3D(32u, 16u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    std3D_BeginHudLayer();
    // Top red and bottom blue opaque rects; right half-transparent blue at the top.
    DrawQuad(nullptr, (Std3DRenderState)0, 4.0f, 2.0f, 12.0f, 6.0f, 0.25f, 0xFFFF0000u);
    DrawQuad(nullptr, (Std3DRenderState)0, 4.0f, 10.0f, 12.0f, 14.0f, 0.25f, 0xFF0000FFu);
    DrawQuad(nullptr, (Std3DRenderState)0, 16.0f, 2.0f, 24.0f, 6.0f, 0.25f, 0x800000FFu);
    std3D_EndHudLayer();
    std3D_EndScene();

    std::vector<uint8_t> pixels(32u * 16u * 4u, 0u);
    {
        babylon::log::CaptureSink sink;
        TEST_ASSERT_TRUE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));
        TEST_ASSERT_TRUE(sink.records().empty());
    }

    int actual[4];
    ReadPixel(pixels, 32u, 8u, 4u, actual);
    TEST_ASSERT_EQUAL_INT(255, actual[0]);
    TEST_ASSERT_EQUAL_INT(0, actual[1]);
    TEST_ASSERT_EQUAL_INT(0, actual[2]);
    TEST_ASSERT_EQUAL_INT(255, actual[3]);
    ReadPixel(pixels, 32u, 8u, 12u, actual);
    TEST_ASSERT_EQUAL_INT(0, actual[0]);
    TEST_ASSERT_EQUAL_INT(0, actual[1]);
    TEST_ASSERT_EQUAL_INT(255, actual[2]);
    TEST_ASSERT_EQUAL_INT(255, actual[3]);
    ReadPixel(pixels, 32u, 20u, 4u, actual);
    TEST_ASSERT_INT_WITHIN(1, 0, actual[0]);
    TEST_ASSERT_INT_WITHIN(1, 0, actual[1]);
    TEST_ASSERT_INT_WITHIN(1, 128, actual[2]);
    TEST_ASSERT_INT_WITHIN(1, 128, actual[3]);
    // The border and gaps are the transparent clear, and rows are top first.
    ReadPixel(pixels, 32u, 0u, 0u, actual);
    for ( int channel = 0; channel < 4; ++channel )
    {
        TEST_ASSERT_EQUAL_INT(0, actual[channel]);
    }
    ReadPixel(pixels, 32u, 8u, 8u, actual);
    TEST_ASSERT_EQUAL_INT(0, actual[3]);
    ReadPixel(pixels, 32u, 8u, 15u, actual);
    TEST_ASSERT_EQUAL_INT(0, actual[3]);
}

TEST(std3DBabylonGpu, ReadHudLayerRefusesEveryBadCall)
{
    UseNullDevice();
    OpenStd3D(32u, 16u);

    std::vector<uint8_t> pixels(32u * 16u * 4u);
    FillSentinel(pixels);

    // Not open.
    CloseStd3D();
    StdGeneralTest_ResetDebugOutput();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));
    AssertSentinel(pixels);
    AssertOneLogLine();

    UseNullDevice();
    OpenStd3D(32u, 16u);

    // Null destination.
    StdGeneralTest_ResetDebugOutput();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(nullptr, 32u, 16u));
    AssertOneLogLine();

    // Wrong size.
    BeginHudPassWithQuad();
    StdGeneralTest_ResetDebugOutput();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(pixels.data(), 31u, 16u));
    AssertSentinel(pixels);
    AssertOneLogLine();
    // The recorded frame is still there for the right size.
    TEST_ASSERT_TRUE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));

    // Inside a scene.
    FillSentinel(pixels);
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    std3D_BeginHudLayer();
    DrawQuad(nullptr, (Std3DRenderState)0, 2.0f, 2.0f, 8.0f, 8.0f, 0.25f, 0xFFFF4020u);
    StdGeneralTest_ResetDebugOutput();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));
    AssertSentinel(pixels);
    AssertOneLogLine();
    std3D_EndHudLayer();
    std3D_EndScene();
    TEST_ASSERT_TRUE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));

    // No HUD layer in the frame (a scene pass alone).
    FillSentinel(pixels);
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    std3D_EndScene();
    StdGeneralTest_ResetDebugOutput();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));
    AssertSentinel(pixels);
    AssertOneLogLine();
    TEST_ASSERT_TRUE(stdRenderBabylon_FlushFrame());

    // A second read of the already flushed frame has no layer either.
    FillSentinel(pixels);
    StdGeneralTest_ResetDebugOutput();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));
    AssertSentinel(pixels);
    AssertOneLogLine();

    // The device returns too few bytes.
    CloseStd3D();
    auto pDevice = std::make_unique<SwapchainDevice>(render::TextureFormat::Bgra8, false);
    pDevice->bTruncateReads = true;
    SwapchainDevice* pSwapDevice = pDevice.get();
    UseDevice(std::move(pDevice));
    OpenStd3D(32u, 16u);
    BeginHudPassWithQuad();
    FillSentinel(pixels);
    StdGeneralTest_ResetDebugOutput();
    TEST_ASSERT_FALSE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));
    AssertSentinel(pixels);
    AssertOneLogLine();
    pSwapDevice->bTruncateReads = false;
}

TEST(std3DBabylonGpu, ReadHudLayerFlushesWithoutPresenting)
{
    UseNullDevice();
    OpenStd3D(32u, 16u);

    BeginHudPassWithQuad();
    std::vector<uint8_t> pixels(32u * 16u * 4u, 0u);
    TEST_ASSERT_TRUE(std3D_ReadHudLayer(pixels.data(), 32u, 16u));

    size_t numSubmitted = 0;
    for ( const render::RecordedCommand& command : Null().recorded() )
    {
        if ( const render::FrameSubmitted* pSubmitted = std::get_if<render::FrameSubmitted>(&command) )
        {
            ++numSubmitted;
            TEST_ASSERT_FALSE(pSubmitted->presented);
        }
    }
    TEST_ASSERT_EQUAL_size_t(1u, numSubmitted);
}

TEST(std3DBabylonGpu, ReadHudLayerLeavesTheNextNormalFrameByteIdentical)
{
    if ( !OpenGpuStd3D(32u, 16u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    const auto drawNormal = []
    {
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 32.0f, 16.0f, 0.5f, 0xFFFF4020u);
        std3D_BeginHudLayer();
        DrawQuad(nullptr, (Std3DRenderState)0, 4.0f, 2.0f, 28.0f, 14.0f, 0.25f, 0x80FF0000u);
        std3D_EndHudLayer();
    };
    const auto renderNormal = [&drawNormal]
    {
        RenderScene(drawNormal);
        return CapturePresented(32u, 16u);
    };

    const std::vector<std::byte> before = renderNormal();

    // A bake: a separate HUD frame read back and flushed without presenting.
    BeginHudPassWithQuad();
    std::vector<uint8_t> baked(32u * 16u * 4u, 0u);
    TEST_ASSERT_TRUE(std3D_ReadHudLayer(baked.data(), 32u, 16u));

    const std::vector<std::byte> after = renderNormal();
    TEST_ASSERT_EQUAL_size_t(before.size(), after.size());
    TEST_ASSERT_EQUAL_MEMORY(before.data(), after.data(), before.size());
}
