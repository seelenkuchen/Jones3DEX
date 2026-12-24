// The Hdr effects of the output chain when a pipeline or texture can't be made, and their status lines. Any
// failure is logged once and keeps the effect off until its option is set. Tests of the
// std3DBabylonOutputEffects group, whose fixture and runner are in std3DBabylonOutputEffectsTest.cpp.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonOutputTestSupport.h"

#include "../stdRenderBabylonInternal.h"

#include <functional>
#include <vector>

using namespace std3DBabylonTest;
using namespace std3DBabylonOutputTest;
using namespace stdRenderBabylonInternal;
namespace gameShaders = stdBabylon::shaders;

TEST_GROUP(std3DBabylonOutputEffects);

void TEST_std3DBabylonOutputEffects_SETUP(void);
void TEST_std3DBabylonOutputEffects_TEAR_DOWN(void);

namespace
{
    using Refusal = std::function<void(SwapchainDevice& device)>;

    // Refuses the number-th texture of that size in the format of the sky light and the shafts, and all
    // after it.
    Refusal RefuseTextureFrom(uint32_t width, uint32_t height, size_t number)
    {
        return [width, height, number](SwapchainDevice& device)
        {
            device.refuseTexture = [width, height, number, numAsked = size_t{ 0 }](
                const render::TextureDesc& desc) mutable
            {
                return desc.width == width && desc.height == height
                    && desc.format == render::TextureFormat::Rgba16F && ++numAsked >= number;
            };
        };
    }

    Refusal RefusePipelineOf(const render::ShaderDesc& shader)
    {
        return [&shader](SwapchainDevice& device) { RefusePipeline(device, shader); };
    }

    void AssertShaftsAndFlare(const SwapchainDevice& device, bool bShafts, bool bFlare, const char* pMessage)
    {
        TEST_ASSERT_EQUAL_INT_MESSAGE(!bShafts, stdRenderBabylon_state.bShaftsSetupFailed, pMessage);
        TEST_ASSERT_EQUAL_INT_MESSAGE(!bFlare, stdRenderBabylon_state.bFlareSetupFailed, pMessage);
        TEST_ASSERT_EQUAL_INT_MESSAGE(bShafts, FrameUses(device, gameShaders::lightshaftCompositeFrag()), pMessage);
        TEST_ASSERT_EQUAL_INT_MESSAGE(bFlare, FrameUses(device, gameShaders::lensFlareFrag()), pMessage);
    }

    // With the shafts and the flare on and refuse in force: the first frame loses only those of the two
    // that are not left on and logs pError once. Two more frames, which could succeed, ask the device for
    // nothing and log nothing. Setting an option brings its effect back, and only that one.
    void AssertFailureLeavesOn(const Refusal& refuse, const char* pError, bool bShaftsLeft, bool bFlareLeft)
    {
        SwapchainDevice& device = OpenWindow();
        refuse(device);
        SetLightShafts();
        SetLensFlare();
        PresentScene(device);
        AssertShaftsAndFlare(device, bShaftsLeft, bFlareLeft, pError);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, CountErrors(pError), outputEffectsTest_errors.c_str());

        const std::string errors = outputEffectsTest_errors;
        const size_t numAsked    = device.numTexturesAsked + device.numPipelinesAsked;
        RefuseNothing(device);
        PresentScene(device);
        PresentScene(device);
        AssertShaftsAndFlare(device, bShaftsLeft, bFlareLeft, pError);
        TEST_ASSERT_EQUAL_STRING(errors.c_str(), outputEffectsTest_errors.c_str());
        TEST_ASSERT_EQUAL_size_t_MESSAGE(numAsked, device.numTexturesAsked + device.numPipelinesAsked, pError);

        SetLensFlare();
        PresentScene(device);
        AssertShaftsAndFlare(device, bShaftsLeft, true, pError);
        SetLightShafts();
        PresentScene(device);
        AssertShaftsAndFlare(device, true, true, pError);
        TEST_ASSERT_EQUAL_STRING(errors.c_str(), outputEffectsTest_errors.c_str());
        CloseWindow();
    }

    // Everything the sky light makes, with what it logs when it can't.
    struct SkyLightRefusal
    {
        Refusal refuse;
        const char* pError;
    };

    std::vector<SkyLightRefusal> SkyLightRefusals()
    {
        const char* const pPasses  = "could not create the sky-light passes";
        const char* const pTargets = "could not create the sky-light strength targets";
        return {
            { RefusePipelineOf(gameShaders::lightshaftMaskFrag()), pPasses },
            { RefusePipelineOf(gameShaders::lightshaftReduceFrag()), pPasses },
            { RefusePipelineOf(gameShaders::lightshaftStrengthFrag()), pPasses },
            { RefuseTextureFrom(1u, 1u, 1u), pTargets },
            { RefuseTextureFrom(1u, 1u, 2u), pTargets },
            { RefuseTextureFrom(32u, 24u, 1u), "could not create the 32x24 sky-light target" },
            { RefuseTextureFrom(16u, 12u, 1u), "could not create the 16x12 sky-light target" },
            { RefuseTextureFrom(1u, 1u, 3u), "could not create the 1x1 sky-light target" },
        };
    }

    // Presents with pfSetOption's effect on: its status line pLine comes once per option change, and only
    // from a present.
    void AssertReportedOncePerOptionChange(void (*pfSetOption)(), const char* pStart, const char* pLine)
    {
        SwapchainDevice& device = OpenWindow();
        StdGeneralTest_GetHostServices()->pStatusPrint = CaptureStatus;
        outputEffectsTest_status.clear();
        for ( size_t change = 1; change <= 2u; ++change )
        {
            pfSetOption();
            TEST_ASSERT_TRUE(Capture(device)); // without the effect, which hasn't run yet
            TEST_ASSERT_EQUAL_size_t(change - 1u, Count(outputEffectsTest_status, pStart));
            PresentScene(device);
            PresentScene(device);
            TEST_ASSERT_EQUAL_size_t_MESSAGE(change, Count(outputEffectsTest_status, pLine),
                outputEffectsTest_status.c_str());
        }
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, AFailedBloomIsNotTriedAgainUntilTheOptionIsSet)
{
    const bool& bFailed = stdRenderBabylon_state.bBloomSetupFailed;
    const render::ShaderDesc& composite = gameShaders::bloomCompositeFrag();

    const render::ShaderDesc aShaders[] = { gameShaders::bloomPrefilterFrag(), gameShaders::bloomDownsampleFrag(),
        gameShaders::bloomUpsampleFrag(), composite };
    for ( const render::ShaderDesc& shader : aShaders )
    {
        SwapchainDevice& device = OpenWindow();
        RefusePipeline(device, shader);
        AssertSetupFailureSticks(device, bFailed, "could not create the bloom passes", composite, SetBloom);
        TEST_ASSERT_EQUAL_size_t(0u, CountErrors("could not record the bloom"));
        CloseWindow();
    }

    // Its first level, its last one, and the target the chain gives it for the result.
    struct RefusedTarget
    {
        uint32_t width;
        uint32_t height;
        const char* pError; // of the effect itself
    };
    const RefusedTarget aTargets[] = { { 32u, 24u, "could not create the 32x24 bloom target" },
        { 2u, 2u, "could not create the 2x2 bloom target" }, { kWidth, kHeight, nullptr } };
    for ( const RefusedTarget& target : aTargets )
    {
        SwapchainDevice& device = OpenWindow();
        const size_t numTextures = device.GetTextureCount();
        RefuseTexture(device, target.width, target.height, stdRenderBabylon_GetColorFormat());
        AssertSetupFailureSticks(device, bFailed, "could not record the bloom; presenting without it", composite,
            SetBloom);
        TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the scratch texture could not be created"));
        TEST_ASSERT_EQUAL_size_t(target.pError ? 1u : 0u, CountWarnings("the effect 'bloom' failed and is skipped"));
        if ( target.pError )
        {
            TEST_ASSERT_EQUAL_size_t(1u, CountErrors(target.pError));
        }

        // Off, its result and levels are gone after an idle frame.
        TEST_ASSERT_EQUAL_size_t(numTextures + 6u, device.GetTextureCount());
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        PresentScene(device);
        TEST_ASSERT_EQUAL_size_t(numTextures, device.GetTextureCount());
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, BloomIsReportedOncePerOptionChangeWhenItRuns)
{
    AssertReportedOncePerOptionChange(SetBloom, "bloom on",
        "bloom on, strength 0.3; targets 32x24, 16x12, 8x6, 4x3, 2x2, composite 64x48.");
}

TEST(std3DBabylonOutputEffects, TheShaftsAndTheFlareAreReportedOncePerOptionChangeWhenTheyRun)
{
    AssertReportedOncePerOptionChange(SetLightShafts, "light shafts on",
        "light shafts on, level 1, strength 0.25; mask 32x24, 5 reduce levels, composite 64x48.");
    AssertReportedOncePerOptionChange(SetLensFlare, "lens flare on",
        "lens flare on, gain 0.65, 4 ghosts, target 64x48.");
}

TEST(std3DBabylonOutputEffects, AFailureOfTheShaftsAloneLeavesTheFlareOn)
{
    const char* const pPasses = "could not create the light-shaft passes";
    AssertFailureLeavesOn(RefusePipelineOf(gameShaders::lightshaftBlurFrag()), pPasses, false, true);
    AssertFailureLeavesOn(RefusePipelineOf(gameShaders::lightshaftCompositeFrag()), pPasses, false, true);

    // The second target of the half size is the blur's, the first one the sky light's mask.
    const Refusal refuse = RefuseTextureFrom(32u, 24u, 2u);
    AssertFailureLeavesOn(refuse, "could not create the 32x24 light-shaft target", false, true);
    AssertFailureLeavesOn(refuse, "could not record the light shafts; presenting without them", false, true);
}

TEST(std3DBabylonOutputEffects, AFailureOfTheFlareAloneLeavesTheShaftsOn)
{
    AssertFailureLeavesOn(RefusePipelineOf(gameShaders::lensFlareFrag()), "could not create the lens-flare pass",
        true, false);
}

TEST(std3DBabylonOutputEffects, AFailedSkyLightTurnsOffTheShaftsAndTheFlare)
{
    for ( const SkyLightRefusal& refusal : SkyLightRefusals() )
    {
        AssertFailureLeavesOn(refusal.refuse, refusal.pError, false, false);
        TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not record the light shafts; presenting without them"));
        TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not record the lens flare; presenting without it"));
        TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the effect 'light shafts' failed and is skipped"));
        TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the effect 'lens flare' failed and is skipped"));
    }
}

TEST(std3DBabylonOutputEffects, AFailedSkyLightTurnsOffOnlyWhatIsOn)
{
    for ( const SkyLightRefusal& refusal : SkyLightRefusals() )
    {
        SwapchainDevice* pDevice = &OpenWindow();
        refusal.refuse(*pDevice);
        AssertSetupFailureSticks(*pDevice, stdRenderBabylon_state.bShaftsSetupFailed, refusal.pError,
            gameShaders::lightshaftCompositeFrag(), SetLightShafts);
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bFlareSetupFailed);
        CloseWindow();

        pDevice = &OpenWindow();
        refusal.refuse(*pDevice);
        AssertSetupFailureSticks(*pDevice, stdRenderBabylon_state.bFlareSetupFailed, refusal.pError,
            gameShaders::lensFlareFrag(), SetLensFlare);
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bShaftsSetupFailed);
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, AFrameWithoutNormalsIsNoFailure)
{
    SwapchainDevice& device = OpenWindow();
    SetWaterRipples();
    SetAmbientOcclusion();
    SetMotionBlur();
    SetDepthOfField();
    SetLightShafts();
    SetLensFlare();
    SetBloom();
    PresentScene(device);
    AssertShaftsAndFlare(device, true, true, "with normals");
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::waterRipplesFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::ssaoCompositeFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::motionBlurFrag()));

    // Every back buffer has a normal target today, so this frame has to lose it by hand.
    const render::TextureHandle normals = stdRenderBabylon_state.normalTarget;
    bool bPresented = false;
    {
        babylon::log::CaptureSink sink;
        TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }));
        stdRenderBabylon_state.normalTarget = {};
        bPresented = stdRenderBabylon_PresentFrame();
        stdRenderBabylon_state.normalTarget = normals;
        KeepWarnings(sink);
    }
    TEST_ASSERT_TRUE(bPresented);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bWaterSetupFailed);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bSsaoSetupFailed);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bMotionBlurSetupFailed);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bShaftsSetupFailed);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bFlareSetupFailed);
    TEST_ASSERT_FALSE(FrameUses(device, gameShaders::waterRipplesFrag()));
    TEST_ASSERT_FALSE(FrameUses(device, gameShaders::ssaoFrag()));
    TEST_ASSERT_FALSE(FrameUses(device, gameShaders::ssaoCompositeFrag()));
    TEST_ASSERT_FALSE(FrameUses(device, gameShaders::motionBlurFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::dofCompositeFrag()));
    TEST_ASSERT_FALSE(FrameUses(device, gameShaders::lightshaftMaskFrag()));
    TEST_ASSERT_FALSE(FrameUses(device, gameShaders::lightshaftCompositeFrag()));
    TEST_ASSERT_FALSE(FrameUses(device, gameShaders::lensFlareFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::bloomCompositeFrag()));

    PresentScene(device);
    AssertShaftsAndFlare(device, true, true, "with normals again");
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::waterRipplesFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::ssaoCompositeFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::motionBlurFrag()));
    TEST_ASSERT_EQUAL_size_t(0u, CountErrors("water"));
    TEST_ASSERT_EQUAL_size_t(0u, CountErrors("ambient"));
    TEST_ASSERT_EQUAL_size_t(0u, CountErrors("motion blur"));
    TEST_ASSERT_EQUAL_size_t(0u, CountErrors("the light shafts"));
    TEST_ASSERT_EQUAL_size_t(0u, CountErrors("the lens flare"));
    TEST_ASSERT_EQUAL_size_t(0u, CountWarnings("postfx"));
}

TEST(std3DBabylonOutputEffects, AFailedWaterRippleIsNotTriedAgainUntilTheOptionIsSet)
{
    const bool& bFailed = stdRenderBabylon_state.bWaterSetupFailed;
    const render::ShaderDesc& shader = gameShaders::waterRipplesFrag();

    SwapchainDevice* pDevice = &OpenWindow();
    RefusePipeline(*pDevice, shader);
    AssertSetupFailureSticks(*pDevice, bFailed, "could not create the water-ripple pass", shader, SetWaterRipples);
    TEST_ASSERT_EQUAL_size_t(0u, CountErrors("could not record the water-ripple stage"));
    CloseWindow();

    // Its only target is the one the chain gives it for the result.
    pDevice = &OpenWindow();
    const size_t numTextures = pDevice->GetTextureCount();
    RefuseTexture(*pDevice, kWidth, kHeight, stdRenderBabylon_GetColorFormat());
    AssertSetupFailureSticks(*pDevice, bFailed, "could not record the water-ripple stage; presenting without it",
        shader, SetWaterRipples);
    TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the scratch texture could not be created"));

    // Off, that is gone after an idle frame.
    TEST_ASSERT_EQUAL_size_t(numTextures + 1u, pDevice->GetTextureCount());
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
    PresentScene(*pDevice);
    TEST_ASSERT_EQUAL_size_t(numTextures, pDevice->GetTextureCount());
}

TEST(std3DBabylonOutputEffects, AFailedWaterRippleLeavesTheEffectsAfterItOn)
{
    SwapchainDevice& device = OpenWindow();
    SetWaterRipples();
    SetAmbientOcclusion();
    SetBloom();
    RefusePipeline(device, gameShaders::waterRipplesFrag());
    for ( int frame = 0; frame < 3; ++frame )
    {
        PresentScene(device);
        TEST_ASSERT_FALSE(FrameUses(device, gameShaders::waterRipplesFrag()));
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::ssaoCompositeFrag()));
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::bloomCompositeFrag()));
    }
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("stdRenderBabylon: "));
}

TEST(std3DBabylonOutputEffects, WaterRipplesAreReportedOncePerOptionChangeWhenTheyRun)
{
    AssertReportedOncePerOptionChange(SetWaterRipples, "water ripples on",
        "water ripples on, amplitude 0.0025 of the height, scale 7, target 64x48.");
}

TEST(std3DBabylonOutputEffects, AFailedAmbientOcclusionIsNotTriedAgainUntilTheOptionIsSet)
{
    const bool& bFailed = stdRenderBabylon_state.bSsaoSetupFailed;
    const render::ShaderDesc& composite = gameShaders::ssaoCompositeFrag();

    const render::ShaderDesc aShaders[] = { gameShaders::ssaoFrag(), gameShaders::ssaoBlurFrag(), composite };
    for ( const render::ShaderDesc& shader : aShaders )
    {
        SwapchainDevice& device = OpenWindow();
        RefusePipeline(device, shader);
        AssertSetupFailureSticks(device, bFailed, "could not create the ambient-occlusion passes", composite,
            SetAmbientOcclusion);
        TEST_ASSERT_EQUAL_size_t(0u, CountErrors("could not record the ambient occlusion"));
        CloseWindow();
    }

    // Its two half-size targets, and the target the chain gives it for the result.
    struct RefusedTarget
    {
        Refusal refuse;
        size_t numErrors; // of the effect itself
    };
    const RefusedTarget aTargets[] = { { RefuseTextureFrom(32u, 24u, 1u), 1u },
        { RefuseTextureFrom(32u, 24u, 2u), 1u }, { RefuseTextureFrom(kWidth, kHeight, 1u), 0u } };
    for ( const RefusedTarget& target : aTargets )
    {
        SwapchainDevice& device = OpenWindow();
        const size_t numTextures = device.GetTextureCount();
        target.refuse(device);
        AssertSetupFailureSticks(device, bFailed, "could not record the ambient occlusion; presenting without it",
            composite, SetAmbientOcclusion);
        TEST_ASSERT_EQUAL_size_t(target.numErrors, CountErrors("could not create the 32x24 ambient-occlusion targets"));
        TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the scratch texture could not be created"));

        // Off, its result and its two targets are gone after an idle frame.
        TEST_ASSERT_EQUAL_size_t(numTextures + 3u, device.GetTextureCount());
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(0));
        PresentScene(device);
        TEST_ASSERT_EQUAL_size_t(numTextures, device.GetTextureCount());
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, AFailedAmbientOcclusionLeavesTheEffectsAfterItOn)
{
    SwapchainDevice& device = OpenWindow();
    SetAmbientOcclusion();
    SetMotionBlur();
    SetDepthOfField();
    SetBloom();
    RefusePipeline(device, gameShaders::ssaoBlurFrag());
    for ( int frame = 0; frame < 3; ++frame )
    {
        PresentScene(device);
        TEST_ASSERT_FALSE(FrameUses(device, gameShaders::ssaoFrag()));
        TEST_ASSERT_FALSE(FrameUses(device, gameShaders::ssaoCompositeFrag()));
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::motionBlurFrag()));
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::dofCompositeFrag()));
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::bloomCompositeFrag()));
    }
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("stdRenderBabylon: "));
}

TEST(std3DBabylonOutputEffects, AmbientOcclusionIsReportedOncePerOptionChangeWhenItRuns)
{
    AssertReportedOncePerOptionChange(SetAmbientOcclusion, "ambient occlusion on",
        "ambient occlusion on, level 1, 8 samples, radius 0.02; targets 32x24, composite 64x48.");
    AssertReportedOncePerOptionChange([] { TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(3)); }, "ambient occlusion on",
        "ambient occlusion on, level 3, 16 samples, radius 0.05; targets 32x24, composite 64x48.");
}

TEST(std3DBabylonOutputEffects, AFailedMotionBlurIsNotTriedAgainUntilTheOptionIsSet)
{
    const bool& bFailed = stdRenderBabylon_state.bMotionBlurSetupFailed;
    const render::ShaderDesc& shader = gameShaders::motionBlurFrag();

    SwapchainDevice* pDevice = &OpenWindow();
    RefusePipeline(*pDevice, shader);
    AssertSetupFailureSticks(*pDevice, bFailed, "could not create the motion-blur pass", shader, SetMotionBlur);
    TEST_ASSERT_EQUAL_size_t(0u, CountErrors("could not record the motion blur"));
    CloseWindow();

    // Its only target is the one the chain gives it for the result.
    pDevice = &OpenWindow();
    RefuseTexture(*pDevice, kWidth, kHeight, stdRenderBabylon_GetColorFormat());
    AssertSetupFailureSticks(*pDevice, bFailed, "could not record the motion blur; presenting without it", shader,
        SetMotionBlur);
    TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the scratch texture could not be created"));
}

TEST(std3DBabylonOutputEffects, AFailedDepthOfFieldIsNotTriedAgainUntilTheOptionIsSet)
{
    const bool& bFailed = stdRenderBabylon_state.bDofSetupFailed;
    const render::ShaderDesc& composite = gameShaders::dofCompositeFrag();

    const render::ShaderDesc aShaders[] = { gameShaders::dofGatherFrag(), composite };
    for ( const render::ShaderDesc& shader : aShaders )
    {
        SwapchainDevice& device = OpenWindow();
        RefusePipeline(device, shader);
        AssertSetupFailureSticks(device, bFailed, "could not create the depth-of-field passes", composite,
            SetDepthOfField);
        TEST_ASSERT_EQUAL_size_t(0u, CountErrors("could not record the depth of field"));
        CloseWindow();
    }

    // Its blur, and the target the chain gives it for the result.
    for ( const bool bBlur : { true, false } )
    {
        SwapchainDevice& device = OpenWindow();
        const size_t numTextures = device.GetTextureCount();
        RefuseTexture(device, bBlur ? 32u : kWidth, bBlur ? 24u : kHeight, stdRenderBabylon_GetColorFormat());
        AssertSetupFailureSticks(device, bFailed, "could not record the depth of field; presenting without it",
            composite, SetDepthOfField);
        TEST_ASSERT_EQUAL_size_t(bBlur ? 1u : 0u, CountErrors("could not create the 32x24 depth-of-field blur target"));
        TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the scratch texture could not be created"));

        // Off, its result and its blur are gone after an idle frame.
        TEST_ASSERT_EQUAL_size_t(numTextures + 2u, device.GetTextureCount());
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
        PresentScene(device);
        TEST_ASSERT_EQUAL_size_t(numTextures, device.GetTextureCount());
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, AFailureOfOneOfMotionBlurAndDepthOfFieldLeavesTheOtherOn)
{
    const render::ShaderDesc& motionBlur   = gameShaders::motionBlurFrag();
    const render::ShaderDesc& depthOfField = gameShaders::dofCompositeFrag();
    for ( const bool bMotionBlurFails : { true, false } )
    {
        SwapchainDevice& device = OpenWindow();
        SetMotionBlur();
        SetDepthOfField();
        SetBloom();
        RefusePipeline(device, bMotionBlurFails ? motionBlur : depthOfField);
        for ( int frame = 0; frame < 3; ++frame )
        {
            PresentScene(device);
            TEST_ASSERT_EQUAL_INT(!bMotionBlurFails, FrameUses(device, motionBlur));
            TEST_ASSERT_EQUAL_INT(bMotionBlurFails, FrameUses(device, depthOfField));
            TEST_ASSERT_TRUE(FrameUses(device, gameShaders::bloomCompositeFrag()));
        }
        TEST_ASSERT_EQUAL_size_t(1u, CountErrors("stdRenderBabylon: "));
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, MotionBlurAndDepthOfFieldAreReportedOncePerOptionChangeWhenTheyRun)
{
    AssertReportedOncePerOptionChange(SetMotionBlur, "motion blur on",
        "motion blur on, level 1, 8 taps, shutter 0.5, up to 0.96 px.");
    AssertReportedOncePerOptionChange(SetDepthOfField, "depth of field on",
        "depth of field on, gameplay, strength 1, focus 1.");
    AssertReportedOncePerOptionChange([]
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(true, false, 1.5f));
        std3D_SetFocus(2.0f, true, 0.0f);
    }, "depth of field on", "depth of field on, cutscenes, strength 1.5, focus 2.");
}

TEST(std3DBabylonOutputEffects, WithoutASampledDepthOnlyTheEffectsThatReadItAreLeftOut)
{
    SwapchainDevice& device = OpenWindow(false);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bDepthSampled);
    StdGeneralTest_GetHostServices()->pStatusPrint = CaptureStatus;
    outputEffectsTest_status.clear();
    SetWaterRipples();
    SetLightShafts();
    SetLensFlare();
    SetBloom();

    // On but with nothing to do yet, the motion blur and the depth of field say nothing.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(1));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(true, true, 1.0f));
    PresentScene(device);
    TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_errors.c_str());

    for ( size_t change = 1; change <= 2u; ++change )
    {
        SetAmbientOcclusion();
        SetMotionBlur();
        SetDepthOfField();
        for ( int frame = 0; frame < 3; ++frame )
        {
            PresentScene(device);
            TEST_ASSERT_FALSE(FrameUses(device, gameShaders::ssaoFrag()));
            TEST_ASSERT_FALSE(FrameUses(device, gameShaders::ssaoCompositeFrag()));
            TEST_ASSERT_FALSE(FrameUses(device, gameShaders::motionBlurFrag()));
            TEST_ASSERT_FALSE(FrameUses(device, gameShaders::dofGatherFrag()));
            TEST_ASSERT_FALSE(FrameUses(device, gameShaders::dofCompositeFrag()));
            TEST_ASSERT_TRUE(FrameUses(device, gameShaders::waterRipplesFrag()));
            AssertShaftsAndFlare(device, true, true, "without a sampled depth");
            TEST_ASSERT_TRUE(FrameUses(device, gameShaders::bloomCompositeFrag()));
        }
        TEST_ASSERT_EQUAL_size_t(change, CountErrors("ambient occlusion needs the scene's depth"));
        TEST_ASSERT_EQUAL_size_t(change, CountErrors("motion blur needs the scene's depth"));
        TEST_ASSERT_EQUAL_size_t(change, CountErrors("depth of field needs the scene's depth"));
        TEST_ASSERT_EQUAL_size_t(3u * change, CountErrors("stdRenderBabylon: "));
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bSsaoSetupFailed);
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bMotionBlurSetupFailed);
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bDofSetupFailed);
    }
    TEST_ASSERT_EQUAL_size_t(0u, Count(outputEffectsTest_status, "ambient occlusion on"));
    TEST_ASSERT_EQUAL_size_t(0u, Count(outputEffectsTest_status, "motion blur on"));
    TEST_ASSERT_EQUAL_size_t(0u, Count(outputEffectsTest_status, "depth of field on"));
    TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_warnings.c_str());
}
