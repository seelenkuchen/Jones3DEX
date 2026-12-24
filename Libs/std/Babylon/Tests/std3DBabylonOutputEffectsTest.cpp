// The std3DBabylonOutputEffects suite: the output effects when a pipeline, texture or sampler can't be
// made, and the resources they hold. A failed setup, and any failure of bloom, is not tried again until
// its option is set; every other failure is tried again with the next frame, and the chain warns once
// when an effect starts failing. The frame is presented either way.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

#include "../SmaaTextures.h"
#include "../stdRenderBabylonInternal.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>

#include <algorithm>
#include <cstdarg>
#include <iterator>

using namespace std3DBabylonTest;
using namespace stdRenderBabylonInternal;
namespace gameShaders = stdBabylon::shaders;
namespace postfx = babylon::postfx;

TEST_GROUP(std3DBabylonOutputEffects);

// The fixture of the std3DBabylonGpu group (std3DBabylonGpuTest.cpp).
void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

namespace
{
    constexpr uint32_t kWidth  = 64u;
    constexpr uint32_t kHeight = 48u;

    // The fragment shaders of Babylon's effects, which their module keeps private.
    render::ShaderDesc outputEffectsTest_vignetteShader;
    render::ShaderDesc outputEffectsTest_filmGrainShader;

    std::string outputEffectsTest_errors;   // what the adapter logged as errors
    std::string outputEffectsTest_status;   // what it logged as status, in a test that captures it
    std::string outputEffectsTest_warnings; // what Babylon warned about while presenting or capturing

    int J3DAPI CaptureError(const char* pFormat, ...)
    {
        char aLine[1024];
        va_list args;
        va_start(args, pFormat);
        const int length = std::vsnprintf(aLine, sizeof(aLine), pFormat, args);
        va_end(args);
        outputEffectsTest_errors += aLine;
        return length;
    }

    int J3DAPI CaptureStatus(const char* pFormat, ...)
    {
        char aLine[1024];
        va_list args;
        va_start(args, pFormat);
        const int length = std::vsnprintf(aLine, sizeof(aLine), pFormat, args);
        va_end(args);
        outputEffectsTest_status += aLine;
        return length;
    }

    size_t Count(const std::string& log, const char* pText)
    {
        size_t count = 0;
        for ( size_t at = log.find(pText); at != std::string::npos; at = log.find(pText, at + 1u) )
        {
            ++count;
        }
        return count;
    }

    size_t CountErrors(const char* pText)
    {
        return Count(outputEffectsTest_errors, pText);
    }

    size_t CountWarnings(const char* pText)
    {
        return Count(outputEffectsTest_warnings, pText);
    }

    void KeepWarnings(const babylon::log::CaptureSink& sink)
    {
        for ( const babylon::log::CapturedRecord& record : sink.records() )
        {
            outputEffectsTest_warnings += record.message + "\n";
        }
    }

    SwapchainDevice& UseWindowDevice(bool bSwapchain = true)
    {
        std::unique_ptr<SwapchainDevice> pOwned = std::make_unique<SwapchainDevice>(
            render::TextureFormat::Bgra8, bSwapchain);
        SwapchainDevice* pDevice = pOwned.get();
        UseDevice(std::move(pOwned));
        return *pDevice;
    }

    // std3D on a new device with a swapchain and every output effect off.
    SwapchainDevice& OpenWindow()
    {
        SwapchainDevice& device = UseWindowDevice();
        OpenStd3D(kWidth, kHeight);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        outputEffectsTest_errors.clear();
        outputEffectsTest_warnings.clear();
        return device;
    }

    void CloseWindow()
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        DropDevice();
    }

    // Presents one scene; the refusals' warnings are kept off the test output. The scene must reach
    // the window whatever failed.
    void PresentScene(SwapchainDevice& device)
    {
        device.aFrames.clear();
        int startResult  = 1;
        int updateResult = 1;
        {
            babylon::log::CaptureSink sink;
            startResult = std3D_StartScene();
            if ( startResult == 0 )
            {
                DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 32.0f, 48.0f, 0.5f, 0xFF3080C0u);
                std3D_EndScene();
                updateResult = stdDisplay_Update();
            }
            KeepWarnings(sink);
        }
        TEST_ASSERT_EQUAL_INT(0, startResult);
        TEST_ASSERT_EQUAL_INT(0, updateResult);
        TEST_ASSERT_EQUAL_size_t(1u, device.aFrames.size());

        size_t numWindowPasses = 0;
        for ( const render::Command& command : device.aFrames[0] )
        {
            const render::BeginPass* pBegin = std::get_if<render::BeginPass>(&command);
            numWindowPasses += pBegin && !pBegin->desc.colorTargets.empty()
                && pBegin->desc.colorTargets[0].target.isNull() ? 1u : 0u;
        }
        TEST_ASSERT_EQUAL_size_t(1u, numWindowPasses);
    }

    // The fragment shader effect draws with, read from its pipeline on a device of its own.
    render::ShaderDesc ReadShader(postfx::Effect& effect)
    {
        SwapchainDevice device;
        postfx::Resources resources(device);
        postfx::TargetPool targets(device);
        TEST_ASSERT_TRUE(resources.open());
        const render::TextureHandle input = device.createTexture(render::TextureDesc{ kWidth, kHeight, 1,
            render::TextureFormat::Rgba8, render::TextureUsage::Sampled });
        render::ShaderDesc shader;
        device.refusePipeline = [&shader](const render::PipelineDesc& desc)
        {
            shader = desc.fragmentShader;
            return false;
        };

        render::CommandList list = device.beginFrame();
        postfx::FrameInputs frame;
        postfx::PassContext pass{ list, resources, targets, frame, input, render::TextureFormat::Rgba8,
            kWidth, kHeight, render::TextureHandle{}, render::TextureFormat::Bgra8, kWidth, kHeight };
        TEST_ASSERT_TRUE(effect.record(pass));
        TEST_ASSERT_FALSE(shader.blobs.empty());
        effect.releaseResources();
        return shader;
    }

    // True when the last frame drew with fragment shader shader.
    bool FrameUses(const SwapchainDevice& device, const render::ShaderDesc& shader)
    {
        for ( const render::Command& command : device.aFrames.back() )
        {
            const render::SetPipeline* pSet = std::get_if<render::SetPipeline>(&command);
            const render::PipelineDesc* pDesc = pSet ? device.GetPipelineDesc(pSet->pipeline) : nullptr;
            if ( pDesc && pDesc->fragmentShader == shader )
            {
                return true;
            }
        }
        return false;
    }

    // Refuses the pipelines with fragment shader shader, only those for format when it is given.
    void RefusePipeline(SwapchainDevice& device, const render::ShaderDesc& shader,
        std::optional<render::TextureFormat> format = std::nullopt)
    {
        device.refusePipeline = [&shader, format](const render::PipelineDesc& desc)
        {
            return desc.fragmentShader == shader && (!format || desc.colorTargets[0].format == *format);
        };
    }

    // Refuses the textures of that size and format.
    void RefuseTexture(SwapchainDevice& device, uint32_t width, uint32_t height, render::TextureFormat format)
    {
        device.refuseTexture = [width, height, format](const render::TextureDesc& desc)
        {
            return desc.width == width && desc.height == height && desc.format == format;
        };
    }

    void RefuseNothing(SwapchainDevice& device)
    {
        device.refuseTexture  = nullptr;
        device.refuseSampler  = nullptr;
        device.refusePipeline = nullptr;
    }

    // With the refusal set: the first frame fails the setup or, for bloom, the recording and logs pMessage once, and two more
    // frames, which could succeed, neither ask the device for anything nor log it again. Setting the
    // option brings the effect, which draws with shader, back.
    void AssertSetupFailureSticks(SwapchainDevice& device, const bool& bFailed, const char* pMessage,
        const render::ShaderDesc& shader, void (*pfSetOption)())
    {
        pfSetOption();
        PresentScene(device);
        TEST_ASSERT_TRUE_MESSAGE(bFailed, pMessage);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, CountErrors(pMessage), outputEffectsTest_errors.c_str());
        TEST_ASSERT_FALSE_MESSAGE(FrameUses(device, shader), pMessage);

        RefuseNothing(device);
        const size_t numAsked = device.numTexturesAsked + device.numPipelinesAsked;
        for ( int frame = 0; frame < 2; ++frame )
        {
            PresentScene(device);
            TEST_ASSERT_TRUE_MESSAGE(bFailed, pMessage);
            TEST_ASSERT_FALSE_MESSAGE(FrameUses(device, shader), pMessage);
        }
        TEST_ASSERT_EQUAL_size_t_MESSAGE(numAsked, device.numTexturesAsked + device.numPipelinesAsked, pMessage);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, CountErrors(pMessage), pMessage);

        pfSetOption();
        PresentScene(device);
        TEST_ASSERT_FALSE_MESSAGE(bFailed, pMessage);
        TEST_ASSERT_TRUE_MESSAGE(FrameUses(device, shader), pMessage);
    }

    // With the refusal set: two frames go without the effect, which draws with shader, and it is back
    // with the first frame that can make what was missing. Babylon warns pWarning numWarnings times.
    void AssertFailureIsTriedAgain(SwapchainDevice& device, const bool& bFailed,
        const render::ShaderDesc& shader, const char* pWarning, size_t numWarnings)
    {
        for ( int frame = 0; frame < 2; ++frame )
        {
            PresentScene(device);
            TEST_ASSERT_FALSE(bFailed);
            TEST_ASSERT_FALSE(FrameUses(device, shader));
            TEST_ASSERT_TRUE(FrameUses(device, gameShaders::tonemapFrag()));
        }
        TEST_ASSERT_EQUAL_size_t_MESSAGE(numWarnings, CountWarnings(pWarning), outputEffectsTest_warnings.c_str());

        RefuseNothing(device);
        PresentScene(device);
        TEST_ASSERT_FALSE(bFailed);
        TEST_ASSERT_TRUE(FrameUses(device, shader));
        TEST_ASSERT_EQUAL_size_t(numWarnings, CountWarnings(pWarning));
    }

    void SetBloom()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.3f));
    }

    void SetSmaa()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(true));
    }

    void SetSharpening()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.3f));
    }

    void SetVignette()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    }

    void SetFilmGrain()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    }

    size_t CountPasses(const std::vector<render::Command>& aCommands)
    {
        return (size_t)std::count_if(aCommands.begin(), aCommands.end(),
            [](const render::Command& command) { return std::holds_alternative<render::BeginPass>(command); });
    }

    // The first texture a pass of the frame samples; null without one.
    render::TextureHandle FirstInput(const std::vector<render::Command>& aCommands)
    {
        for ( const render::Command& command : aCommands )
        {
            if ( const render::BindTexture* pBind = std::get_if<render::BindTexture>(&command) )
            {
                return pBind->texture;
            }
        }
        return {};
    }

    // Opens the frame owner alone on device, which must fail and leave nothing behind.
    void AssertOpenFails(SwapchainDevice& device)
    {
        bool bOpened = true;
        {
            babylon::log::CaptureSink sink;
            bOpened = stdRenderBabylon_Open(&device);
        }
        TEST_ASSERT_FALSE(bOpened);
        TEST_ASSERT_FALSE(stdRenderBabylon_IsOpen());
        TEST_ASSERT_EQUAL_size_t(0u, device.GetTextureCount());
        TEST_ASSERT_EQUAL_size_t(0u, device.GetSamplerCount());
        TEST_ASSERT_EQUAL_size_t(0u, device.GetPipelineCount());
    }

    // Captures the presented frame; false when the capture is refused. The refusals' warnings are kept
    // off the test output.
    bool Capture(SwapchainDevice& device)
    {
        const render::TextureHandle target = device.createTexture(render::TextureDesc{ kWidth, kHeight, 1,
            render::TextureFormat::Bgra8, render::TextureUsage::ColorTarget });
        TEST_ASSERT_FALSE(target.isNull());
        bool bCaptured = false;
        {
            babylon::log::CaptureSink sink;
            bCaptured = stdRenderBabylon_RenderPresentToTexture(target, kWidth, kHeight);
            KeepWarnings(sink);
        }
        device.destroyTexture(target);
        return bCaptured;
    }
}

TEST_SETUP(std3DBabylonOutputEffects)
{
    TEST_std3DBabylonGpu_SETUP();
    StdGeneralTest_GetHostServices()->pErrorPrint = CaptureError;
    outputEffectsTest_errors.clear();
    outputEffectsTest_warnings.clear();

    postfx::VignetteEffect vignette;
    postfx::FilmGrainEffect filmGrain;
    outputEffectsTest_vignetteShader  = ReadShader(vignette);
    outputEffectsTest_filmGrainShader = ReadShader(filmGrain);
}

TEST_TEAR_DOWN(std3DBabylonOutputEffects)
{
    TEST_std3DBabylonGpu_TEAR_DOWN();
}

TEST(std3DBabylonOutputEffects, AFailedSmaaSetupIsNotTriedAgainUntilTheOptionIsSet)
{
    const char* const pPasses = "could not create the anti-aliasing passes";
    const bool& bFailed = stdRenderBabylon_state.bSmaaSetupFailed;

    SwapchainDevice* pDevice = &OpenWindow();
    RefusePipeline(*pDevice, gameShaders::smaaEdgeFrag());
    AssertSetupFailureSticks(*pDevice, bFailed, pPasses, gameShaders::smaaBlendFrag(), SetSmaa);
    CloseWindow();

    pDevice = &OpenWindow();
    RefusePipeline(*pDevice, gameShaders::smaaWeightsFrag());
    AssertSetupFailureSticks(*pDevice, bFailed, pPasses, gameShaders::smaaBlendFrag(), SetSmaa);
    CloseWindow();

    pDevice = &OpenWindow();
    RefusePipeline(*pDevice, gameShaders::tonemapFrag(), render::TextureFormat::Rgba8);
    AssertSetupFailureSticks(*pDevice, bFailed, pPasses, gameShaders::smaaBlendFrag(), SetSmaa);
    CloseWindow();

    pDevice = &OpenWindow();
    RefuseTexture(*pDevice, stdSmaaTextures::kAreaTexWidth, stdSmaaTextures::kAreaTexHeight,
        render::TextureFormat::Rgba8);
    AssertSetupFailureSticks(*pDevice, bFailed, "could not create SMAA's area texture",
        gameShaders::smaaBlendFrag(), SetSmaa);
    CloseWindow();

    pDevice = &OpenWindow();
    RefuseTexture(*pDevice, stdSmaaTextures::kSearchTexWidth, stdSmaaTextures::kSearchTexHeight,
        render::TextureFormat::Rgba8);
    AssertSetupFailureSticks(*pDevice, bFailed, "could not create SMAA's search texture",
        gameShaders::smaaBlendFrag(), SetSmaa);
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
    const char* const pLine = "bloom on, strength 0.3; targets 32x24, 16x12, 8x6, 4x3, 2x2, composite 64x48.";
    SwapchainDevice& device = OpenWindow();
    StdGeneralTest_GetHostServices()->pStatusPrint = CaptureStatus;
    outputEffectsTest_status.clear();
    for ( size_t change = 1; change <= 2u; ++change )
    {
        SetBloom();
        TEST_ASSERT_TRUE(Capture(device)); // without bloom, which hasn't run yet
        TEST_ASSERT_EQUAL_size_t(change - 1u, Count(outputEffectsTest_status, "bloom on"));
        PresentScene(device);
        PresentScene(device);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(change, Count(outputEffectsTest_status, pLine), outputEffectsTest_status.c_str());
    }
}

TEST(std3DBabylonOutputEffects, ARefusedSmaaBlendPipelineOrTargetIsTriedAgainEachFrame)
{
    const char* const pSkipped = "the effect 'SMAA' failed and is skipped";

    SwapchainDevice* pDevice = &OpenWindow();
    SetSmaa();
    RefusePipeline(*pDevice, gameShaders::smaaBlendFrag());
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bSmaaSetupFailed, gameShaders::smaaBlendFrag(),
        pSkipped, 1u);
    CloseWindow();

    // The tone map's target can be made, SMAA's own two can't.
    pDevice = &OpenWindow();
    SetSmaa();
    pDevice->refuseTexture = [pDevice](const render::TextureDesc& desc)
    {
        return desc.width == kWidth && desc.height == kHeight && desc.format == render::TextureFormat::Rgba8
            && pDevice->GetTextureCount(kWidth, kHeight, desc.format) >= 1u;
    };
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bSmaaSetupFailed, gameShaders::smaaBlendFrag(),
        pSkipped, 1u);
    TEST_ASSERT_EQUAL_size_t(2u, CountErrors("could not create the 64x48 anti-aliasing targets"));
}

TEST(std3DBabylonOutputEffects, AFailedSharpeningOrCameraEffectSetupIsNotTriedAgainUntilTheOptionIsSet)
{
    SwapchainDevice* pDevice = &OpenWindow();
    RefusePipeline(*pDevice, gameShaders::tonemapFrag(), render::TextureFormat::Rgba8);
    AssertSetupFailureSticks(*pDevice, stdRenderBabylon_state.bCasSetupFailed,
        "could not set up sharpening; presenting without it", gameShaders::casFrag(), SetSharpening);
    CloseWindow();

    pDevice = &OpenWindow();
    RefusePipeline(*pDevice, gameShaders::tonemapFrag(), render::TextureFormat::Rgba8);
    AssertSetupFailureSticks(*pDevice, stdRenderBabylon_state.bFxSetupFailed,
        "could not set up the camera effects; presenting without them", outputEffectsTest_vignetteShader, SetVignette);
}

TEST(std3DBabylonOutputEffects, ARefusedSharpeningPipelineIsTriedAgainEachFrame)
{
    const char* const pSkipped = "the effect 'sharpening' failed and is skipped";

    SwapchainDevice* pDevice = &OpenWindow();
    SetSharpening();
    RefusePipeline(*pDevice, gameShaders::casFrag());
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bCasSetupFailed, gameShaders::casFrag(),
        pSkipped, 1u);
    CloseWindow();

    // After SMAA its image is presented without sharpening.
    pDevice = &OpenWindow();
    SetSmaa();
    SetSharpening();
    RefusePipeline(*pDevice, gameShaders::casFrag());
    PresentScene(*pDevice);
    TEST_ASSERT_TRUE(FrameUses(*pDevice, gameShaders::smaaBlendFrag()));
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bCasSetupFailed, gameShaders::casFrag(),
        pSkipped, 1u);
}

TEST(std3DBabylonOutputEffects, WithoutAScratchTargetTheToneMapWritesTheWindowAndTheEffectsAreTriedAgain)
{
    SwapchainDevice& device = OpenWindow();
    SetSmaa();
    SetSharpening();
    SetVignette();
    RefuseTexture(device, kWidth, kHeight, render::TextureFormat::Rgba8);
    AssertFailureIsTriedAgain(device, stdRenderBabylon_state.bCasSetupFailed, gameShaders::casFrag(),
        "the scratch texture could not be created", 2u);
    TEST_ASSERT_TRUE(FrameUses(device, gameShaders::smaaBlendFrag()));
    TEST_ASSERT_TRUE(FrameUses(device, outputEffectsTest_vignetteShader));
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bSmaaSetupFailed);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bFxSetupFailed);
}

TEST(std3DBabylonOutputEffects, AFailedCameraEffectIsLeftOutOfTheWindow)
{
    // The vignette's image reaches the window without the grain, and the other way round.
    SwapchainDevice* pDevice = &OpenWindow();
    SetVignette();
    SetFilmGrain();
    RefusePipeline(*pDevice, outputEffectsTest_filmGrainShader);
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bFxSetupFailed, outputEffectsTest_filmGrainShader,
        "the effect 'film grain' failed and is skipped", 1u);
    CloseWindow();

    pDevice = &OpenWindow();
    SetVignette();
    SetFilmGrain();
    RefusePipeline(*pDevice, outputEffectsTest_vignetteShader);
    PresentScene(*pDevice);
    TEST_ASSERT_TRUE(FrameUses(*pDevice, outputEffectsTest_filmGrainShader));
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bFxSetupFailed, outputEffectsTest_vignetteShader,
        "the effect 'vignette' failed and is skipped", 1u);
}

TEST(std3DBabylonOutputEffects, TheWindowAndCapturesRecordTheEffectsInTheSameOrder)
{
    SwapchainDevice& device = OpenWindow();
    SetSmaa();
    SetSharpening();
    SetVignette();
    SetFilmGrain();
    const render::ShaderDesc aOrder[] = { gameShaders::tonemapFrag(), gameShaders::smaaEdgeFrag(),
        gameShaders::smaaWeightsFrag(), gameShaders::smaaBlendFrag(), gameShaders::casFrag(),
        outputEffectsTest_vignetteShader, outputEffectsTest_filmGrainShader };

    // The last passes of the frame, one pipeline each.
    const auto assertOrder = [&device, &aOrder]
    {
        std::vector<render::ShaderDesc> aUsed;
        for ( const render::Command& command : device.aFrames.back() )
        {
            if ( const render::SetPipeline* pSet = std::get_if<render::SetPipeline>(&command) )
            {
                const render::PipelineDesc* pDesc = device.GetPipelineDesc(pSet->pipeline);
                TEST_ASSERT_NOT_NULL(pDesc);
                aUsed.push_back(pDesc->fragmentShader);
            }
        }
        TEST_ASSERT_TRUE(aUsed.size() >= std::size(aOrder));
        TEST_ASSERT_TRUE(std::equal(std::begin(aOrder), std::end(aOrder), aUsed.end() - std::size(aOrder)));
    };

    PresentScene(device);
    assertOrder();
    TEST_ASSERT_TRUE(Capture(device));
    assertOrder();
}

TEST(std3DBabylonOutputEffects, WithoutAGradingStripThePlainSceneIsPresented)
{
    // Refused before the first present, which is part of setting the display mode.
    SwapchainDevice& device = UseWindowDevice();
    RefuseTexture(device, 1024u, 32u, render::TextureFormat::Rgba8);
    {
        babylon::log::CaptureSink sink;
        OpenStd3D(kWidth, kHeight);
        KeepWarnings(sink);
    }
    TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
    for ( int frame = 0; frame < 2; ++frame )
    {
        PresentScene(device);
        TEST_ASSERT_FALSE(FrameUses(device, gameShaders::tonemapFrag()));
        TEST_ASSERT_TRUE(Capture(device));
        TEST_ASSERT_FALSE(FrameUses(device, gameShaders::tonemapFrag()));
        // The copy reads the back buffer and writes the capture target, in the frame's only pass.
        TEST_ASSERT_EQUAL_size_t(1u, CountPasses(device.aFrames.back()));
        TEST_ASSERT_TRUE(FirstInput(device.aFrames.back()) == stdRenderBabylon_GetColorTarget());
    }
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not create the 1024x32 color-grading lookup"));
    TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the effect 'tone map' failed and is skipped"));
}

TEST(std3DBabylonOutputEffects, OpenFailsAndLeavesNothingWithoutTheWindowPipelinesOrSamplers)
{
    SwapchainDevice& device = UseWindowDevice();

    RefusePipeline(device, gameShaders::tonemapFrag());
    AssertOpenFails(device);
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not create the final pass pipeline"));

    RefusePipeline(device, gameShaders::presentFrag()); // the HUD composite
    AssertOpenFails(device);
    TEST_ASSERT_EQUAL_size_t(2u, CountErrors("could not create the final pass pipeline"));

    RefuseNothing(device);
    device.refuseSampler = [](const render::SamplerDesc&) { return true; };
    AssertOpenFails(device);

    // Nothing sticks: the same device opens once it stops refusing.
    RefuseNothing(device);
    TEST_ASSERT_TRUE(stdRenderBabylon_Open(&device));
}

TEST(std3DBabylonOutputEffects, ClosingFreesEverythingAndOpeningAgainMakesTheSame)
{
    size_t aNumPipelines[2] = {};
    size_t aNumTextures[2]  = {};
    for ( int round = 0; round < 2; ++round )
    {
        SwapchainDevice& device = OpenWindow();
        SetBloom();
        SetSmaa();
        SetSharpening();
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
        PresentScene(device);
        TEST_ASSERT_TRUE(Capture(device));
        PresentScene(device);
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::bloomCompositeFrag()));
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::smaaBlendFrag()));
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::casFrag()));
        aNumPipelines[round] = device.GetPipelineCount();
        aNumTextures[round]  = device.GetTextureCount();

        CloseStd3D();
        stdRenderBabylon_Close();
        TEST_ASSERT_EQUAL_size_t(0u, device.GetTextureCount());
        TEST_ASSERT_EQUAL_size_t(0u, device.GetSamplerCount());
        TEST_ASSERT_EQUAL_size_t(0u, device.GetPipelineCount());
        DropDevice();
    }
    TEST_ASSERT_EQUAL_size_t(aNumPipelines[0], aNumPipelines[1]);
    TEST_ASSERT_EQUAL_size_t(aNumTextures[0], aNumTextures[1]);
}

TEST(std3DBabylonOutputEffects, OpenFailsWithoutThePostfxSamplersAlsoWithoutAWindow)
{
    SwapchainDevice& device = UseWindowDevice(false);

    // Each of the two in turn.
    device.refuseSampler = [](const render::SamplerDesc& desc) { return desc.minFilter == render::Filter::Linear; };
    AssertOpenFails(device);
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not open the postfx resources"));
    device.refuseSampler = [](const render::SamplerDesc& desc) { return desc.minFilter == render::Filter::Nearest; };
    AssertOpenFails(device);
    TEST_ASSERT_EQUAL_size_t(2u, CountErrors("could not open the postfx resources"));

    // The output chain has two of its own.
    size_t numSamplers = 0;
    device.refuseSampler = [&numSamplers](const render::SamplerDesc&) { return ++numSamplers > 2u; };
    AssertOpenFails(device);
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not open the output chain"));

    RefuseNothing(device);
    TEST_ASSERT_TRUE(stdRenderBabylon_Open(&device));
}

TEST(std3DBabylonOutputEffects, ACaptureGivesItsScratchTargetsBackOnEveryWayOut)
{
    // The two the effects read and write in turn, and SMAA's edges and weights. A target a capture kept
    // would make the next one create another.
    constexpr size_t kNumScratch = 4u;
    const auto numScratch = [](const SwapchainDevice& device)
    {
        return device.GetTextureCount(kWidth, kHeight, render::TextureFormat::Rgba8);
    };

    SwapchainDevice& device = OpenWindow();
    SetSmaa();
    SetVignette();
    SetFilmGrain();
    PresentScene(device);
    TEST_ASSERT_EQUAL_size_t(kNumScratch, numScratch(device));

    // The capture reuses the window's targets, with and without the camera effects.
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, numScratch(device));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, numScratch(device));

    // The grain on the capture target fails: the capture goes on without it.
    SetVignette();
    SetFilmGrain();
    stdRenderBabylon_state.pOutput->filmGrain.releaseResources();
    RefusePipeline(device, outputEffectsTest_filmGrainShader);
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_TRUE(FrameUses(device, outputEffectsTest_vignetteShader));
    TEST_ASSERT_FALSE(FrameUses(device, outputEffectsTest_filmGrainShader));
    TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the effect 'film grain' failed and is skipped"));
    RefuseNothing(device);
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_TRUE(FrameUses(device, outputEffectsTest_filmGrainShader));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, numScratch(device));

    // The HUD composite after them fails: its capture pipeline is made with the first HUD.
    stdRenderBabylon_state.bHudLayerDrawn = true;
    RefusePipeline(device, gameShaders::presentFrag());
    TEST_ASSERT_FALSE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not record the HUD composite"));
    RefuseNothing(device);
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, numScratch(device));
}

TEST_GROUP_RUNNER(std3DBabylonOutputEffects)
{
    RUN_TEST_CASE(std3DBabylonOutputEffects, AFailedSmaaSetupIsNotTriedAgainUntilTheOptionIsSet);
    RUN_TEST_CASE(std3DBabylonOutputEffects, AFailedBloomIsNotTriedAgainUntilTheOptionIsSet);
    RUN_TEST_CASE(std3DBabylonOutputEffects, BloomIsReportedOncePerOptionChangeWhenItRuns);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ARefusedSmaaBlendPipelineOrTargetIsTriedAgainEachFrame);
    RUN_TEST_CASE(std3DBabylonOutputEffects, AFailedSharpeningOrCameraEffectSetupIsNotTriedAgainUntilTheOptionIsSet);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ARefusedSharpeningPipelineIsTriedAgainEachFrame);
    RUN_TEST_CASE(std3DBabylonOutputEffects, WithoutAScratchTargetTheToneMapWritesTheWindowAndTheEffectsAreTriedAgain);
    RUN_TEST_CASE(std3DBabylonOutputEffects, AFailedCameraEffectIsLeftOutOfTheWindow);
    RUN_TEST_CASE(std3DBabylonOutputEffects, TheWindowAndCapturesRecordTheEffectsInTheSameOrder);
    RUN_TEST_CASE(std3DBabylonOutputEffects, WithoutAGradingStripThePlainSceneIsPresented);
    RUN_TEST_CASE(std3DBabylonOutputEffects, OpenFailsAndLeavesNothingWithoutTheWindowPipelinesOrSamplers);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ClosingFreesEverythingAndOpeningAgainMakesTheSame);
    RUN_TEST_CASE(std3DBabylonOutputEffects, OpenFailsWithoutThePostfxSamplersAlsoWithoutAWindow);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ACaptureGivesItsScratchTargetsBackOnEveryWayOut);
}
