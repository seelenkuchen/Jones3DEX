// The std3DBabylon point-light shadow wiring tests (M11.4): the stage that turns the option, the
// lights and the casters into recorded shadow-map passes and the per-pass binding, on the Null device.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

#include "../std3DBabylonInternal.h"
#include "../std3DBabylonLightShadows.h"
#include "../stdRenderBabylonInternal.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

using namespace std3DBabylonTest;

TEST_GROUP(std3DBabylonLightShadowsWiring);

namespace
{
    constexpr uint32_t kSceneSize = 64u;

    const StdLight kLight = { 0.0f, 5.0f, 0.0f, 8.0f, 1.0f, 1.0f, 1.0f, 0.0f, 4.0f, 0.2f, 0.1f,
        STD_LIGHT_ENABLED };
    // A torch shadow emitter at the light's rdroid position (0, 5, 0): the identity camera maps that
    // to world (0, 0, 5).
    // World space; SetCamera() makes it rdroid camera space, so this flame is at the focus (0, 5, 0).
    const StdShadowEmitter kEmitter = { 0.0f, 5.0f, 0.0f, 3.0f, 0.5f };
    const uint16_t kIndices[6] = { 0u, 1u, 2u, 0u, 2u, 3u };

    // A lit black quad over the whole target at view position (0, 10, 0) in rdroid camera space.
    std::array<StdVertexLit, 4> LitQuad()
    {
        const StdVertexTL aTl[4] = {
            Vertex(0.0f, 0.0f, 0.5f, 1.0f, 0xFF000000u),
            Vertex(64.0f, 0.0f, 0.5f, 1.0f, 0xFF000000u),
            Vertex(64.0f, 64.0f, 0.5f, 1.0f, 0xFF000000u),
            Vertex(0.0f, 64.0f, 0.5f, 1.0f, 0xFF000000u),
        };
        std::array<StdVertexLit, 4> aLit;
        for ( size_t i = 0; i < aLit.size(); ++i )
        {
            aLit[i] = LitVertex(aTl[i], 0.0f, 10.0f, 0.0f, 0.0f, -1.0f, 0.0f);
            aLit[i].tl.specular = 0xFFFFFFFFu;
        }
        return aLit;
    }

    void DrawLitQuad()
    {
        std::array<StdVertexLit, 4> aLit = LitQuad();
        std3D_DrawRenderListLit(nullptr, (Std3DRenderState)0, aLit.data(), aLit.size(),
            const_cast<uint16_t*>(kIndices), 6u);
    }

    // The same camera as the character-shadow tests: looking along +Y world with world Z up.
    void SetCamera()
    {
        const float aMatrix[12] = {
            1.0f, 0.0f, 0.0f, 0.0f, // right
            0.0f, 1.0f, 0.0f, 0.0f, // forward
            0.0f, 0.0f, 1.0f, 0.0f, // up
        };
        stdRenderBabylon_SetCameraTransform(aMatrix, true);
    }

    // A character caster in rdroid camera space, as rdModel3 submits it.
    void AddCharacterCaster()
    {
        const float aPositions[12] = {
            0.766f, 2.5f, 0.7f,
            0.966f, 2.5f, 0.7f,
            0.966f, 2.5f, 0.9f,
            0.766f, 2.5f, 0.9f,
        };
        std3D_AddShadowCasterPolygon(aPositions, 4u);
    }

    // Everything but the character and light shadows off, so only their maps change the stream.
    void UseShadowOnly()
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
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
    }

    // One frame with the option's lights and a focus the only light sits on.
    void RunLitFrame(float deltaTime, bool bCharacterCaster, bool bTwoScenePasses = false)
    {
        std3D_SetFrameTime(deltaTime);
        TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
        if ( bCharacterCaster )
        {
            AddCharacterCaster();
        }
        DrawLitQuad();
        if ( bTwoScenePasses )
        {
            std3D_ClearZBuffer();
            DrawLitQuad();
        }
        EndFrame();
    }

    // One frame drawn classic (no lit draw), so no light-shadow stage runs.
    void RunClassicFrame(float deltaTime, bool bCharacterCaster)
    {
        std3D_SetFrameTime(deltaTime);
        TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
        if ( bCharacterCaster )
        {
            AddCharacterCaster();
        }
        DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 64.0f, 64.0f,
            SceneDepthForEyeDepth(2.0f, 0.1f, 100.0f), 0xFF808080u);
        EndFrame();
    }

    // The commands of a recorded frame without the submit, whose frame number differs.
    std::vector<render::RecordedCommand> CommandsWithoutSubmit(
        const std::vector<render::RecordedCommand>& record)
    {
        std::vector<render::RecordedCommand> commands;
        for ( const render::RecordedCommand& command : record )
        {
            if ( !std::holds_alternative<render::FrameSubmitted>(command) )
            {
                commands.push_back(command);
            }
        }
        return commands;
    }

    struct RecordedPass
    {
        render::BeginPass begin;
        std::vector<render::SetPipeline> aPipelines;
        std::vector<render::BindTexture> aTextures;
        std::vector<render::PushUniforms> aUniforms;
        std::vector<render::Draw> aDraws;
        std::vector<render::DrawIndexed> aIndexedDraws;
    };

    std::vector<RecordedPass> RecordedPasses()
    {
        std::vector<RecordedPass> aPasses;
        for ( const render::RecordedCommand& command : Null().recorded() )
        {
            if ( const render::BeginPass* pBegin = std::get_if<render::BeginPass>(&command) )
            {
                RecordedPass pass;
                pass.begin = *pBegin;
                aPasses.push_back(pass);
            }
            else if ( aPasses.empty() )
            {
                continue;
            }
            else if ( const render::SetPipeline* pPipeline =
                std::get_if<render::SetPipeline>(&command) )
            {
                aPasses.back().aPipelines.push_back(*pPipeline);
            }
            else if ( const render::BindTexture* pBind =
                std::get_if<render::BindTexture>(&command) )
            {
                aPasses.back().aTextures.push_back(*pBind);
            }
            else if ( const render::PushUniforms* pPush =
                std::get_if<render::PushUniforms>(&command) )
            {
                aPasses.back().aUniforms.push_back(*pPush);
            }
            else if ( const render::Draw* pDraw = std::get_if<render::Draw>(&command) )
            {
                aPasses.back().aDraws.push_back(*pDraw);
            }
            else if ( const render::DrawIndexed* pDraw =
                std::get_if<render::DrawIndexed>(&command) )
            {
                aPasses.back().aIndexedDraws.push_back(*pDraw);
            }
        }
        return aPasses;
    }

    bool IsDepthOnly(const RecordedPass& pass)
    {
        return pass.begin.desc.colorTargets.empty()
            && pass.begin.desc.depthTarget.has_value()
            && !pass.begin.desc.depthTarget->target.isNull();
    }

    bool IsScenePass(const RecordedPass& pass)
    {
        return !pass.begin.desc.colorTargets.empty();
    }

    size_t FirstScenePass(const std::vector<RecordedPass>& aPasses)
    {
        for ( size_t i = 0; i < aPasses.size(); ++i )
        {
            if ( IsScenePass(aPasses[i]) )
            {
                return i;
            }
        }
        return aPasses.size();
    }

    size_t CountDepthPassesBefore(const std::vector<RecordedPass>& aPasses, size_t end)
    {
        size_t count = 0;
        for ( size_t i = 0; i < end && i < aPasses.size(); ++i )
        {
            if ( IsDepthOnly(aPasses[i]) )
            {
                ++count;
            }
        }
        return count;
    }

    size_t CountDepthPassesBetween(const std::vector<RecordedPass>& aPasses, size_t start,
        size_t end)
    {
        size_t count = 0;
        for ( size_t i = start + 1u; i < end && i < aPasses.size(); ++i )
        {
            if ( IsDepthOnly(aPasses[i]) )
            {
                ++count;
            }
        }
        return count;
    }

    size_t CountMapDrawsBefore(const std::vector<RecordedPass>& aPasses, size_t end)
    {
        size_t count = 0;
        for ( size_t i = 0; i < end && i < aPasses.size(); ++i )
        {
            if ( IsDepthOnly(aPasses[i]) )
            {
                count += aPasses[i].aDraws.size() + aPasses[i].aIndexedDraws.size();
            }
        }
        return count;
    }

    const render::BindTexture* FindTextureSlot(const RecordedPass& pass, uint32_t slot)
    {
        for ( const render::BindTexture& bind : pass.aTextures )
        {
            if ( bind.stage == render::ShaderStage::Fragment && bind.slot == slot )
            {
                return &bind;
            }
        }
        return nullptr;
    }

    const render::PushUniforms* FindUniformsSlot(const RecordedPass& pass, uint32_t slot)
    {
        for ( const render::PushUniforms& push : pass.aUniforms )
        {
            if ( push.stage == render::ShaderStage::Fragment && push.slot == slot )
            {
                return &push;
            }
        }
        return nullptr;
    }

    // b2's two float4: the per-slot fades, then the per-slot emitter strengths.
    std::array<float, 8> ShadowStrengthValues(const RecordedPass& pass)
    {
        std::array<float, 8> aValues{};
        const render::PushUniforms* pPush = FindUniformsSlot(pass, 2u);
        TEST_ASSERT_NOT_NULL(pPush);
        TEST_ASSERT_EQUAL_size_t(sizeof(float) * aValues.size(), pPush->data.size());
        std::memcpy(aValues.data(), pPush->data.data(), sizeof(float) * aValues.size());
        return aValues;
    }

    // The light buffer upload of the last frame, for the list of numLights StdLights.
    const render::UpdateBuffer* FindLightBuffer(std::size_t numLights)
    {
        const std::size_t expected = 16u + numLights * sizeof(StdLight);
        for ( const render::RecordedCommand& command : Null().recorded() )
        {
            if ( const render::UpdateBuffer* pUpdate = std::get_if<render::UpdateBuffer>(&command) )
            {
                if ( pUpdate->data.size() == expected )
                {
                    return pUpdate;
                }
            }
        }
        return nullptr;
    }

    // The slot + 1 bits of a light buffer's first light.
    uint32_t LightBufferSlot(const render::UpdateBuffer& update)
    {
        StdLight light{};
        TEST_ASSERT_EQUAL_size_t(16u + sizeof(StdLight), update.data.size());
        std::memcpy(&light, update.data.data() + 16u, sizeof(light));
        return (light.flags & STD_LIGHT_SHADOW_SLOT_MASK) >> STD_LIGHT_SHADOW_SLOT_SHIFT;
    }

    const render::PipelineDesc* PipelineDescOf(render::PipelineHandle pipeline)
    {
        for ( const render::RecordedCommand& command : Null().recorded() )
        {
            if ( const render::PipelineCreated* pCreated =
                std::get_if<render::PipelineCreated>(&command) )
            {
                if ( pCreated->pipeline == pipeline )
                {
                    return &pCreated->desc;
                }
            }
        }
        return nullptr;
    }

    bool ScenePassBindsShadowPipeline(const RecordedPass& pass)
    {
        for ( const render::SetPipeline& set : pass.aPipelines )
        {
            const render::PipelineDesc* pDesc = PipelineDescOf(set.pipeline);
            if ( pDesc && pDesc->fragmentShader == stdBabylon::shaders::std3dLitShadowFrag() )
            {
                return true;
            }
        }
        return false;
    }
}

TEST_SETUP(std3DBabylonLightShadowsWiring)
{
    StdGeneralTest_Startup();
    stdRenderCapture_ResetGlobals();
    std3D_ResetGlobals();
    stdDisplay_ResetGlobals();
    UseNullDevice();
}

TEST_TEAR_DOWN(std3DBabylonLightShadowsWiring)
{
    stdDisplayCapture_Close();
    stdRenderCapture_ResetGlobals();
    std3D_SetStaticShadowCasters(nullptr, 0u);
    std3D_SetStaticPointShadowCasters(nullptr, 0u);
    std3D_SetShadowEmitters(nullptr, 0u);
    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();
    std3DBabylonGpuTest_pWindow.reset();
    std3DBabylonGpuTest_pPlatform.reset();
    StdGeneralTest_Shutdown();
}

// The option off leaves a lit scene's command stream exactly as the plain path records it.
TEST(std3DBabylonLightShadowsWiring, OptionOffLeavesTheCommandStreamUnchanged)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(false));

    // Warm the pipelines and the light buffer, so the compared frames create and upload nothing.
    RunLitFrame(0.1f, true);
    RunLitFrame(0.1f, true);

    Null().clearRecorded();
    RunLitFrame(0.1f, true);
    const std::vector<render::RecordedCommand> aPlain =
        CommandsWithoutSubmit(Null().recorded());

    std3DBabylonInternal::std3D_SetLightShadowBinding(nullptr);
    Null().clearRecorded();
    RunLitFrame(0.1f, true);
    const std::vector<render::RecordedCommand> aNeverBound =
        CommandsWithoutSubmit(Null().recorded());

    TEST_ASSERT_EQUAL_size_t(aPlain.size(), aNeverBound.size());
    TEST_ASSERT_TRUE(aPlain == aNeverBound);
}

// With the option on but no light near the focus, the maps are never opened and the command stream
// stays the plain path's.
TEST(std3DBabylonLightShadowsWiring, NoChosenLightLeavesTheCommandStreamUnchanged)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(false));

    RunLitFrame(0.1f, true);
    RunLitFrame(0.1f, true);
    Null().clearRecorded();
    RunLitFrame(0.1f, true);
    const std::vector<render::RecordedCommand> aPlain =
        CommandsWithoutSubmit(Null().recorded());

    // The same light, but far beyond the focus reach, so no slot is chosen.
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));
    std3D_SetFocus(100.0f, false, 0.0f);
    RunLitFrame(0.1f, true);
    RunLitFrame(0.1f, true);
    Null().clearRecorded();
    RunLitFrame(0.1f, true);
    const std::vector<render::RecordedCommand> aNoSlot =
        CommandsWithoutSubmit(Null().recorded());

    TEST_ASSERT_EQUAL_size_t(aPlain.size(), aNoSlot.size());
    TEST_ASSERT_TRUE(aPlain == aNoSlot);
}

// An enabled light near the focus, held past the age rule with a character caster, records its six
// depth passes before the scene pass and makes the scene use the shadow pipeline.
TEST(std3DBabylonLightShadowsWiring, ALitSceneRecordsTheFacesAndBindsTheShadowPipeline)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));

    // Two frames age the candidate; the third passes 0.2 s and records.
    RunLitFrame(0.1f, true);
    RunLitFrame(0.1f, true);
    Null().clearRecorded();
    RunLitFrame(0.1f, true);

    const std::vector<RecordedPass> aPasses = RecordedPasses();
    const size_t firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    TEST_ASSERT_EQUAL_size_t(6u, CountDepthPassesBefore(aPasses, firstScene));
    TEST_ASSERT_TRUE(ScenePassBindsShadowPipeline(aPasses[firstScene]));
}

// With Classic draws only, an enabled option records nothing extra.
TEST(std3DBabylonLightShadowsWiring, ClassicDrawsRecordNothingExtra)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);

    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(false));
    RunClassicFrame(0.1f, true);
    RunClassicFrame(0.1f, true);
    Null().clearRecorded();
    RunClassicFrame(0.1f, true);
    const std::vector<render::RecordedCommand> aOff =
        CommandsWithoutSubmit(Null().recorded());

    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));
    RunClassicFrame(0.1f, true);
    RunClassicFrame(0.1f, true);
    Null().clearRecorded();
    RunClassicFrame(0.1f, true);
    const std::vector<render::RecordedCommand> aOn =
        CommandsWithoutSubmit(Null().recorded());

    TEST_ASSERT_EQUAL_size_t(aOff.size(), aOn.size());
    TEST_ASSERT_TRUE(aOff == aOn);
}

// Two scene passes in one frame record the maps once and both use the binding.
TEST(std3DBabylonLightShadowsWiring, TwoScenePassesShareOneMapRecord)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));

    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false, true);

    const std::vector<RecordedPass> aPasses = RecordedPasses();
    const size_t firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    TEST_ASSERT_EQUAL_size_t(6u, CountDepthPassesBefore(aPasses, firstScene));

    size_t secondScene = aPasses.size();
    for ( size_t i = firstScene + 1u; i < aPasses.size(); ++i )
    {
        if ( IsScenePass(aPasses[i]) )
        {
            secondScene = i;
            break;
        }
    }
    TEST_ASSERT_TRUE(secondScene < aPasses.size());
    TEST_ASSERT_EQUAL_size_t(0u, CountDepthPassesBetween(aPasses, firstScene, secondScene));
    TEST_ASSERT_NOT_NULL(FindTextureSlot(aPasses[firstScene], 1u));
    TEST_ASSERT_NOT_NULL(FindTextureSlot(aPasses[secondScene], 1u));
}

// Static triangles near the light are added to its faces; without them the faces draw no casters.
TEST(std3DBabylonLightShadowsWiring, StaticCastersNearTheLightAreDrawnIntoItsFaces)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));

    // No static set: the maps still record, with no casters.
    std3D_SetStaticPointShadowCasters(nullptr, 0u);
    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false);
    std::vector<RecordedPass> aPasses = RecordedPasses();
    size_t firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    const size_t drawsWithout = CountMapDrawsBefore(aPasses, firstScene);

    // A triangle around the light's world position (0, 5, 0), within its 8-unit reach.
    const float aTriangle[9] = {
        -0.2f, 4.8f, -0.2f,
         0.2f, 4.8f, -0.2f,
         0.0f, 5.2f,  0.2f,
    };
    std3D_SetStaticPointShadowCasters(aTriangle, 3u);
    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false);
    aPasses = RecordedPasses();
    firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    const size_t drawsWith = CountMapDrawsBefore(aPasses, firstScene);

    TEST_ASSERT_EQUAL_size_t(0u, drawsWithout);
    TEST_ASSERT_TRUE(drawsWith > drawsWithout);
}

// Only the point caster list feeds the point lights: the same vertical wall triangle draws nothing when it
// arrives through the M11.3 overhead-light list, and draws its faces when it arrives through the point list.
TEST(std3DBabylonLightShadowsWiring, OnlyThePointCasterListFeedsThePointLights)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    std3D_SetStaticPointShadowCasters(nullptr, 0u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));

    // No static set: the maps still record, with no casters.
    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false);
    std::vector<RecordedPass> aPasses = RecordedPasses();
    size_t firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    const size_t drawsWithout = CountMapDrawsBefore(aPasses, firstScene);

    // A vertical wall triangle (constant y, so its normal is horizontal) inside the light's 8-unit reach.
    const float aWall[9] = {
        -0.5f, 5.0f, 4.6f,
         0.5f, 5.0f, 4.6f,
         0.0f, 5.0f, 5.4f,
    };

    // The M11.3 list does not feed the point lights, so the wall adds nothing there.
    std3D_SetStaticShadowCasters(aWall, 3u);
    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false);
    aPasses = RecordedPasses();
    firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    TEST_ASSERT_EQUAL_size_t(drawsWithout, CountMapDrawsBefore(aPasses, firstScene));

    // The point list does, so the wall's faces draw.
    std3D_SetStaticShadowCasters(nullptr, 0u);
    std3D_SetStaticPointShadowCasters(aWall, 3u);
    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false);
    aPasses = RecordedPasses();
    firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    TEST_ASSERT_TRUE(CountMapDrawsBefore(aPasses, firstScene) > drawsWithout);
}

// With light shadows off and torch shadows on, an emitter near the focus takes a slot after the age
// rule, records its faces, and the binding carries its strength and position but no light slot.
TEST(std3DBabylonLightShadowsWiring, AnEmitterGetsASlotWithOnlyTorchShadowsOn)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(nullptr, 0u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    std3D_SetStaticPointShadowCasters(nullptr, 0u);
    std3D_SetShadowEmitters(&kEmitter, 1u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetTorchShadows(true));

    RunLitFrame(0.1f, true);
    RunLitFrame(0.1f, true);
    Null().clearRecorded();
    RunLitFrame(0.1f, true);

    const std::vector<RecordedPass> aPasses = RecordedPasses();
    const size_t firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    TEST_ASSERT_EQUAL_size_t(6u, CountDepthPassesBefore(aPasses, firstScene));
    TEST_ASSERT_TRUE(ScenePassBindsShadowPipeline(aPasses[firstScene]));

    // Slot 0 is the emitter: its strength in b2's second float4.
    const std::array<float, 8> aStrength = ShadowStrengthValues(aPasses[firstScene]);
    TEST_ASSERT_EQUAL_FLOAT(kEmitter.strength, aStrength[4]);

    // The flame is at rdroid (0, 5, 0), so target (0, 0, -5), with its reach as the far radius.
    const render::PushUniforms* pPointShadows = FindUniformsSlot(aPasses[firstScene], 1u);
    TEST_ASSERT_NOT_NULL(pPointShadows);
    TEST_ASSERT_EQUAL_size_t(sizeof(babylon::shadow::PointShadowUniforms),
        pPointShadows->data.size());
    babylon::shadow::PointShadowUniforms uniforms{};
    std::memcpy(&uniforms, pPointShadows->data.data(), sizeof(uniforms));
    TEST_ASSERT_FLOAT_WITHIN(1.0e-4f, 0.0f, uniforms.lightPositionFar[0][0]);
    TEST_ASSERT_FLOAT_WITHIN(1.0e-4f, 0.0f, uniforms.lightPositionFar[0][1]);
    TEST_ASSERT_FLOAT_WITHIN(1.0e-4f, -5.0f, uniforms.lightPositionFar[0][2]);
    TEST_ASSERT_FLOAT_WITHIN(1.0e-4f, kEmitter.reach, uniforms.lightPositionFar[0][3]);

    // There are no real lights, so the light buffer holds none to mark with a slot.
    const render::UpdateBuffer* pLightBuffer = FindLightBuffer(0u);
    TEST_ASSERT_NOT_NULL(pLightBuffer);
}

// With torch shadows off, the same emitter is not a candidate: only the real light takes a slot.
TEST(std3DBabylonLightShadowsWiring, WithTorchShadowsOffAnEmitterNeverGetsASlot)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    std3D_SetStaticPointShadowCasters(nullptr, 0u);
    std3D_SetShadowEmitters(&kEmitter, 1u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetTorchShadows(false));

    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false);

    const std::vector<RecordedPass> aPasses = RecordedPasses();
    const size_t firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    TEST_ASSERT_EQUAL_size_t(6u, CountDepthPassesBefore(aPasses, firstScene));

    // Only the real light's slot is present, so every emitter strength is zero.
    const std::array<float, 8> aStrength = ShadowStrengthValues(aPasses[firstScene]);
    for ( size_t slot = 0; slot < 4u; ++slot )
    {
        TEST_ASSERT_EQUAL_FLOAT(0.0f, aStrength[4u + slot]);
    }

    const render::UpdateBuffer* pLightBuffer = FindLightBuffer(1u);
    TEST_ASSERT_NOT_NULL(pLightBuffer);
    TEST_ASSERT_EQUAL_UINT32(1u, LightBufferSlot(*pLightBuffer));
}

// With both options on, the real light and the emitter each take a slot; only the real light's
// StdLight entry carries the slot bits.
TEST(std3DBabylonLightShadowsWiring, BothOptionsShareTheSlotsAndOnlyRealLightsGetSlotBits)
{
    OpenStd3D(kSceneSize, kSceneSize);
    UseShadowOnly();
    TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(true));
    SetCamera();
    std3D_SetFocus(5.0f, false, 0.0f);
    std3D_SetLights(&kLight, 1u);
    std3D_SetStaticShadowCasters(nullptr, 0u);
    std3D_SetStaticPointShadowCasters(nullptr, 0u);
    std3D_SetShadowEmitters(&kEmitter, 1u);
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(true));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetTorchShadows(true));

    RunLitFrame(0.1f, false);
    RunLitFrame(0.1f, false);
    Null().clearRecorded();
    RunLitFrame(0.1f, false);

    const std::vector<RecordedPass> aPasses = RecordedPasses();
    const size_t firstScene = FirstScenePass(aPasses);
    TEST_ASSERT_TRUE(firstScene < aPasses.size());
    TEST_ASSERT_EQUAL_size_t(12u, CountDepthPassesBefore(aPasses, firstScene));
    TEST_ASSERT_TRUE(ScenePassBindsShadowPipeline(aPasses[firstScene]));

    // The higher-scored real light is slot 0; the emitter is slot 1 with its strength, and slot 0's
    // emitter strength stays 0.
    const std::array<float, 8> aStrength = ShadowStrengthValues(aPasses[firstScene]);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, aStrength[4]);
    TEST_ASSERT_EQUAL_FLOAT(kEmitter.strength, aStrength[5]);

    // The one real light carries slot 0's bits; the emitter is not in the StdLight list at all.
    const render::UpdateBuffer* pLightBuffer = FindLightBuffer(1u);
    TEST_ASSERT_NOT_NULL(pLightBuffer);
    TEST_ASSERT_EQUAL_UINT32(1u, LightBufferSlot(*pLightBuffer));
}

TEST_GROUP_RUNNER(std3DBabylonLightShadowsWiring)
{
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, OptionOffLeavesTheCommandStreamUnchanged);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, NoChosenLightLeavesTheCommandStreamUnchanged);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, ALitSceneRecordsTheFacesAndBindsTheShadowPipeline);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, ClassicDrawsRecordNothingExtra);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, TwoScenePassesShareOneMapRecord);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, StaticCastersNearTheLightAreDrawnIntoItsFaces);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, OnlyThePointCasterListFeedsThePointLights);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, AnEmitterGetsASlotWithOnlyTorchShadowsOn);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, WithTorchShadowsOffAnEmitterNeverGetsASlot);
    RUN_TEST_CASE(std3DBabylonLightShadowsWiring, BothOptionsShareTheSlotsAndOnlyRealLightsGetSlotBits);
}
