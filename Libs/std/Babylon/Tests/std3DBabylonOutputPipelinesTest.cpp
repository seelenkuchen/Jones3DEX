// The std3DBabylonOutputPipelines suite: the adapter's output effects one by one, without std3D. Each
// keeps one pipeline per output format, or its fixed set for the scene's format when it runs on the
// scene, frees what it made and is active only with its setting.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

#include "../stdRenderBabylonInternal.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>

using namespace std3DBabylonTest;
using namespace stdRenderBabylonInternal;
namespace gameShaders = stdBabylon::shaders;
namespace postfx = babylon::postfx;

TEST_GROUP(std3DBabylonOutputPipelines);

TEST_SETUP(std3DBabylonOutputPipelines)
{
}

TEST_TEAR_DOWN(std3DBabylonOutputPipelines)
{
}

namespace
{
    constexpr uint32_t kWidth  = 64u;
    constexpr uint32_t kHeight = 48u;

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

TEST(std3DBabylonOutputPipelines, TheToneMapHasOnePipelinePerOutputFormat)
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
    effect.releaseResources();
}

TEST(std3DBabylonOutputPipelines, SmaaHasOneBlendPipelinePerOutputFormatAndIsActiveWhileEnabled)
{
    EffectBench bench;
    bench.Open();
    StdRenderBabylonSmaaEffect effect;
    TEST_ASSERT_FALSE(effect.active());
    effect.setEnabled(true);
    TEST_ASSERT_TRUE(effect.active());
    AssertOnePipelinePerFormat(bench, effect, gameShaders::smaaBlendFrag(), 2u, 2u);
}

TEST(std3DBabylonOutputPipelines, SharpeningHasOnePipelinePerOutputFormatAndIsActiveAboveZero)
{
    EffectBench bench;
    bench.Open();
    StdRenderBabylonSharpeningEffect effect;
    TEST_ASSERT_FALSE(effect.active());
    effect.setStrength(0.3f);
    TEST_ASSERT_TRUE(effect.active());
    AssertOnePipelinePerFormat(bench, effect, gameShaders::casFrag(), 0u, 0u);
}

TEST(std3DBabylonOutputPipelines, BloomHasFourPipelinesAndFiveLevelsAndIsActiveAboveZero)
{
    EffectBench bench;
    bench.Open();
    const size_t numOwnTextures = bench.device.GetTextureCount();
    StdRenderBabylonBloomEffect effect(bench.aFormats[0]);
    TEST_ASSERT_TRUE(effect.stage() == postfx::Stage::Hdr);
    TEST_ASSERT_FALSE(effect.active());
    effect.setStrength(0.3f);
    TEST_ASSERT_TRUE(effect.active());

    for ( int round = 0; round < 2; ++round )
    {
        // Making the pipelines ahead leaves nothing to make for the recording.
        TEST_ASSERT_TRUE(effect.prepare(bench.device));
        for ( int repeat = 0; repeat < 2; ++repeat )
        {
            TEST_ASSERT_TRUE(bench.Record(effect, 0));
            bench.AssertLastPass(0, gameShaders::bloomCompositeFrag());
            TEST_ASSERT_EQUAL_size_t(4u, bench.device.GetPipelineCount());
            TEST_ASSERT_EQUAL_size_t(5u, bench.targets.textureCount());
            TEST_ASSERT_EQUAL_size_t(numOwnTextures + 5u, bench.device.GetTextureCount());
        }

        // The scene is read texel by texel, the blurred level filtered.
        TEST_ASSERT_TRUE(bench.LastSampler(0) == bench.resources.nearestClamp());
        TEST_ASSERT_TRUE(bench.LastSampler(1) == bench.resources.linearClamp());

        effect.releaseResources();
        effect.releaseResources();
        bench.targets.releaseAll();
        TEST_ASSERT_EQUAL_size_t(0u, bench.device.GetPipelineCount());
        TEST_ASSERT_EQUAL_size_t(numOwnTextures, bench.device.GetTextureCount());
    }
}

TEST_GROUP_RUNNER(std3DBabylonOutputPipelines)
{
    RUN_TEST_CASE(std3DBabylonOutputPipelines, BloomHasFourPipelinesAndFiveLevelsAndIsActiveAboveZero);
    RUN_TEST_CASE(std3DBabylonOutputPipelines, TheToneMapHasOnePipelinePerOutputFormat);
    RUN_TEST_CASE(std3DBabylonOutputPipelines, SmaaHasOneBlendPipelinePerOutputFormatAndIsActiveWhileEnabled);
    RUN_TEST_CASE(std3DBabylonOutputPipelines, SharpeningHasOnePipelinePerOutputFormatAndIsActiveAboveZero);
}
