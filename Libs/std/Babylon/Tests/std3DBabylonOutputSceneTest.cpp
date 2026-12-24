// The std3DBabylonOutputScene suite: the scene a present keeps for later captures, which show it
// whatever option was set since and never run an Hdr effect of the output chain. The chain borrows a
// texture of the back buffer or of a scene stage, so it must have let go of it before that texture is
// destroyed. The device warns about a destroyed texture, and any warning fails the test.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

#include "../stdRenderBabylonInternal.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

using namespace std3DBabylonTest;
using namespace stdRenderBabylonInternal;

TEST_GROUP(std3DBabylonOutputScene);

// The fixture of the std3DBabylonGpu group (std3DBabylonGpuTest.cpp).
void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

TEST_SETUP(std3DBabylonOutputScene)
{
    TEST_std3DBabylonGpu_SETUP();
}

TEST_TEAR_DOWN(std3DBabylonOutputScene)
{
    TEST_std3DBabylonGpu_TEAR_DOWN();
}

namespace gameShaders = stdBabylon::shaders;

namespace
{
    constexpr uint32_t kSize = 64u;

    // What happens to a stage's target when the stage is set off, and when the back buffer is freed.
    enum class TargetLife
    {
        Back,   // stays, and goes with the back buffer
        Option, // goes in both cases
        Pooled, // stays, a scratch target of the chain that it frees by itself
    };

    // A stage that can leave the scene the chain keeps: how to set it on and off, and its target.
    struct SceneStage
    {
        const char* pName;
        void (*pfSet)(bool bOn);
        render::TextureHandle (*pfTarget)();
        TargetLife life = TargetLife::Back;
    };

    void SetPostPass(bool bOn)
    {
        stdRenderBabylon_ClearPostPasses();
        if ( bOn )
        {
            TEST_ASSERT_TRUE(stdRenderBabylon_AddPostPass(std3DBabylonTest::shaders::postInvertFrag()));
        }
    }

    // Where an Hdr effect of the output chain leaves its image, when it is the last one that ran.
    render::TextureHandle ChainScene()
    {
        return stdRenderBabylon_state.pOutput->chain.sceneResult();
    }

    const SceneStage aSceneStages[] = {
        { "post pass", SetPostPass, [] { return stdRenderBabylon_state.aPostTargets[0]; },
            TargetLife::Option },
        { "water ripples", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(bOn)); },
            [] { return stdRenderBabylon_state.waterColorTarget; } },
        { "contact shadows", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(bOn)); },
            [] { return stdRenderBabylon_state.contactShadowColorTarget; } },
        { "character shadows", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(bOn)); },
            [] { return stdRenderBabylon_state.shadowColorTarget; } },
        { "SSAO", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(bOn ? 1 : 0)); },
            ChainScene, TargetLife::Pooled },
        { "motion blur", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(bOn ? 1 : 0)); },
            ChainScene, TargetLife::Pooled },
        { "depth of field",
            [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(bOn, bOn, 1.0f)); },
            ChainScene, TargetLife::Pooled },
        { "light shafts", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(bOn ? 1 : 0)); },
            ChainScene, TargetLife::Pooled },
        { "lens flare", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(bOn)); },
            ChainScene, TargetLife::Pooled },
        { "bloom", [](bool bOn) { TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(bOn ? 0.3f : 0.0f)); },
            ChainScene, TargetLife::Pooled },
    };

    // std3D on a new device with a swapchain and every effect off.
    SwapchainDevice& OpenWindow()
    {
        std::unique_ptr<SwapchainDevice> pOwned = std::make_unique<SwapchainDevice>();
        SwapchainDevice* const pDevice = pOwned.get();
        UseDevice(std::move(pOwned));
        OpenStd3D(kSize, kSize);
        for ( const SceneStage& stage : aSceneStages )
        {
            stage.pfSet(false);
        }
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        stdRenderBabylon_SetProjection(90.0f, 0.1f, 100.0f);
        return *pDevice;
    }

    void CloseWindow()
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        DropDevice();
    }

    // Presents two frames in which every stage that is on finds work: sky, water, a caster in front of
    // a wall, a focus and a turning camera.
    void PresentScene()
    {
        for ( int frame = 0; frame < 2; ++frame )
        {
            const float yaw = 0.07f * (float)frame;
            const float aCamera[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
                0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
            stdRenderBabylon_SetFocus(1.0f, false, 0.1f, 100.0f, 0.016f);
            std3D_SetFrameTime(0.016f);
            stdRenderBabylon_SetCameraTransform(aCamera, false);
            RenderScene([]
            {
                const float wallDepth = SceneDepthForEyeDepth(2.0f, 0.1f, 100.0f);
                DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 32.0f, 32.0f, 0.9f, 0xFFFFFFFFu);
                DrawQuad(nullptr, STD3D_RS_SURFACE_WATER, 0.0f, 32.0f, 32.0f, 64.0f, 0.5f, 0xFF3080C0u);
                DrawQuad(nullptr, (Std3DRenderState)0, 32.0f, 0.0f, 64.0f, 64.0f, wallDepth, 0xFF909090u);
                DrawQuad(nullptr, STD3D_RS_SHADOW_CASTER, 30.0f, 42.0f, 33.0f, 45.0f, wallDepth, 0xFFCC3030u);
                const float aCaster[12] = { 0.766f, 2.5f, 0.7f, 0.966f, 2.5f, 0.7f, 0.966f, 2.5f, 0.9f,
                    0.766f, 2.5f, 0.9f };
                std3D_AddShadowCasterPolygon(aCaster, 4u);
            });
        }
    }

    // Captures the presented frame without a warning and returns the capture's commands.
    std::vector<render::Command> Capture(SwapchainDevice& device, const char* pName)
    {
        const render::TextureHandle target = device.createTexture(render::TextureDesc{ kSize, kSize, 1,
            render::TextureFormat::Bgra8, render::TextureUsage::ColorTarget });
        bool bCaptured = false;
        std::string warnings;
        {
            babylon::log::CaptureSink sink;
            bCaptured = stdRenderBabylon_RenderPresentToTexture(target, kSize, kSize);
            for ( const babylon::log::CapturedRecord& record : sink.records() )
            {
                warnings += record.message;
            }
        }
        device.destroyTexture(target);
        TEST_ASSERT_TRUE_MESSAGE(bCaptured, pName);
        TEST_ASSERT_EQUAL_STRING_MESSAGE("", warnings.c_str(), pName);
        return device.aFrames.back();
    }

    // The capture is one pass, the tone map from scene.
    void AssertCaptureReads(SwapchainDevice& device, render::TextureHandle scene, const char* pName)
    {
        size_t numPasses = 0;
        render::TextureHandle input;
        for ( const render::Command& command : Capture(device, pName) )
        {
            const render::BindTexture* pBind = std::get_if<render::BindTexture>(&command);
            if ( pBind && pBind->slot == 0 )
            {
                input = pBind->texture;
            }
            numPasses += std::holds_alternative<render::BeginPass>(command) ? 1u : 0u;
        }
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, numPasses, pName);
        TEST_ASSERT_FALSE_MESSAGE(scene.isNull(), pName);
        TEST_ASSERT_TRUE_MESSAGE(input == scene, pName);
    }

    bool IsLive(render::TextureHandle texture)
    {
        return !ReadTexture(texture, 0).empty();
    }

    // How often the submitted frames drew with fragment shader shader.
    size_t CountDraws(const SwapchainDevice& device, const render::ShaderDesc& shader)
    {
        size_t count = 0;
        for ( const std::vector<render::Command>& aCommands : device.aFrames )
        {
            for ( const render::Command& command : aCommands )
            {
                const render::SetPipeline* pSet = std::get_if<render::SetPipeline>(&command);
                const render::PipelineDesc* pDesc = pSet ? device.GetPipelineDesc(pSet->pipeline) : nullptr;
                count += pDesc && pDesc->fragmentShader == shader ? 1u : 0u;
            }
        }
        return count;
    }

    bool LastRunHas(std::string_view name)
    {
        const std::vector<std::string_view>& aRun = stdRenderBabylon_state.pOutput->chain.lastRun();
        return std::find(aRun.begin(), aRun.end(), name) != aRun.end();
    }

    // Presents with stage alone on a new device and returns its target, which the chain then keeps.
    render::TextureHandle PresentStage(const SceneStage& stage)
    {
        stage.pfSet(true);
        PresentScene();
        const render::TextureHandle target = stage.pfTarget();
        TEST_ASSERT_FALSE_MESSAGE(target.isNull(), stage.pName);
        TEST_ASSERT_TRUE_MESSAGE(stdRenderBabylon_GetPresentSource() == target, stage.pName);
        TEST_ASSERT_TRUE_MESSAGE(stdRenderBabylon_state.pOutput->chain.sceneResult() == target, stage.pName);
        return target;
    }
}

TEST(std3DBabylonOutputScene, CapturesReadWhatTheLastPresentKeptAndRunNoStageAgain)
{
    for ( const SceneStage& stage : aSceneStages )
    {
        SwapchainDevice& device = OpenWindow();
        const render::TextureHandle target = PresentStage(stage);
        AssertCaptureReads(device, target, stage.pName);
        AssertCaptureReads(device, target, stage.pName);
        CloseWindow();
    }
}

TEST(std3DBabylonOutputScene, ANewBackBufferEndsTheKeptSceneOfEveryStage)
{
    for ( const SceneStage& stage : aSceneStages )
    {
        SwapchainDevice& device = OpenWindow();
        const render::TextureHandle target = PresentStage(stage);

        TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(32u, 32u, nullptr));
        TEST_ASSERT_EQUAL_INT_MESSAGE(stage.life == TargetLife::Pooled, IsLive(target), stage.pName);
        TEST_ASSERT_TRUE_MESSAGE(stdRenderBabylon_state.pOutput->chain.sceneResult().isNull(), stage.pName);
        AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), stage.pName);

        // The next present makes the stage's target anew, and captures read that one.
        PresentScene();
        AssertCaptureReads(device, stage.pfTarget(), stage.pName);
        CloseWindow();
    }
}

TEST(std3DBabylonOutputScene, AStageSetOffStaysInCapturesUntilTheNextPresent)
{
    for ( const SceneStage& stage : aSceneStages )
    {
        SwapchainDevice& device = OpenWindow();
        const render::TextureHandle target = PresentStage(stage);
        stage.pfSet(false);

        // Without the texture it was presented from, only the scene before the stage is left to show.
        const bool bKept = stage.life != TargetLife::Option;
        TEST_ASSERT_EQUAL_INT_MESSAGE(bKept, IsLive(target), stage.pName);
        AssertCaptureReads(device, bKept ? target : stdRenderBabylon_GetColorTarget(), stage.pName);
        AssertCaptureReads(device, bKept ? target : stdRenderBabylon_GetColorTarget(), stage.pName);

        PresentScene();
        TEST_ASSERT_TRUE_MESSAGE(stdRenderBabylon_GetPresentSource() == stdRenderBabylon_GetColorTarget(), stage.pName);
        AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), stage.pName);

        // Resizing afterwards frees the targets that stayed.
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(32u, 32u, nullptr));
        AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), stage.pName);
        CloseWindow();
    }
}

TEST(std3DBabylonOutputScene, AStageSetOnIsNotInCapturesUntilTheNextPresent)
{
    for ( const SceneStage& stage : aSceneStages )
    {
        SwapchainDevice& device = OpenWindow();
        PresentScene();
        stage.pfSet(true);
        AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), stage.pName);

        PresentScene();
        const render::TextureHandle target = stage.pfTarget();
        TEST_ASSERT_FALSE_MESSAGE(target == stdRenderBabylon_GetColorTarget(), stage.pName);
        AssertCaptureReads(device, target, stage.pName);
        CloseWindow();
    }
}

TEST(std3DBabylonOutputScene, OnlyAPresentRunsBloom)
{
    const render::ShaderDesc& composite = gameShaders::bloomCompositeFrag();
    SwapchainDevice& device = OpenWindow();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.3f));
    device.aFrames.clear();
    PresentScene(); // two frames
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, composite));

    // Captures of the last frame, also after the option was set to another strength and to off.
    const render::TextureHandle scene = stdRenderBabylon_GetPresentSource();
    AssertCaptureReads(device, scene, "presented");
    AssertCaptureReads(device, scene, "again");
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.5f));
    AssertCaptureReads(device, scene, "stronger");
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
    AssertCaptureReads(device, scene, "off");
    TEST_ASSERT_TRUE(LastRunHas("bloom")); // still that of the present
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, composite));
}

TEST(std3DBabylonOutputScene, OnlyAPresentRunsAmbientOcclusion)
{
    const render::ShaderDesc& composite = gameShaders::ssaoCompositeFrag();
    SwapchainDevice& device = OpenWindow();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(2));

    // Neither a capture without a kept scene nor a flush. Not even its pipelines are made.
    device.aFrames.clear();
    const size_t numPipelinesAsked = device.numPipelinesAsked;
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "without a kept scene");
    TEST_ASSERT_EQUAL_size_t(numPipelinesAsked, device.numPipelinesAsked);
    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }));
    TEST_ASSERT_TRUE(stdRenderBabylon_FlushFrame());
    TEST_ASSERT_EQUAL_size_t(0u, CountDraws(device, composite));

    PresentScene(); // two frames
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, composite));
    AssertCaptureReads(device, ChainScene(), "presented");
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, composite));
}

TEST(std3DBabylonOutputScene, OnlyAPresentRunsMotionBlurAndDepthOfField)
{
    const render::ShaderDesc& motionBlur = gameShaders::motionBlurFrag();
    const render::ShaderDesc& gather     = gameShaders::dofGatherFrag();
    SwapchainDevice& device = OpenWindow();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(1));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(true, true, 1.0f));

    // Neither a capture without a kept scene nor a flush, though there is motion and a focus. Not even
    // their pipelines are made.
    device.aFrames.clear();
    PresentScene(); // two frames, the first one without motion
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(32u, 32u, nullptr));
    TEST_ASSERT_EQUAL_size_t(1u, CountDraws(device, motionBlur));
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, gather));
    const size_t numPipelinesAsked = device.numPipelinesAsked;
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "without a kept scene");
    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }));
    TEST_ASSERT_TRUE(stdRenderBabylon_FlushFrame());
    TEST_ASSERT_EQUAL_size_t(1u, CountDraws(device, motionBlur));
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, gather));

    // The next present does: the motion and the focus are still those of the last camera.
    TEST_ASSERT_TRUE(stdRenderBabylon_PresentFrame());
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, motionBlur));
    TEST_ASSERT_EQUAL_size_t(3u, CountDraws(device, gather));
    AssertCaptureReads(device, ChainScene(), "presented");
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, motionBlur));
    TEST_ASSERT_EQUAL_size_t(3u, CountDraws(device, gather));
    TEST_ASSERT_EQUAL_size_t(numPipelinesAsked, device.numPipelinesAsked);
}

TEST(std3DBabylonOutputScene, ACaptureWithoutAKeptSceneRunsNoBloomAndTheNextPresentDoes)
{
    const render::ShaderDesc& composite = gameShaders::bloomCompositeFrag();
    SwapchainDevice& device = OpenWindow();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.3f));
    SetPostPass(true);

    // Nothing was presented from this back buffer yet. Not even bloom's pipelines are made.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(32u, 32u, nullptr));
    TEST_ASSERT_TRUE(stdRenderBabylon_state.pOutput->chain.sceneResult().isNull());
    device.aFrames.clear();
    const size_t numPipelinesAsked = device.numPipelinesAsked;
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "before a present");
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "before a present, again");
    TEST_ASSERT_FALSE(LastRunHas("bloom"));
    TEST_ASSERT_TRUE(LastRunHas("tone map"));
    TEST_ASSERT_EQUAL_size_t(numPipelinesAsked, device.numPipelinesAsked);

    PresentScene();
    TEST_ASSERT_TRUE(LastRunHas("bloom"));
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, composite));

    // Bloom's result is the chain's own, but the post pass's target it was made from goes.
    const render::TextureHandle scene = stdRenderBabylon_GetPresentSource();
    TEST_ASSERT_FALSE(scene == stdRenderBabylon_state.aPostTargets[0]);
    SetPostPass(false);
    TEST_ASSERT_TRUE(IsLive(scene));
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "without the borrowed texture");
    TEST_ASSERT_FALSE(LastRunHas("bloom"));
    TEST_ASSERT_EQUAL_size_t(2u, CountDraws(device, composite));

    PresentScene();
    TEST_ASSERT_TRUE(LastRunHas("bloom"));
    TEST_ASSERT_EQUAL_size_t(4u, CountDraws(device, composite));
}

TEST(std3DBabylonOutputScene, ACaptureAfterAnOptionChangeShowsThePresentedImage)
{
    if ( !OpenGpuStd3D(32u, 16u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }
    const auto present = []
    {
        RenderScene([]
        {
            DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 32.0f, 16.0f, 0.9f, 0xFF203040u);
            DrawQuad(nullptr, (Std3DRenderState)0, 12.0f, 4.0f, 20.0f, 12.0f, 0.5f, 0xFFFFFFFFu);
        });
    };
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.5f));
    present();
    const std::vector<std::byte> aPresented = CapturePresented(32u, 16u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
    TEST_ASSERT_TRUE(CapturePresented(32u, 16u) == aPresented);

    present();
    TEST_ASSERT_FALSE(CapturePresented(32u, 16u) == aPresented);
}

TEST(std3DBabylonOutputScene, TheBackBufferItselfIsLetGoWhereverItIsMadeAnew)
{
    SwapchainDevice& device = OpenWindow();

    // Before the first present there is no kept scene; the capture shows the back buffer.
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "before a present");

    PresentScene();
    const render::TextureHandle first = stdRenderBabylon_GetColorTarget();
    AssertCaptureReads(device, first, "presented");
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(32u, 32u, nullptr));
    TEST_ASSERT_FALSE(IsLive(first));
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "resized");

    PresentScene();
    const render::TextureHandle second = stdRenderBabylon_GetColorTarget();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(0.5f));
    TEST_ASSERT_FALSE(IsLive(second));
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "render scale");

    // While a frame is recorded the old target lives until the submit; the present uses the new one.
    PresentScene();
    const render::TextureHandle third = stdRenderBabylon_GetColorTarget();
    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 1.0f, 0.0f, 0.0f, 1.0f }));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetBackBufferSize(48u, 48u, nullptr));
    TEST_ASSERT_TRUE(IsLive(third));
    TEST_ASSERT_TRUE(stdRenderBabylon_PresentFrame());
    TEST_ASSERT_FALSE(IsLive(third));
    AssertCaptureReads(device, stdRenderBabylon_GetColorTarget(), "resized in a frame");

    // Without a back buffer there is nothing to capture.
    stdRenderBabylon_FreeBackBuffer();
    TEST_ASSERT_TRUE(stdRenderBabylon_state.pOutput->chain.sceneResult().isNull());
}

TEST(std3DBabylonOutputScene, ACaptureHasTheGrainOfThePresentedFrame)
{
    SwapchainDevice& device = OpenWindow();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    PresentScene();

    // The grain is the last pass; its block starts with the frame index.
    const auto grainFrame = [](const std::vector<render::Command>& aCommands)
    {
        uint32_t index = ~0u;
        for ( const render::Command& command : aCommands )
        {
            if ( const render::PushUniforms* pUniforms = std::get_if<render::PushUniforms>(&command) )
            {
                std::memcpy(&index, pUniforms->data.data(), sizeof(index));
            }
        }
        return index;
    };
    TEST_ASSERT_EQUAL_UINT32(2u, stdRenderBabylon_state.grainFrame);
    TEST_ASSERT_EQUAL_UINT32(2u, grainFrame(Capture(device, "same time")));

    // The game time moves on for the next frame, which isn't presented yet.
    std3D_SetFrameTime(0.016f);
    TEST_ASSERT_EQUAL_UINT32(3u, stdRenderBabylon_state.grainFrame);
    TEST_ASSERT_EQUAL_UINT32(2u, grainFrame(Capture(device, "later")));
}

TEST(std3DBabylonOutputScene, ACaptureShowsWhatWasDrawnIntoTheBackBufferSinceThePresent)
{
    if ( !OpenGpuStd3D(16u, 8u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }
    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 1.0f, 0.0f, 0.0f, 1.0f }));
    TEST_ASSERT_TRUE(stdRenderBabylon_PresentFrame());
    std3DBabylonGpuTest_pixels = CapturePresented(16u, 8u);
    AssertPixel(8u, 4u, 255, 0, 0, 255);

    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 1.0f, 1.0f }));
    TEST_ASSERT_TRUE(stdRenderBabylon_FlushFrame());
    std3DBabylonGpuTest_pixels = CapturePresented(16u, 8u);
    AssertPixel(8u, 4u, 0, 0, 255, 255);
}

TEST_GROUP_RUNNER(std3DBabylonOutputScene)
{
    RUN_TEST_CASE(std3DBabylonOutputScene, CapturesReadWhatTheLastPresentKeptAndRunNoStageAgain);
    RUN_TEST_CASE(std3DBabylonOutputScene, ANewBackBufferEndsTheKeptSceneOfEveryStage);
    RUN_TEST_CASE(std3DBabylonOutputScene, AStageSetOffStaysInCapturesUntilTheNextPresent);
    RUN_TEST_CASE(std3DBabylonOutputScene, AStageSetOnIsNotInCapturesUntilTheNextPresent);
    RUN_TEST_CASE(std3DBabylonOutputScene, OnlyAPresentRunsBloom);
    RUN_TEST_CASE(std3DBabylonOutputScene, OnlyAPresentRunsAmbientOcclusion);
    RUN_TEST_CASE(std3DBabylonOutputScene, OnlyAPresentRunsMotionBlurAndDepthOfField);
    RUN_TEST_CASE(std3DBabylonOutputScene, ACaptureWithoutAKeptSceneRunsNoBloomAndTheNextPresentDoes);
    RUN_TEST_CASE(std3DBabylonOutputScene, ACaptureAfterAnOptionChangeShowsThePresentedImage);
    RUN_TEST_CASE(std3DBabylonOutputScene, TheBackBufferItselfIsLetGoWhereverItIsMadeAnew);
    RUN_TEST_CASE(std3DBabylonOutputScene, ACaptureHasTheGrainOfThePresentedFrame);
    RUN_TEST_CASE(std3DBabylonOutputScene, ACaptureShowsWhatWasDrawnIntoTheBackBufferSinceThePresent);
}
