// The std3DBabylonGpu stage-resource tests: an effect's pipelines are made once and reused across
// frames, and the capture present inside a frame does not recreate another stage's pooled targets.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

#include "../stdRenderBabylonInternal.h"

#include <cmath>
#include <cstddef>
#include <iterator>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

using namespace std3DBabylonTest;
using namespace stdRenderBabylonInternal;

TEST_GROUP(std3DBabylonGpu);

void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

namespace
{
    size_t PipelineCreateCount()
    {
        size_t count = 0;
        for ( const render::RecordedCommand& command : Null().recorded() )
        {
            if ( std::holds_alternative<render::PipelineCreated>(command) )
            {
                ++count;
            }
        }
        return count;
    }

    // Everything but the water-ripple stage off.
    void UseWaterRipplesOnly()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    }

    // Everything but the lens-flare stage off.
    void UseLensFlareOnly()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    }
}

TEST(std3DBabylonGpu, WaterRipplePipelineIsCreatedOnceAcrossFrames)
{
    UseNullDevice();
    OpenStd3D(64u, 64u);
    UseWaterRipplesOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(true));

    const auto drawWater = []
    {
        DrawQuad(nullptr, STD3D_RS_SURFACE_WATER, 0.0f, 0.0f, 64.0f, 64.0f, 0.5f, 0xFF3080C0u);
    };

    RenderScene(drawWater);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bWaterRan);
    const size_t pipelinesAfterFirst = PipelineCreateCount();
    TEST_ASSERT_TRUE(pipelinesAfterFirst > 0u);

    for ( int frame = 0; frame < 3; ++frame )
    {
        RenderScene(drawWater);
        TEST_ASSERT_TRUE(stdRenderBabylon_state.bWaterRan);
        TEST_ASSERT_EQUAL_size_t(pipelinesAfterFirst, PipelineCreateCount());
    }
}

TEST(std3DBabylonGpu, LensFlarePipelineIsCreatedOnceAcrossFrames)
{
    UseNullDevice();
    OpenStd3D(64u, 64u);
    UseLensFlareOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(true));

    const auto drawSky = []
    {
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 32.0f, 64.0f, 64.0f, 0.95f, 0xFF101010u);
        DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 32.0f, 32.0f, 0.9f, 0xFFFFFFFFu);
    };

    RenderScene(drawSky);
    TEST_ASSERT_TRUE(stdRenderBabylon_RanInOutputScene(stdRenderBabylon_state.pOutput->lensFlare));
    const size_t pipelinesAfterFirst = PipelineCreateCount();
    TEST_ASSERT_TRUE(pipelinesAfterFirst > 0u);

    for ( int frame = 0; frame < 3; ++frame )
    {
        RenderScene(drawSky);
        TEST_ASSERT_TRUE(stdRenderBabylon_RanInOutputScene(stdRenderBabylon_state.pOutput->lensFlare));
        TEST_ASSERT_EQUAL_size_t(pipelinesAfterFirst, PipelineCreateCount());
    }
}

TEST(std3DBabylonGpu, AllEffectPipelinesStopGrowingAfterTheSecondFrame)
{
    UseNullDevice();
    OpenStd3D(64u, 64u);

    TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.3f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.3f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(true, true, 1.0f));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(1));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(1));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(1));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(true));
    stdRenderBabylon_SetProjection(90.0f, 0.1f, 100.0f);

    const float aLevelCasters[18] = {
        0.70f, 2.30f, 1.00f,
        1.10f, 2.30f, 1.00f,
        1.10f, 2.80f, 1.00f,
        0.70f, 2.30f, 1.00f,
        1.10f, 2.80f, 1.00f,
        0.70f, 2.80f, 1.00f,
    };
    std3D_SetStaticShadowCasters(aLevelCasters, 6u);

    const render::TextureHandle capture = Null().createTexture(
        render::TextureDesc{ 64u, 64u, 1u, render::TextureFormat::Bgra8,
            render::TextureUsage::ColorTarget });
    TEST_ASSERT_FALSE(capture.isNull());

    const auto drawScene = []
    {
        DrawQuad(nullptr, STD3D_RS_SURFACE_SKY, 0.0f, 0.0f, 32.0f, 32.0f, 0.9f, 0xFFFFFFFFu);
        DrawQuad(nullptr, STD3D_RS_SURFACE_WATER, 0.0f, 32.0f, 32.0f, 64.0f, 0.5f, 0xFF3080C0u);
        DrawQuad(nullptr, (Std3DRenderState)0, 32.0f, 0.0f, 64.0f, 64.0f,
            SceneDepthForEyeDepth(2.0f, 0.1f, 100.0f), 0xFF909090u);
        DrawQuad(nullptr, STD3D_RS_SHADOW_CASTER, 30.0f, 42.0f, 33.0f, 45.0f,
            SceneDepthForEyeDepth(2.0f, 0.1f, 100.0f), 0xFFCC3030u);

        const float aPositions[12] = {
            0.766f, 2.5f, 0.7f,
            0.966f, 2.5f, 0.7f,
            0.966f, 2.5f, 0.9f,
            0.766f, 2.5f, 0.9f,
        };
        std3D_AddShadowCasterPolygon(aPositions, 4u);
    };

    const auto runRound = [&drawScene, &capture](float yawDegrees)
    {
        const float yaw = yawDegrees * 3.14159265358979323846f / 180.0f;
        const float aCamera[12] = {
            std::cos(yaw), std::sin(yaw), 0.0f,
            -std::sin(yaw), std::cos(yaw), 0.0f,
            0.0f, 0.0f, 1.0f,
            0.0f, 0.0f, 0.0f,
        };
        stdRenderBabylon_SetFocus(1.0f, false, 0.1f, 100.0f, 0.016f);
        std3D_SetFrameTime(0.016f);
        stdRenderBabylon_SetCameraTransform(aCamera, false);
        RenderScene(drawScene);
        TEST_ASSERT_TRUE(stdRenderBabylon_RenderPresentToTexture(capture, 64u, 64u));
    };

    runRound(0.0f);
    runRound(4.0f);
    const size_t pipelinesAfterSecond = PipelineCreateCount();
    TEST_ASSERT_TRUE(pipelinesAfterSecond > 0u);

    for ( int frame = 0; frame < 3; ++frame )
    {
        runRound(4.0f);
        TEST_ASSERT_EQUAL_size_t(pipelinesAfterSecond, PipelineCreateCount());
    }

    // Every enabled stage ran in the last round, the effects of the output chain in this order.
    const char* const apEffects[] = { "motion blur", "depth of field", "light shafts", "lens flare", "bloom",
        "tone map", "SMAA", "sharpening", "vignette", "film grain" };
    const std::vector<std::string_view>& aRun = stdRenderBabylon_state.pOutput->chain.lastRun();
    TEST_ASSERT_EQUAL_size_t(std::size(apEffects), aRun.size());
    for ( size_t i = 0; i < aRun.size(); ++i )
    {
        TEST_ASSERT_EQUAL_STRING(apEffects[i], std::string(aRun[i]).c_str());
    }
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bWaterRan);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bContactShadowsRan);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bShadowsRan);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bShadowMapRecorded);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bShadowMaskRan);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bLevelMapRecorded);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bLevelShadowsRan);
    TEST_ASSERT_TRUE(stdRenderBabylon_state.bSsaoRan);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bSmaaSetupFailed);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bCasSetupFailed);
    TEST_ASSERT_FALSE(stdRenderBabylon_state.bFxSetupFailed);

    Null().destroyTexture(capture);
    std3D_SetStaticShadowCasters(nullptr, 0u);
}
