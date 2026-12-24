// The std3DBabylonSkyLight suite: the sky light the light shafts and the lens flare share. Its strength
// follows the scene from one presented frame to the next, so it moves exactly once per present, whichever
// of the two is on, and never for a capture or a flush. What failures do is in std3DBabylonHdrEffectsTest.cpp.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonOutputTestSupport.h"

#include "../stdRenderBabylonInternal.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>

#include <cmath>
#include <cstring>
#include <vector>

using namespace std3DBabylonTest;
using namespace std3DBabylonOutputTest;
using namespace stdRenderBabylonInternal;
namespace gameShaders = stdBabylon::shaders;
namespace postfx = babylon::postfx;

TEST_GROUP(std3DBabylonSkyLight);

// The fixture of the std3DBabylonGpu group (std3DBabylonGpuTest.cpp).
void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

TEST_SETUP(std3DBabylonSkyLight)
{
    TEST_std3DBabylonGpu_SETUP();
}

TEST_TEAR_DOWN(std3DBabylonSkyLight)
{
    TEST_std3DBabylonGpu_TEAR_DOWN();
}

namespace
{
    constexpr float kFadeTime = 0.3f; // seconds, of the strength

    // The two options that need the sky light.
    struct Options
    {
        bool bShafts;
        bool bFlare;
        const char* pName;
    };
    constexpr Options aOptions[] = { { false, false, "off" }, { true, false, "shafts" }, { false, true, "flare" },
        { true, true, "both" } };

    void SetOptions(const Options& options)
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(options.bShafts ? 3 : 0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(options.bFlare));
    }

    // One recording of the smoothed strength: where it went, what it read and how far it moved.
    struct StrengthPass
    {
        render::TextureHandle target;
        render::TextureHandle previous;
        float blend = -1.0f; // 1 takes the new value at once
    };

    std::vector<StrengthPass> StrengthPasses(const SwapchainDevice& device,
        const std::vector<render::Command>& aCommands)
    {
        std::vector<StrengthPass> aPasses;
        StrengthPass pass;
        bool bStrength = false;
        for ( const render::Command& command : aCommands )
        {
            if ( const render::BeginPass* pBegin = std::get_if<render::BeginPass>(&command) )
            {
                pass      = {};
                bStrength = false;
                if ( !pBegin->desc.colorTargets.empty() )
                {
                    pass.target = pBegin->desc.colorTargets[0].target;
                }
            }
            else if ( const render::SetPipeline* pSet = std::get_if<render::SetPipeline>(&command) )
            {
                const render::PipelineDesc* pDesc = device.GetPipelineDesc(pSet->pipeline);
                bStrength = pDesc && pDesc->fragmentShader == gameShaders::lightshaftStrengthFrag();
            }
            else if ( const render::BindTexture* pBind = std::get_if<render::BindTexture>(&command) )
            {
                if ( bStrength && pBind->slot == 1u )
                {
                    pass.previous = pBind->texture;
                }
            }
            else if ( const render::PushUniforms* pPush = std::get_if<render::PushUniforms>(&command) )
            {
                if ( bStrength )
                {
                    std::memcpy(&pass.blend, pPush->data.data(), sizeof(pass.blend));
                }
            }
            else if ( std::holds_alternative<render::EndPass>(command) && bStrength )
            {
                aPasses.push_back(pass);
                bStrength = false;
            }
        }
        return aPasses;
    }

    // Presents a frame deltaTime of game time after the last one. It must move the strength once, from the
    // target of last unless last has none, by blend. Returns that pass.
    StrengthPass PresentAndMove(SwapchainDevice& device, float deltaTime, const StrengthPass& last, float blend,
        const char* pName)
    {
        std3D_SetFrameTime(deltaTime);
        PresentScene(device);
        const std::vector<StrengthPass> aPasses = StrengthPasses(device, device.aFrames.back());
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, aPasses.size(), pName);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(1.0e-6f, blend, aPasses[0].blend, pName);
        TEST_ASSERT_FALSE_MESSAGE(aPasses[0].target == aPasses[0].previous, pName);
        if ( !last.target.isNull() )
        {
            TEST_ASSERT_TRUE_MESSAGE(aPasses[0].previous == last.target, pName);
        }
        return aPasses[0];
    }

    float BlendAfter(float deltaTime)
    {
        return 1.0f - std::exp(-deltaTime / kFadeTime);
    }

    // Captures the presented frame and flushes a frame of its own; neither may record the sky light.
    void CaptureAndFlush(SwapchainDevice& device, const char* pName)
    {
        device.aFrames.clear();
        TEST_ASSERT_TRUE_MESSAGE(Capture(device), pName);
        TEST_ASSERT_TRUE_MESSAGE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }), pName);
        TEST_ASSERT_TRUE_MESSAGE(stdRenderBabylon_FlushFrame(), pName);
        TEST_ASSERT_TRUE_MESSAGE(Capture(device), pName);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(3u, device.aFrames.size(), pName);
        for ( const std::vector<render::Command>& aCommands : device.aFrames )
        {
            TEST_ASSERT_EQUAL_size_t_MESSAGE(0u, StrengthPasses(device, aCommands).size(), pName);
        }
    }

    // One channel of the strength the last present left: 0 the strength, 1 the visibility.
    float ReadStrength(size_t channel = 0)
    {
        const StdRenderBabylonSkyLight& skyLight = stdRenderBabylon_state.pOutput->skyLight;
        TEST_ASSERT_NOT_NULL(skyLight.light());
        return stdRenderBabylon_ReadSkyLightTexel(ReadTexture(skyLight.light()->strength, 0), skyLight.format(),
            0, channel);
    }
}

TEST(std3DBabylonSkyLight, TheStrengthMovesOncePerPresentAndNeverForACaptureOrAFlush)
{
    for ( const Options& options : aOptions )
    {
        if ( !options.bShafts && !options.bFlare )
        {
            continue;
        }

        SwapchainDevice& device = OpenWindow();
        SetOptions(options);

        // Nothing was presented from this back buffer, so no scene is kept and the capture makes its own.
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(32u, 32u, nullptr));
        TEST_ASSERT_TRUE(stdRenderBabylon_state.pOutput->chain.sceneResult().isNull());
        CaptureAndFlush(device, options.pName);

        StrengthPass last = PresentAndMove(device, 0.016f, {}, 1.0f, options.pName);
        for ( int frame = 0; frame < 3; ++frame )
        {
            CaptureAndFlush(device, options.pName);
            last = PresentAndMove(device, 0.016f, last, BlendAfter(0.016f), options.pName);
            last = PresentAndMove(device, 0.1f, last, BlendAfter(0.1f), options.pName);
        }
        CloseWindow();
    }
}

TEST(std3DBabylonSkyLight, TheStrengthTakesTheNewValueAtOnceWhenNoTimePassed)
{
    SwapchainDevice& device = OpenWindow();
    SetOptions(aOptions[3]);
    StrengthPass last = PresentAndMove(device, 0.1f, {}, 1.0f, "first");
    last = PresentAndMove(device, 0.1f, last, BlendAfter(0.1f), "second");
    last = PresentAndMove(device, 0.0f, last, 1.0f, "no time");
    last = PresentAndMove(device, -1.0f, last, 1.0f, "back in time");
    PresentAndMove(device, 0.1f, last, BlendAfter(0.1f), "time goes on");
}

TEST(std3DBabylonSkyLight, TheStrengthSurvivesFramesWithBothOptionsOffButNoNewBackBuffer)
{
    SwapchainDevice& device = OpenWindow();
    SetOptions(aOptions[3]);
    StrengthPass last = PresentAndMove(device, 0.1f, {}, 1.0f, "first");

    // Long enough for the chain to free the scratch targets of the two.
    SetOptions(aOptions[0]);
    for ( int frame = 0; frame < 4; ++frame )
    {
        PresentScene(device);
        TEST_ASSERT_EQUAL_size_t(0u, StrengthPasses(device, device.aFrames.back()).size());
    }
    SetOptions(aOptions[2]);
    last = PresentAndMove(device, 0.1f, last, BlendAfter(0.1f), "on again");

    // A new back buffer starts anew: another scene size, and the same one again, which the scene brings
    // back by itself after the other size was asked for.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(0.5f));
    last = PresentAndMove(device, 0.1f, {}, 1.0f, "smaller");
    TEST_ASSERT_EQUAL_UINT32(kWidth / 2u, stdRenderBabylon_state.width);
    last = PresentAndMove(device, 0.1f, last, BlendAfter(0.1f), "smaller, second");
    TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(1.0f));
    last = PresentAndMove(device, 0.1f, {}, 1.0f, "first size");
    TEST_ASSERT_EQUAL_UINT32(kWidth, stdRenderBabylon_state.width);
    last = PresentAndMove(device, 0.1f, last, BlendAfter(0.1f), "first size, second");
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(32u, 32u, nullptr));
    last = PresentAndMove(device, 0.1f, {}, 1.0f, "made anew");
    TEST_ASSERT_EQUAL_UINT32(kWidth, stdRenderBabylon_state.width);
    PresentAndMove(device, 0.1f, last, BlendAfter(0.1f), "made anew, second");
}

TEST(std3DBabylonSkyLight, SwitchingBetweenFramesInAnyOrderKeepsTheStrengthGoing)
{
    // Every change from one of the four settings to another, and to itself.
    constexpr size_t aOrder[] = { 0, 0, 1, 1, 2, 2, 3, 3, 0, 2, 0, 3, 1, 3, 2, 1, 0 };
    SwapchainDevice& device = OpenWindow();
    StrengthPass last;
    for ( const size_t at : aOrder )
    {
        const Options& options = aOptions[at];
        SetOptions(options);
        if ( options.bShafts || options.bFlare )
        {
            last = PresentAndMove(device, 0.1f, last, last.target.isNull() ? 1.0f : BlendAfter(0.1f), options.pName);
        }
        else
        {
            PresentScene(device);
            TEST_ASSERT_EQUAL_size_t(0u, StrengthPasses(device, device.aFrames.back()).size());
        }
        TEST_ASSERT_EQUAL_INT_MESSAGE(options.bShafts, FrameUses(device, gameShaders::lightshaftBlurFrag()), options.pName);
        TEST_ASSERT_EQUAL_INT_MESSAGE(options.bShafts, FrameUses(device, gameShaders::lightshaftCompositeFrag()), options.pName);
        TEST_ASSERT_EQUAL_INT_MESSAGE(options.bFlare, FrameUses(device, gameShaders::lensFlareFrag()), options.pName);
    }
    TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_errors.c_str());
    TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_warnings.c_str());
}

TEST(std3DBabylonSkyLight, TheStrengthFadesAlikeWithEitherOptionAndHoldsWhileNothingIsPresented)
{
    if ( !OpenGpuStd3D(kWidth, kHeight) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    const auto drawSky   = [] { DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 64.0f, 48.0f, 0.9f, 0xFFFFFFFFu); };
    const auto drawNoSky = [] { DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 64.0f, 48.0f, 0.9f, 0xFF101010u); };
    for ( const Options& options : aOptions )
    {
        if ( !options.bShafts && !options.bFlare )
        {
            continue;
        }

        SetOptions(options);
        std3D_SetFrameTime(0.0f);
        RenderScene(drawSky);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(1.0e-3f, 1.0f, ReadStrength(), options.pName);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(1.0e-3f, 1.0f, ReadStrength(1u), options.pName);

        // Two options at once must not fade it twice as fast.
        for ( int frame = 1; frame <= 3; ++frame )
        {
            std3D_SetFrameTime(0.1f);
            RenderScene(drawNoSky);
            const float expected = std::exp(-0.1f * (float)frame / kFadeTime);
            TEST_ASSERT_FLOAT_WITHIN_MESSAGE(2.0e-3f, expected, ReadStrength(), options.pName);

            CapturePresented(kWidth, kHeight);
            TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }));
            TEST_ASSERT_TRUE(stdRenderBabylon_FlushFrame());
            CapturePresented(kWidth, kHeight);
            TEST_ASSERT_FLOAT_WITHIN_MESSAGE(2.0e-3f, expected, ReadStrength(), options.pName);
        }
    }
}

TEST(std3DBabylonSkyLight, AFrameHasOneResultAlsoAFailedOneUntilTheNextFrameStarts)
{
    SwapchainDevice device;
    postfx::Resources resources(device);
    postfx::TargetPool targets(device);
    TEST_ASSERT_TRUE(resources.open());
    const auto createScene = [&device](uint32_t width, uint32_t height)
    {
        return device.createTexture(render::TextureDesc{ width, height, 1, render::TextureFormat::Rgba16F,
            render::TextureUsage::ColorTarget | render::TextureUsage::Sampled });
    };
    const render::TextureHandle scene   = createScene(kWidth, kHeight);
    const render::TextureHandle smaller = createScene(32u, 32u);

    {
        StdRenderBabylonSkyLight skyLight(device, render::TextureFormat::Rgba16F);

        // Records it twice in one frame, as the two effects do; both must get the same answer.
        const auto recordFrame = [&](render::TextureHandle input, uint32_t width, uint32_t height)
        {
            render::CommandList list = device.beginFrame();
            postfx::FrameInputs frame;
            frame.normals      = input;
            frame.deltaSeconds = 0.1f;
            postfx::PassContext pass{ list, resources, targets, frame, input, render::TextureFormat::Rgba16F,
                width, height, render::TextureHandle{}, render::TextureFormat::Rgba16F, width, height };
            skyLight.startFrame();
            TEST_ASSERT_NULL(skyLight.light());
            const StdRenderBabylonSkyLight::Light* const pFirst = skyLight.record(pass);
            const size_t numAsked = device.numTexturesAsked + device.numPipelinesAsked;
            TEST_ASSERT_TRUE(skyLight.record(pass) == pFirst);
            TEST_ASSERT_TRUE(skyLight.light() == pFirst);
            TEST_ASSERT_EQUAL_size_t(numAsked, device.numTexturesAsked + device.numPipelinesAsked);
            TEST_ASSERT_TRUE(device.submit(list));
            targets.endFrame();
            return StrengthPasses(device, device.aFrames.back());
        };

        // A frame that fails before the strength leaves nothing to go on from.
        {
            babylon::log::CaptureSink sink;
            RefuseTexture(device, 8u, 6u, render::TextureFormat::Rgba16F);
            TEST_ASSERT_EQUAL_size_t(0u, recordFrame(scene, kWidth, kHeight).size());
            TEST_ASSERT_NULL(skyLight.light());
            RefuseNothing(device);
        }

        std::vector<StrengthPass> aPasses = recordFrame(scene, kWidth, kHeight);
        TEST_ASSERT_EQUAL_size_t(1u, aPasses.size());
        TEST_ASSERT_EQUAL_FLOAT(1.0f, aPasses[0].blend);
        TEST_ASSERT_NOT_NULL(skyLight.light());
        TEST_ASSERT_TRUE(skyLight.light()->strength == aPasses[0].target);
        TEST_ASSERT_EQUAL_UINT32(32u, skyLight.light()->maskWidth);
        TEST_ASSERT_EQUAL_UINT32(24u, skyLight.light()->maskHeight);
        TEST_ASSERT_EQUAL_size_t(5u, skyLight.light()->numReduceLevels);

        aPasses = recordFrame(scene, kWidth, kHeight);
        TEST_ASSERT_FLOAT_WITHIN(1.0e-6f, BlendAfter(0.1f), aPasses[0].blend);

        // A scene of another size starts anew by itself, and so does restart().
        aPasses = recordFrame(smaller, 32u, 32u);
        TEST_ASSERT_EQUAL_FLOAT(1.0f, aPasses[0].blend);
        aPasses = recordFrame(smaller, 32u, 32u);
        TEST_ASSERT_FLOAT_WITHIN(1.0e-6f, BlendAfter(0.1f), aPasses[0].blend);
        skyLight.restart();
        TEST_ASSERT_NULL(skyLight.light());
        aPasses = recordFrame(smaller, 32u, 32u);
        TEST_ASSERT_EQUAL_FLOAT(1.0f, aPasses[0].blend);

        TEST_ASSERT_EQUAL_size_t(3u, device.GetPipelineCount());
    }

    // It frees its pipelines and strength targets; the rest is the pool's.
    TEST_ASSERT_EQUAL_size_t(0u, device.GetPipelineCount());
    TEST_ASSERT_EQUAL_size_t(2u + targets.textureCount(), device.GetTextureCount());
}

TEST(std3DBabylonSkyLight, TheTwoEffectsShareItsPassesAndFreeWhatTheyMade)
{
    SwapchainDevice& device = OpenWindow();
    StdRenderBabylonLightShaftsEffect& lightShafts = stdRenderBabylon_state.pOutput->lightShafts;
    StdRenderBabylonLensFlareEffect& lensFlare     = stdRenderBabylon_state.pOutput->lensFlare;
    TEST_ASSERT_TRUE(lightShafts.stage() == postfx::Stage::Hdr);
    TEST_ASSERT_TRUE(lensFlare.stage() == postfx::Stage::Hdr);
    TEST_ASSERT_TRUE(lightShafts.needs().normals);
    TEST_ASSERT_TRUE(lensFlare.needs().normals);
    TEST_ASSERT_FALSE(lightShafts.active());
    TEST_ASSERT_FALSE(lensFlare.active());

    PresentScene(device);
    const size_t numPipelines = device.GetPipelineCount();
    SetLensFlare();
    PresentScene(device);
    TEST_ASSERT_TRUE(lensFlare.active());
    TEST_ASSERT_EQUAL_size_t(numPipelines + 3u + 1u, device.GetPipelineCount());
    SetLightShafts();
    PresentScene(device);
    TEST_ASSERT_TRUE(lightShafts.active());
    TEST_ASSERT_EQUAL_size_t(numPipelines + 3u + 1u + 2u, device.GetPipelineCount());

    lightShafts.releaseResources();
    lightShafts.releaseResources();
    TEST_ASSERT_EQUAL_size_t(numPipelines + 3u + 1u, device.GetPipelineCount());
    lensFlare.releaseResources();
    lensFlare.releaseResources();
    TEST_ASSERT_EQUAL_size_t(numPipelines + 3u, device.GetPipelineCount());
    PresentScene(device);
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::lightshaftCompositeFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::lensFlareFrag()));
}

TEST_GROUP_RUNNER(std3DBabylonSkyLight)
{
    RUN_TEST_CASE(std3DBabylonSkyLight, TheStrengthMovesOncePerPresentAndNeverForACaptureOrAFlush);
    RUN_TEST_CASE(std3DBabylonSkyLight, TheStrengthTakesTheNewValueAtOnceWhenNoTimePassed);
    RUN_TEST_CASE(std3DBabylonSkyLight, TheStrengthSurvivesFramesWithBothOptionsOffButNoNewBackBuffer);
    RUN_TEST_CASE(std3DBabylonSkyLight, SwitchingBetweenFramesInAnyOrderKeepsTheStrengthGoing);
    RUN_TEST_CASE(std3DBabylonSkyLight, TheStrengthFadesAlikeWithEitherOptionAndHoldsWhileNothingIsPresented);
    RUN_TEST_CASE(std3DBabylonSkyLight, AFrameHasOneResultAlsoAFailedOneUntilTheNextFrameStarts);
    RUN_TEST_CASE(std3DBabylonSkyLight, TheTwoEffectsShareItsPassesAndFreeWhatTheyMade);
}
