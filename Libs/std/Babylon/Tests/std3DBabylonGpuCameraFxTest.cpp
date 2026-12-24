// The std3DBabylonGpu tests of the camera effects: the vignette, the film grain and all three together
// with the lens flare.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

using namespace std3DBabylonTest;

TEST_GROUP(std3DBabylonGpu);

void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

TEST(std3DBabylonGpu, CameraEffectsOffLeaveTheImageByteIdentical)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));

    const auto drawScene = []
    {
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 32.0f, 64.0f, 64.0f, 0.95f, 0xFF101010u);
        DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 32.0f, 32.0f, 0.9f, 0xFFFFFFFFu);
    };

    RenderScene(drawScene);
    const std::vector<std::byte> off = CapturePresented(64u, 64u);

    // Each option on, then off again: the image must be the same bytes as the first capture.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    RenderScene(drawScene);
    const std::vector<std::byte> vignette = CapturePresented(64u, 64u);
    TEST_ASSERT_TRUE(off != vignette);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
    RenderScene(drawScene);
    const std::vector<std::byte> vignetteOff = CapturePresented(64u, 64u);
    TEST_ASSERT_EQUAL_MEMORY(off.data(), vignetteOff.data(), off.size());

    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    std3D_SetFrameTime(0.016f);
    RenderScene(drawScene);
    const std::vector<std::byte> grain = CapturePresented(64u, 64u);
    TEST_ASSERT_TRUE(off != grain);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    RenderScene(drawScene);
    const std::vector<std::byte> grainOff = CapturePresented(64u, 64u);
    TEST_ASSERT_EQUAL_MEMORY(off.data(), grainOff.data(), off.size());

    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(true));
    std3D_SetFrameTime(0.016f);
    RenderScene(drawScene);
    const std::vector<std::byte> flare = CapturePresented(64u, 64u);
    TEST_ASSERT_TRUE(off != flare);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
    RenderScene(drawScene);
    const std::vector<std::byte> flareOff = CapturePresented(64u, 64u);
    TEST_ASSERT_EQUAL_MEMORY(off.data(), flareOff.data(), off.size());
}

TEST(std3DBabylonGpu, VignetteDarkensTheCornersAndLeavesTheCentre)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));

    const auto drawFlat = []
    {
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 64.0f, 64.0f, 0.5f, 0xFF808080u);
    };
    const auto red = [](const std::vector<std::byte>& pixels, uint32_t x, uint32_t y)
    {
        return (int)pixels[((size_t)y * 64u + x) * 4u + 2u];
    };

    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
    RenderScene(drawFlat);
    const std::vector<std::byte> off = CapturePresented(64u, 64u);

    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    RenderScene(drawFlat);
    const std::vector<std::byte> on = CapturePresented(64u, 64u);

    // The centre is untouched, within one 8-bit step, and the corner is clearly darker.
    TEST_ASSERT_INT_WITHIN(1, red(off, 32u, 32u), red(on, 32u, 32u));
    TEST_ASSERT_TRUE(red(on, 63u, 63u) < red(off, 63u, 63u) - 20);
    TEST_ASSERT_TRUE(red(on, 0u, 0u) < red(off, 0u, 0u) - 20);
}

TEST(std3DBabylonGpu, FilmGrainIsDeterministicAndFollowsTheFrameCounter)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));

    const auto drawFlat = []
    {
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 64.0f, 64.0f, 0.5f, 0xFF808080u);
    };

    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    RenderScene(drawFlat);
    const std::vector<std::byte> off = CapturePresented(64u, 64u);

    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    std3D_SetFrameTime(0.016f);
    RenderScene(drawFlat);
    const std::vector<std::byte> first = CapturePresented(64u, 64u);

    // No game time passes: the same frame counter gives exactly the same noise.
    RenderScene(drawFlat);
    const std::vector<std::byte> same = CapturePresented(64u, 64u);
    TEST_ASSERT_EQUAL_MEMORY(first.data(), same.data(), first.size());

    // A later game-time frame changes the grain.
    std3D_SetFrameTime(0.016f);
    RenderScene(drawFlat);
    const std::vector<std::byte> later = CapturePresented(64u, 64u);
    TEST_ASSERT_TRUE(first != later);

    // The noise changes pixels but stays zero-mean within about one 8-bit step per channel.
    TEST_ASSERT_TRUE(off != first);
    double offSum = 0.0;
    double onSum = 0.0;
    for ( uint32_t y = 0; y < 64u; ++y )
    {
        for ( uint32_t x = 0; x < 64u; ++x )
        {
            const size_t at = ((size_t)y * 64u + x) * 4u;
            offSum += (double)off[at + 2u];
            onSum += (double)first[at + 2u];
        }
    }
    const double offMean = offSum / (64.0 * 64.0);
    const double onMean  = onSum / (64.0 * 64.0);
    std::printf("M9.18 film grain: mean red %.3f off, %.3f on\n", offMean, onMean);
    TEST_ASSERT_TRUE(std::fabs(offMean - onMean) <= 1.0);
}

TEST(std3DBabylonGpu, CameraEffectsLeaveTheHudLayerPixelExact)
{
    if ( !OpenGpuStd3D(32u, 16u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));

    const auto drawScene = []
    {
        DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 32.0f, 16.0f, 0.9f, 0xFFFFFFFFu);
        std3D_BeginHudLayer();
        DrawQuad(nullptr, (Std3DRenderState)0, 16.0f, 0.0f, 17.0f, 16.0f, 0.25f, 0xFF00FF00u);
        std3D_EndHudLayer();
    };

    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    RenderScene(drawScene);
    const std::vector<std::byte> off = CapturePresented(32u, 16u);

    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    std3D_SetFrameTime(0.016f);
    RenderScene(drawScene);
    const std::vector<std::byte> on = CapturePresented(32u, 16u);

    const size_t hud = ((size_t)8u * 32u + 16u) * 4u;
    TEST_ASSERT_EQUAL_INT((int)off[hud + 0u], (int)on[hud + 0u]);
    TEST_ASSERT_EQUAL_INT((int)off[hud + 1u], (int)on[hud + 1u]);
    TEST_ASSERT_EQUAL_INT((int)off[hud + 2u], (int)on[hud + 2u]);
    TEST_ASSERT_EQUAL_INT((int)off[hud + 3u], (int)on[hud + 3u]);
}

TEST(std3DBabylonGpu, CameraEffectsRecordScratchThenTargetAndSurviveReopen)
{
    const auto drawFlat = []
    {
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 64.0f, 64.0f, 0.5f, 0xFF808080u);
    };

    const auto setOtherEffectsOff = []
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
    };

    // Without a swapchain, so only the captures record the effects.
    SwapchainDevice* pDevice = nullptr;
    const auto openWithBothEffects = [&pDevice, &setOtherEffectsOff]
    {
        std::unique_ptr<SwapchainDevice> pOwned = std::make_unique<SwapchainDevice>(
            render::TextureFormat::Bgra8, false);
        pDevice = pOwned.get();
        UseDevice(std::move(pOwned));
        OpenStd3D(64u, 64u);
        setOtherEffectsOff();
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    };

    // Checks that the frame's last two passes are the two camera effects: the vignette into a
    // pooled scratch target, then the grain into the requested target.
    const auto checkTwoCameraEffectPasses = [&pDevice](render::TextureHandle target)
    {
        std::vector<render::PassDesc> aPasses;
        for ( const render::Command& command : pDevice->aFrames.back() )
        {
            if ( const render::BeginPass* pBegin = std::get_if<render::BeginPass>(&command) )
            {
                aPasses.push_back(pBegin->desc);
            }
        }

        TEST_ASSERT_TRUE(aPasses.size() >= 2u);
        const render::PassDesc& scratch = aPasses[aPasses.size() - 2u];
        const render::PassDesc& finalPass = aPasses.back();
        TEST_ASSERT_EQUAL_size_t(1u, scratch.colorTargets.size());
        TEST_ASSERT_EQUAL_size_t(1u, finalPass.colorTargets.size());
        TEST_ASSERT_FALSE(scratch.colorTargets[0].target.isNull());
        TEST_ASSERT_FALSE(scratch.colorTargets[0].target == finalPass.colorTargets[0].target);
        TEST_ASSERT_TRUE(finalPass.colorTargets[0].target == target);
    };

    const auto renderAndCheck = [&drawFlat, &checkTwoCameraEffectPasses](uint32_t width, uint32_t height)
    {
        RenderScene(drawFlat);
        const render::TextureHandle target = std3DBabylonTest_pDevice->createTexture(
            render::TextureDesc{ width, height, 1, render::TextureFormat::Bgra8,
                render::TextureUsage::ColorTarget });
        TEST_ASSERT_FALSE(target.isNull());
        TEST_ASSERT_TRUE(stdRenderBabylon_RenderPresentToTexture(target, width, height));
        checkTwoCameraEffectPasses(target);
        std3DBabylonTest_pDevice->destroyTexture(target);
    };

    // Both effects record the two passes into scratch and target.
    openWithBothEffects();
    renderAndCheck(64u, 64u);
    // The tone map's target and the vignette's.
    TEST_ASSERT_EQUAL_size_t(2u, pDevice->GetTextureCount(64u, 64u, render::TextureFormat::Rgba8));

    // With the vignette alone its scratch target is freed after an idle frame, not at close. The first
    // present ends the frame that used it, the second one the idle frame; the tone map's target stays.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    for ( int frame = 0; frame < 2; ++frame )
    {
        RenderScene(drawFlat);
        static_cast<void>(CapturePresented(64u, 64u));
        TEST_ASSERT_EQUAL_size_t(frame == 0 ? 2u : 1u,
            pDevice->GetTextureCount(64u, 64u, render::TextureFormat::Rgba8));
    }

    // Closing frees the effects and opening again makes them again: the same two passes run.
    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();

    openWithBothEffects();
    renderAndCheck(64u, 64u);

    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();

    // On the GPU, the grain makes the output differ from the vignette alone.
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }
    setOtherEffectsOff();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));

    RenderScene(drawFlat);
    const std::vector<std::byte> vignetteOnly = CapturePresented(64u, 64u);

    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    std3D_SetFrameTime(0.016f);
    RenderScene(drawFlat);
    const std::vector<std::byte> both = CapturePresented(64u, 64u);

    TEST_ASSERT_TRUE(vignetteOnly != both);
}
