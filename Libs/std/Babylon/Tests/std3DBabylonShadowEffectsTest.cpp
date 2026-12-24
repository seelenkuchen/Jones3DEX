// The contact, level and character shadows in the output chain: when they run, and what is left when something
// they need can't be made. A failure of the contact shadows is logged once and sticks until the option is set;
// the other two are only left out of the frame that failed. Tests of the std3DBabylonOutputEffects group, whose
// fixture and runner are in std3DBabylonOutputEffectsTest.cpp.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonOutputTestSupport.h"

#include "../stdRenderBabylonInternal.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>

#include <vector>

using namespace std3DBabylonTest;
using namespace std3DBabylonOutputTest;
using namespace stdRenderBabylonInternal;
namespace gameShaders = stdBabylon::shaders;
namespace postfx = babylon::postfx;

TEST_GROUP(std3DBabylonOutputEffects);

void TEST_std3DBabylonOutputEffects_SETUP(void);
void TEST_std3DBabylonOutputEffects_TEAR_DOWN(void);

namespace
{
    const char* const kContactFailure = "could not record the contact-shadow stage; presenting without it";
    const char* const kReceiveFailure = "the effect 'shadow receive' failed and is skipped";

    // The fragment shaders of effect in the order of its passes, read from its pipelines on a device of its
    // own; Babylon's module keeps them private.
    std::vector<render::ShaderDesc> ReadShaders(postfx::Effect& effect)
    {
        SwapchainDevice device;
        postfx::Resources resources(device);
        postfx::TargetPool targets(device);
        TEST_ASSERT_TRUE(resources.open());
        const render::TextureDesc desc{ kWidth, kHeight, 1, render::TextureFormat::Rgba16F,
            render::TextureUsage::Sampled | render::TextureUsage::ColorTarget };
        const render::TextureHandle input  = device.createTexture(desc);
        const render::TextureHandle output = device.createTexture(desc);
        std::vector<render::ShaderDesc> aShaders;
        device.refusePipeline = [&aShaders](const render::PipelineDesc& pipeline)
        {
            aShaders.push_back(pipeline.fragmentShader);
            return false;
        };

        render::CommandList list = device.beginFrame();
        postfx::FrameInputs frame;
        frame.depth   = input;
        frame.normals = input;
        postfx::PassContext pass{ list, resources, targets, frame, input, desc.format, kWidth, kHeight, output,
            desc.format, kWidth, kHeight };
        TEST_ASSERT_TRUE(effect.record(pass));
        effect.releaseResources();
        return aShaders;
    }

    // The mask, its blur, the history and the composite.
    std::vector<render::ShaderDesc> ContactShaders()
    {
        postfx::ContactShadowSettings settings;
        settings.historyHalfLife = 0.1f;
        postfx::ContactShadowEffect effect;
        effect.setSettings(settings);
        const std::vector<render::ShaderDesc> aShaders = ReadShaders(effect);
        TEST_ASSERT_EQUAL_size_t(4u, aShaders.size());
        return aShaders;
    }

    render::ShaderDesc ReceiveShader()
    {
        SwapchainDevice device;
        postfx::ShadowMapInput map;
        map.texture        = device.createTexture(render::TextureDesc{ 1u, 1u, 1u, render::TextureFormat::Rgba8,
            render::TextureUsage::Sampled });
        map.compareSampler = device.createSampler(render::SamplerDesc{});
        map.mapSize        = 1u;
        postfx::ShadowReceiveEffect effect;
        effect.setShadowMap(map);
        std::vector<render::ShaderDesc> aShaders;
        {
            babylon::log::CaptureSink sink; // the map is another device's
            aShaders = ReadShaders(effect);
        }
        TEST_ASSERT_EQUAL_size_t(1u, aShaders.size());
        return aShaders[0];
    }

    // OpenWindow() with the three options and the water off.
    SwapchainDevice& OpenSceneWindow(bool bSampledDepth = true)
    {
        SwapchainDevice& device = OpenWindow(bSampledDepth);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(false));
        return device;
    }

    void SetCamera(float yaw)
    {
        const float aCamera[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
        std3D_SetFrameTime(0.016f);
        std3D_SetCameraTransform(aCamera, false);
    }

    void SetContactShadows()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(true));
        SetCamera(0.0f);
    }

    // The character shadows and a level that casts.
    void SetShadows()
    {
        const float aLedge[9] = { 0.7f, 2.3f, 1.0f, 1.1f, 2.3f, 1.0f, 1.1f, 2.8f, 1.0f };
        std3D_SetStaticShadowCasters(aLedge, 3u);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
        SetCamera(0.0f);
    }

    enum class Caster { None, Good, Broken };

    // Presents a floor and a character, which is submitted as a caster or not, or as one no light fits around.
    void PresentCharacter(SwapchainDevice& device, Caster caster = Caster::Good)
    {
        device.aFrames.clear();
        int startResult  = 1;
        int updateResult = 1;
        {
            babylon::log::CaptureSink sink;
            startResult = std3D_StartScene();
            if ( startResult == 0 )
            {
                DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 64.0f, 48.0f, 0.5f, 0xFF3080C0u);
                DrawQuad(nullptr, STD3D_RS_SHADOW_CASTER, 30.0f, 20.0f, 34.0f, 30.0f, 0.4f, 0xFFCC3030u);
                const float x0 = caster == Caster::Broken ? -3.0e38f : 0.766f;
                const float x1 = caster == Caster::Broken ? 3.0e38f : 0.966f;
                const float aCaster[12] = { x0, 2.5f, 0.7f, x1, 2.5f, 0.7f, x1, 2.5f, 0.9f, x0, 2.5f, 0.9f };
                if ( caster != Caster::None )
                {
                    std3D_AddShadowCasterPolygon(aCaster, 4u);
                }
                std3D_EndScene();
                updateResult = stdDisplay_Update();
            }
            KeepWarnings(sink);
        }
        TEST_ASSERT_EQUAL_INT(0, startResult);
        TEST_ASSERT_EQUAL_INT(0, updateResult);
        TEST_ASSERT_EQUAL_size_t(1u, device.aFrames.size());
        TEST_ASSERT_TRUE(FrameUses(device, gameShaders::tonemapFrag()));
    }

    // Whether a pass of the last frame receives from pMap: it compares with the map in slot 3.
    bool Receives(const SwapchainDevice& device, const babylon::shadow::DirectionalShadowMap* pMap)
    {
        for ( const render::Command& command : device.aFrames.back() )
        {
            const render::BindTexture* pBind = std::get_if<render::BindTexture>(&command);
            if ( pBind && pMap && pBind->slot == 3u && pBind->texture == pMap->texture() )
            {
                return true;
            }
        }
        return false;
    }

    void AssertReceives(const SwapchainDevice& device, bool bLevel, bool bCharacter, const char* pMessage)
    {
        TEST_ASSERT_EQUAL_INT_MESSAGE(bLevel, Receives(device, stdRenderBabylon_state.pLevelShadowMap.get()), pMessage);
        TEST_ASSERT_EQUAL_INT_MESSAGE(bCharacter, Receives(device, stdRenderBabylon_state.pShadowMap.get()), pMessage);
    }

    // Refuses the number-th scene-sized texture of that format, and all after it.
    void RefuseSceneTextureFrom(SwapchainDevice& device, render::TextureFormat format, size_t number)
    {
        device.refuseTexture = [format, number, numAsked = size_t{ 0 }](const render::TextureDesc& desc) mutable
        {
            return desc.width == kWidth && desc.height == kHeight && desc.format == format && ++numAsked >= number;
        };
    }
}

TEST(std3DBabylonOutputEffects, AFailedContactShadowIsNotTriedAgainUntilTheOptionIsSet)
{
    const bool& bFailed = stdRenderBabylon_state.bContactShadowsSetupFailed;
    const std::vector<render::ShaderDesc> aShaders = ContactShaders();

    const char* const apPipelines[] = { "the mask pipeline could not be created", "the blur pipeline could not be created",
        "the temporal pipeline could not be created", "the composite pipeline could not be created" };
    for ( size_t i = 0; i < aShaders.size(); ++i )
    {
        SwapchainDevice& device = OpenSceneWindow();
        RefusePipeline(device, aShaders[i]);
        AssertSetupFailureSticks(device, bFailed, kContactFailure, aShaders[3], SetContactShadows);
        TEST_ASSERT_EQUAL_size_t(1u, CountErrors("stdRenderBabylon: "));
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, CountWarnings(apPipelines[i]), outputEffectsTest_warnings.c_str());
        TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("the effect 'contact shadows' failed and is skipped"));
        CloseWindow();
    }

    // The mask and its blur, the target the chain gives it for the result, and the two of the history.
    struct RefusedTarget
    {
        render::TextureFormat format;
        size_t number;
        const char* pWarning;
        bool bOfTheEffect;
    };
    const RefusedTarget aTargets[] = {
        { render::TextureFormat::Rgba8, 1u, "the mask target could not be acquired", true },
        { render::TextureFormat::Rgba8, 2u, "the blur target could not be acquired", true },
        { render::TextureFormat::Rgba16F, 1u, "the scratch texture could not be created", false },
        { render::TextureFormat::Rgba16F, 2u, "the history targets could not be created", true },
        { render::TextureFormat::Rgba16F, 3u, "the history targets could not be created", true },
    };
    for ( const RefusedTarget& target : aTargets )
    {
        SwapchainDevice& device = OpenSceneWindow();
        const size_t numTextures = device.GetTextureCount();
        RefuseSceneTextureFrom(device, target.format, target.number);
        AssertSetupFailureSticks(device, bFailed, kContactFailure, aShaders[3], SetContactShadows);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, CountWarnings(target.pWarning), outputEffectsTest_warnings.c_str());
        TEST_ASSERT_EQUAL_size_t(target.bOfTheEffect ? 1u : 0u,
            CountWarnings("the effect 'contact shadows' failed and is skipped"));

        // Off, all but the history is gone after an idle frame.
        TEST_ASSERT_EQUAL_size_t(numTextures + 5u, device.GetTextureCount());
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        PresentScene(device);
        TEST_ASSERT_EQUAL_size_t(numTextures + 2u, device.GetTextureCount());
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, AFailedReceivePassIsLeftOutOfItsFrameAndTriedAgainInTheNext)
{
    const render::ShaderDesc receive = ReceiveShader();
    for ( const bool bPipeline : { true, false } )
    {
        SwapchainDevice& device = OpenSceneWindow();
        SetShadows();
        if ( bPipeline )
        {
            RefusePipeline(device, receive);
        }
        else
        {
            RefuseSceneTextureFrom(device, render::TextureFormat::Rgba16F, 1u);
        }
        for ( int frame = 0; frame < 3; ++frame )
        {
            PresentCharacter(device);
            AssertReceives(device, false, false, "refused");
            TEST_ASSERT_TRUE(stdRenderBabylon_state.bShadowMapRecorded);
            TEST_ASSERT_TRUE(stdRenderBabylon_state.bShadowMaskRan);
            TEST_ASSERT_TRUE(stdRenderBabylon_state.bLevelMapRecorded);
        }

        // The chain warns once per effect. Whatever refused, the pipeline or the pool, says so in every frame.
        TEST_ASSERT_EQUAL_size_t(bPipeline ? 2u : 0u, CountWarnings(kReceiveFailure));
        TEST_ASSERT_EQUAL_size_t_MESSAGE(6u, CountWarnings(bPipeline ? "shadow receive: the pipeline could not be created"
            : "the scratch texture could not be created"), outputEffectsTest_warnings.c_str());
        TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_errors.c_str());
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bShadowsSetupFailed);
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bLevelShadowsSetupFailed);
        TEST_ASSERT_TRUE(std3D_DrawsThingShadows());

        RefuseNothing(device);
        PresentCharacter(device);
        AssertReceives(device, true, true, "not refused any more");
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, AFailedShadowEffectLeavesTheOthersOn)
{
    const std::vector<render::ShaderDesc> aContact = ContactShaders();
    const render::ShaderDesc receive = ReceiveShader();
    for ( const bool bContactFails : { true, false } )
    {
        SwapchainDevice& device = OpenSceneWindow();
        SetContactShadows();
        SetShadows();
        SetAmbientOcclusion();
        SetBloom();
        RefusePipeline(device, bContactFails ? aContact[2] : receive);
        for ( int frame = 0; frame < 3; ++frame )
        {
            PresentCharacter(device);
            TEST_ASSERT_EQUAL_INT(!bContactFails, FrameUses(device, aContact[3]));
            AssertReceives(device, bContactFails, bContactFails, "beside a failure");
            TEST_ASSERT_TRUE(FrameUses(device, gameShaders::ssaoCompositeFrag()));
            TEST_ASSERT_TRUE(FrameUses(device, gameShaders::bloomCompositeFrag()));
        }
        TEST_ASSERT_EQUAL_size_t(bContactFails ? 1u : 0u, CountErrors("stdRenderBabylon: "));
        CloseWindow();
    }
}

TEST(std3DBabylonOutputEffects, NothingReceivesInAFrameWithoutACasterOrWithAFailedMap)
{
    const std::vector<render::ShaderDesc> aContact = ContactShaders();
    SwapchainDevice& device = OpenSceneWindow();
    SetContactShadows();
    SetShadows();
    const Caster aCasters[] = { Caster::Good, Caster::None, Caster::Good, Caster::Broken, Caster::Broken,
        Caster::Good };
    for ( const Caster caster : aCasters )
    {
        const bool bGood = caster == Caster::Good;
        PresentCharacter(device, caster);
        AssertReceives(device, bGood, bGood, "casters");
        TEST_ASSERT_EQUAL_INT(bGood, stdRenderBabylon_state.bShadowMapRecorded);
        TEST_ASSERT_EQUAL_INT(bGood, stdRenderBabylon_state.bShadowMaskRan);
        TEST_ASSERT_EQUAL_INT(bGood, stdRenderBabylon_state.bLevelMapRecorded);
        TEST_ASSERT_TRUE(FrameUses(device, aContact[3]));

        // A capture shows the kept scene and receives nothing itself.
        TEST_ASSERT_TRUE(Capture(device));
        AssertReceives(device, false, false, "capture");
    }
    TEST_ASSERT_EQUAL_size_t(1u, CountWarnings("shadow: record: ")); // once for failures in a row
    TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_errors.c_str());

    // A present without a new scene has no casters either.
    TEST_ASSERT_TRUE(stdRenderBabylon_PresentFrame());
    AssertReceives(device, false, false, "without a scene");
    TEST_ASSERT_TRUE(FrameUses(device, aContact[3]));
}

TEST(std3DBabylonOutputEffects, OnlyAPresentRunsTheShadows)
{
    const std::vector<render::ShaderDesc> aContact = ContactShaders();
    SwapchainDevice& device = OpenSceneWindow();
    SetContactShadows();
    SetShadows();
    PresentCharacter(device);
    TEST_ASSERT_TRUE(FrameUses(device, aContact[3]));
    AssertReceives(device, true, true, "presented");

    // A capture without a kept scene follows a present that recorded maps, and still runs none of them.
    stdRenderBabylon_state.pOutput->chain.dropScene();
    stdRenderBabylon_state.pOutput->scene = {};
    TEST_ASSERT_TRUE(Capture(device));
    TEST_ASSERT_FALSE(FrameUses(device, aContact[0]));
    AssertReceives(device, false, false, "capture");
    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }));
    TEST_ASSERT_TRUE(stdRenderBabylon_FlushFrame());
    TEST_ASSERT_FALSE(FrameUses(device, aContact[0]));
    AssertReceives(device, false, false, "flush");

    PresentCharacter(device);
    TEST_ASSERT_TRUE(FrameUses(device, aContact[3]));
    AssertReceives(device, true, true, "presented again");
    TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_warnings.c_str());
}

TEST(std3DBabylonOutputEffects, AFrameWithoutNormalsLeavesTheShadowsOutWithoutAFailure)
{
    const std::vector<render::ShaderDesc> aContact = ContactShaders();
    SwapchainDevice& device = OpenSceneWindow();
    SetContactShadows();
    PresentCharacter(device);
    TEST_ASSERT_TRUE(FrameUses(device, aContact[3]));

    // Every back buffer has a normal target today, so this frame has to lose it by hand.
    const render::TextureHandle normals = stdRenderBabylon_state.normalTarget;
    TEST_ASSERT_TRUE(stdRenderBabylon_ClearBackBuffer(render::ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f }));
    stdRenderBabylon_state.normalTarget = {};
    const bool bPresented = stdRenderBabylon_PresentFrame();
    stdRenderBabylon_state.normalTarget = normals;
    TEST_ASSERT_TRUE(bPresented);
    TEST_ASSERT_FALSE(FrameUses(device, aContact[0]));
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bContactShadowsSetupFailed);

    PresentCharacter(device);
    TEST_ASSERT_TRUE(FrameUses(device, aContact[3]));
    TEST_ASSERT_EQUAL_STRING("", outputEffectsTest_errors.c_str());
}

TEST(std3DBabylonOutputEffects, WithoutASampledDepthTheContactShadowsSaySoOncePerOptionChange)
{
    const std::vector<render::ShaderDesc> aContact = ContactShaders();
    SwapchainDevice& device = OpenSceneWindow(false);
    for ( size_t change = 1; change <= 2u; ++change )
    {
        SetContactShadows();
        SetShadows();
        for ( int frame = 0; frame < 3; ++frame )
        {
            PresentCharacter(device);
            TEST_ASSERT_FALSE(FrameUses(device, aContact[0]));
            AssertReceives(device, false, false, "without a sampled depth");
        }
        TEST_ASSERT_EQUAL_size_t(change, CountErrors("contact shadows needs the scene's depth"));
        TEST_ASSERT_EQUAL_size_t(change, CountErrors("stdRenderBabylon: "));
        TEST_ASSERT_FALSE(stdRenderBabylon_state.bContactShadowsSetupFailed);
    }
    TEST_ASSERT_EQUAL_size_t(0u, CountWarnings("postfx"));
}

TEST(std3DBabylonOutputEffects, ClosingFreesEverythingTheShadowsMade)
{
    SwapchainDevice& device = OpenSceneWindow();
    SetContactShadows();
    SetShadows();
    PresentCharacter(device);
    AssertReceives(device, true, true, "before the close");
    TEST_ASSERT_TRUE(Capture(device));
    CloseStd3D();
    stdRenderBabylon_Close();
    TEST_ASSERT_EQUAL_size_t(0u, device.GetTextureCount());
    TEST_ASSERT_EQUAL_size_t(0u, device.GetSamplerCount());
    TEST_ASSERT_EQUAL_size_t(0u, device.GetPipelineCount());
}
