// The std3DBabylonOutputEffects suite: the tone map, SMAA and sharpening when a pipeline, texture or
// sampler can't be made, and the resources they hold. A failed setup is not tried again until its
// option is set; every other failure is tried again with the next frame. The frame is presented
// either way.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

#include "../SmaaTextures.h"
#include "../stdRenderBabylonInternal.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>

#include <cstdarg>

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

    std::string outputEffectsTest_errors; // what the adapter logged as errors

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

    size_t CountErrors(const char* pText)
    {
        size_t count = 0;
        for ( size_t at = outputEffectsTest_errors.find(pText); at != std::string::npos;
              at = outputEffectsTest_errors.find(pText, at + 1u) )
        {
            ++count;
        }
        return count;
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
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        outputEffectsTest_errors.clear();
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

    // With the refusal set: the first frame fails the setup and logs pMessage once, and two more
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

    // With the refusal set: every frame goes without the effect, and it is back with the first frame
    // that can make what was missing.
    void AssertFailureIsTriedAgain(SwapchainDevice& device, const bool& bFailed,
        const render::ShaderDesc& shader)
    {
        for ( int frame = 0; frame < 2; ++frame )
        {
            PresentScene(device);
            TEST_ASSERT_FALSE(bFailed);
            TEST_ASSERT_FALSE(FrameUses(device, shader));
        }
        TEST_ASSERT_EQUAL_size_t(2u, CountErrors("presenting without it"));

        RefuseNothing(device);
        PresentScene(device);
        TEST_ASSERT_FALSE(bFailed);
        TEST_ASSERT_TRUE(FrameUses(device, shader));
        TEST_ASSERT_EQUAL_size_t(2u, CountErrors("presenting without it"));
    }

    void SetSmaa()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(true));
    }

    void SetSharpening()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.3f));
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
        }
        device.destroyTexture(target);
        return bCaptured;
    }

    // One effect alone on a device, without std3D: its input, the shared objects and three outputs, the
    // last one the swapchain, each in another format.
    class EffectBench
    {
    public:
        static constexpr size_t kNumOutputs = 3;

        EffectBench()
            : device(render::TextureFormat::R10G10B10A2)
            , resources(device)
            , targets(device)
        {
        }

        void Open()
        {
            TEST_ASSERT_TRUE(resources.open());
            const render::TextureUsage usage = render::TextureUsage::ColorTarget | render::TextureUsage::Sampled;
            input = device.createTexture(render::TextureDesc{ kWidth, kHeight, 1, render::TextureFormat::Rgba8, usage });
            aOutputs[0] = device.createTexture(render::TextureDesc{ kWidth, kHeight, 1, aFormats[0], usage });
            aOutputs[1] = device.createTexture(render::TextureDesc{ kWidth, kHeight, 1, aFormats[1], usage });
            gradingLut  = device.createTexture(render::TextureDesc{ 1024u, 32u, 1, render::TextureFormat::Rgba8,
                render::TextureUsage::Sampled });
            TEST_ASSERT_EQUAL_size_t(4u, device.GetTextureCount());
        }

        // Records effect into output i and submits it. True when it was recorded; anything the device
        // or the effect warns about fails the test.
        bool Record(postfx::Effect& effect, size_t i)
        {
            std::string warnings;
            bool bRecorded  = false;
            bool bSubmitted = false;
            {
                babylon::log::CaptureSink sink;
                render::CommandList list = device.beginFrame();
                postfx::FrameInputs frame;
                postfx::PassContext pass{ list, resources, targets, frame, input, render::TextureFormat::Rgba8,
                    kWidth, kHeight, aOutputs[i], aFormats[i], kWidth, kHeight };
                bRecorded  = effect.record(pass);
                bSubmitted = device.submit(list);
                targets.endFrame();
                for ( const babylon::log::CapturedRecord& record : sink.records() )
                {
                    warnings += record.message;
                }
            }
            TEST_ASSERT_TRUE(bSubmitted);
            TEST_ASSERT_EQUAL_STRING("", warnings.c_str());
            return bRecorded;
        }

        // The format and shader of the pass that wrote output i in the last frame, its last one.
        void AssertLastPass(size_t i, const render::ShaderDesc& shader) const
        {
            const render::BeginPass* pLast = nullptr;
            const render::PipelineDesc* pPipeline = nullptr;
            for ( const render::Command& command : device.aFrames.back() )
            {
                if ( const render::BeginPass* pBegin = std::get_if<render::BeginPass>(&command) )
                {
                    pLast = pBegin;
                }
                else if ( const render::SetPipeline* pSet = std::get_if<render::SetPipeline>(&command) )
                {
                    pPipeline = device.GetPipelineDesc(pSet->pipeline);
                }
            }
            TEST_ASSERT_NOT_NULL(pLast);
            TEST_ASSERT_NOT_NULL(pPipeline);
            TEST_ASSERT_TRUE(pLast->desc.colorTargets[0].target == aOutputs[i]);
            TEST_ASSERT_TRUE(pPipeline->colorTargets[0].format == aFormats[i]);
            TEST_ASSERT_TRUE(pPipeline->fragmentShader == shader);
        }

        // The sampler of fragment texture slot in the last frame's last pass.
        render::SamplerHandle LastSampler(uint32_t slot) const
        {
            render::SamplerHandle sampler;
            for ( const render::Command& command : device.aFrames.back() )
            {
                const render::BindTexture* pBind = std::get_if<render::BindTexture>(&command);
                if ( pBind && pBind->slot == slot )
                {
                    sampler = pBind->sampler;
                }
            }
            return sampler;
        }

        SwapchainDevice device;
        postfx::Resources resources;
        postfx::TargetPool targets;
        render::TextureHandle input;
        render::TextureHandle gradingLut;
        render::TextureHandle aOutputs[kNumOutputs]; // the last one stays null: the swapchain
        const render::TextureFormat aFormats[kNumOutputs] = { render::TextureFormat::Rgba8,
            render::TextureFormat::Bgra8, render::TextureFormat::R10G10B10A2 };
    };

    // effect writes each format with a pipeline of its own, made once, beside numShared pipelines and
    // numTextures textures (scratch targets apart) that don't depend on the format; releasing frees
    // them all, twice is once, and the effect then works again.
    void AssertOnePipelinePerFormat(EffectBench& bench, postfx::Effect& effect,
        const render::ShaderDesc& lastShader, size_t numShared, size_t numTextures)
    {
        const size_t numOwnTextures = bench.device.GetTextureCount();
        for ( int round = 0; round < 2; ++round )
        {
            for ( int repeat = 0; repeat < 2; ++repeat )
            {
                for ( size_t i = 0; i < EffectBench::kNumOutputs; ++i )
                {
                    TEST_ASSERT_TRUE(bench.Record(effect, i));
                    bench.AssertLastPass(i, lastShader);
                    const size_t numFormats = repeat == 0 ? i + 1u : EffectBench::kNumOutputs;
                    TEST_ASSERT_EQUAL_size_t(numShared + numFormats, bench.device.GetPipelineCount());
                }
            }
            TEST_ASSERT_EQUAL_size_t(numOwnTextures + numTextures + bench.targets.textureCount(),
                bench.device.GetTextureCount());

            effect.releaseResources();
            effect.releaseResources();
            bench.targets.releaseAll();
            TEST_ASSERT_EQUAL_size_t(0u, bench.device.GetPipelineCount());
            TEST_ASSERT_EQUAL_size_t(numOwnTextures, bench.device.GetTextureCount());
        }
    }
}

TEST_SETUP(std3DBabylonOutputEffects)
{
    TEST_std3DBabylonGpu_SETUP();
    StdGeneralTest_GetHostServices()->pErrorPrint = CaptureError;
    outputEffectsTest_errors.clear();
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

TEST(std3DBabylonOutputEffects, ARefusedSmaaBlendPipelineOrTargetIsTriedAgainEachFrame)
{
    SwapchainDevice* pDevice = &OpenWindow();
    SetSmaa();
    RefusePipeline(*pDevice, gameShaders::smaaBlendFrag());
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bSmaaSetupFailed, gameShaders::smaaBlendFrag());
    CloseWindow();

    pDevice = &OpenWindow();
    SetSmaa();
    RefuseTexture(*pDevice, kWidth, kHeight, render::TextureFormat::Rgba8);
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bSmaaSetupFailed, gameShaders::smaaBlendFrag());
    TEST_ASSERT_EQUAL_size_t(2u, CountErrors("could not create the 64x48 anti-aliasing targets"));
}

TEST(std3DBabylonOutputEffects, AFailedSharpeningSetupIsNotTriedAgainUntilTheOptionIsSet)
{
    const char* const pSetup = "could not set up sharpening; presenting without it";

    SwapchainDevice* pDevice = &OpenWindow();
    RefusePipeline(*pDevice, gameShaders::tonemapFrag(), render::TextureFormat::Rgba8);
    AssertSetupFailureSticks(*pDevice, stdRenderBabylon_state.bCasSetupFailed, pSetup, gameShaders::casFrag(),
        SetSharpening);
    CloseWindow();

    pDevice = &OpenWindow();
    RefuseTexture(*pDevice, kWidth, kHeight, render::TextureFormat::Rgba8);
    AssertSetupFailureSticks(*pDevice, stdRenderBabylon_state.bCasSetupFailed, pSetup, gameShaders::casFrag(),
        SetSharpening);
}

TEST(std3DBabylonOutputEffects, ARefusedSharpeningPipelineIsTriedAgainEachFrame)
{
    SwapchainDevice* pDevice = &OpenWindow();
    SetSharpening();
    RefusePipeline(*pDevice, gameShaders::casFrag());
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bCasSetupFailed, gameShaders::casFrag());
    CloseWindow();

    // After SMAA the fallback is the tone map alone, as without it.
    pDevice = &OpenWindow();
    SetSmaa();
    SetSharpening();
    RefusePipeline(*pDevice, gameShaders::casFrag());
    AssertFailureIsTriedAgain(*pDevice, stdRenderBabylon_state.bCasSetupFailed, gameShaders::casFrag());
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
        SetSmaa();
        SetSharpening();
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
        PresentScene(device);
        TEST_ASSERT_TRUE(Capture(device));
        PresentScene(device);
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

    RefuseNothing(device);
    TEST_ASSERT_TRUE(stdRenderBabylon_Open(&device));
}

TEST(std3DBabylonOutputEffects, ACaptureGivesItsScratchTargetsBackOnEveryWayOut)
{
    // SMAA's edges and weights, and the vignette's output for the grain. A target a capture kept would
    // make the next one create another.
    constexpr size_t kNumScratch = 3u;

    SwapchainDevice& device = OpenWindow();
    SetSmaa();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    PresentScene(device);
    TEST_ASSERT_EQUAL_size_t(kNumScratch, stdRenderBabylon_GetPostfxTargetCountForTest());

    // The capture reuses the window's targets, with and without the camera effects.
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, stdRenderBabylon_GetPostfxTargetCountForTest());
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, stdRenderBabylon_GetPostfxTargetCountForTest());

    // The grain on the capture target fails: its pipeline is the only one the capture still lacks.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    stdRenderBabylon_state.pPostfxGrain->releaseResources();
    device.refusePipeline = [](const render::PipelineDesc&) { return true; };
    TEST_ASSERT_FALSE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not record the camera effects"));
    RefuseNothing(device);
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, stdRenderBabylon_GetPostfxTargetCountForTest());

    // The HUD composite after them fails: its capture pipeline is made with the first HUD.
    stdRenderBabylon_state.bHudLayerDrawn = true;
    RefusePipeline(device, gameShaders::presentFrag());
    TEST_ASSERT_FALSE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(1u, CountErrors("could not record the HUD composite"));
    RefuseNothing(device);
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_EQUAL_size_t(kNumScratch, stdRenderBabylon_GetPostfxTargetCountForTest());
}

TEST(std3DBabylonOutputEffects, TheToneMapHasOnePipelinePerOutputFormatAndPresentation)
{
    EffectBench bench;
    bench.Open();
    StdRenderBabylonToneMapEffect effect;
    StdRenderBabylonToneMapSettings settings;

    // Without a grading strip there is no tone map, and nothing is made or recorded.
    effect.setSettings(settings);
    TEST_ASSERT_FALSE(bench.Record(effect, 0));
    TEST_ASSERT_TRUE(bench.device.aFrames.back().empty());
    TEST_ASSERT_EQUAL_size_t(0u, bench.device.GetPipelineCount());

    settings.gradingLut = bench.gradingLut;
    effect.setSettings(settings);
    AssertOnePipelinePerFormat(bench, effect, gameShaders::tonemapFrag(), 0u, 0u);

    // Making a pipeline ahead leaves nothing to make for the recording.
    TEST_ASSERT_TRUE(effect.prepare(bench.device, bench.aFormats[1]));
    TEST_ASSERT_EQUAL_size_t(1u, bench.device.GetPipelineCount());
    TEST_ASSERT_TRUE(bench.Record(effect, 1));
    TEST_ASSERT_EQUAL_size_t(1u, bench.device.GetPipelineCount());

    // The scene is read texel by texel unless the settings ask for filtering, the strip always filtered.
    TEST_ASSERT_TRUE(bench.LastSampler(0) == bench.resources.nearestClamp());
    TEST_ASSERT_TRUE(bench.LastSampler(1) == bench.resources.linearClamp());
    settings.bLinearScene = true;
    effect.setSettings(settings);
    TEST_ASSERT_TRUE(bench.Record(effect, 1));
    TEST_ASSERT_TRUE(bench.LastSampler(0) == bench.resources.linearClamp());
    TEST_ASSERT_TRUE(bench.LastSampler(1) == bench.resources.linearClamp());

    // The legacy presentation has its own shader in the same format, and needs no strip.
    settings.gradingLut          = {};
    settings.bLegacyPresentation = true;
    effect.setSettings(settings);
    TEST_ASSERT_TRUE(bench.Record(effect, 1));
    bench.AssertLastPass(1, gameShaders::presentFrag());
    TEST_ASSERT_EQUAL_size_t(2u, bench.device.GetPipelineCount());
    effect.releaseResources();
}

TEST(std3DBabylonOutputEffects, SmaaHasOneBlendPipelinePerOutputFormat)
{
    EffectBench bench;
    bench.Open();
    StdRenderBabylonSmaaEffect effect;
    AssertOnePipelinePerFormat(bench, effect, gameShaders::smaaBlendFrag(), 2u, 2u);
}

TEST(std3DBabylonOutputEffects, SharpeningHasOnePipelinePerOutputFormatAndIsActiveAboveZero)
{
    EffectBench bench;
    bench.Open();
    StdRenderBabylonSharpeningEffect effect;
    TEST_ASSERT_FALSE(effect.active());
    effect.setStrength(0.3f);
    TEST_ASSERT_TRUE(effect.active());
    AssertOnePipelinePerFormat(bench, effect, gameShaders::casFrag(), 0u, 0u);
}

TEST_GROUP_RUNNER(std3DBabylonOutputEffects)
{
    RUN_TEST_CASE(std3DBabylonOutputEffects, AFailedSmaaSetupIsNotTriedAgainUntilTheOptionIsSet);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ARefusedSmaaBlendPipelineOrTargetIsTriedAgainEachFrame);
    RUN_TEST_CASE(std3DBabylonOutputEffects, AFailedSharpeningSetupIsNotTriedAgainUntilTheOptionIsSet);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ARefusedSharpeningPipelineIsTriedAgainEachFrame);
    RUN_TEST_CASE(std3DBabylonOutputEffects, OpenFailsAndLeavesNothingWithoutTheWindowPipelinesOrSamplers);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ClosingFreesEverythingAndOpeningAgainMakesTheSame);
    RUN_TEST_CASE(std3DBabylonOutputEffects, OpenFailsWithoutThePostfxSamplersAlsoWithoutAWindow);
    RUN_TEST_CASE(std3DBabylonOutputEffects, ACaptureGivesItsScratchTargetsBackOnEveryWayOut);
    RUN_TEST_CASE(std3DBabylonOutputEffects, TheToneMapHasOnePipelinePerOutputFormatAndPresentation);
    RUN_TEST_CASE(std3DBabylonOutputEffects, SmaaHasOneBlendPipelinePerOutputFormat);
    RUN_TEST_CASE(std3DBabylonOutputEffects, SharpeningHasOnePipelinePerOutputFormatAndIsActiveAboveZero);
}
