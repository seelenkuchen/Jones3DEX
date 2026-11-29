// The std3DBabylon point-light shadow tests (M11.4): the binding's command stream on the Null device
// and the shadowed per-pixel light on the SDL GPU device.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"

#include "../std3DBabylonLightShadows.h"

#include <babylon/shadow/ShadowMath.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

using namespace std3DBabylonTest;
using namespace std3DBabylonInternal;

TEST_GROUP(std3DBabylonLightShadows);

namespace
{
    const StdLight kLight = { 0.0f, 5.0f, 0.0f, 8.0f, 1.0f, 1.0f, 1.0f, 0.0f, 4.0f, 0.2f, 0.1f, STD_LIGHT_ENABLED };
    const uint16_t kIndices[6] = { 0u, 1u, 2u, 0u, 2u, 3u };

    // A black opaque quad over the whole target at view position (0, 10, 0) in rdroid camera space,
    // facing the camera, asking for the per-pixel lights.
    std::array<StdVertexLit, 4> LitQuad()
    {
        const StdVertexTL aTl[4] = { Vertex(0.0f, 0.0f, 0.5f, 1.0f, 0xFF000000u), Vertex(64.0f, 0.0f, 0.5f, 1.0f, 0xFF000000u),
            Vertex(64.0f, 64.0f, 0.5f, 1.0f, 0xFF000000u), Vertex(0.0f, 64.0f, 0.5f, 1.0f, 0xFF000000u) };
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
        std3D_DrawRenderListLit(nullptr, (Std3DRenderState)0, aLit.data(), aLit.size(), const_cast<uint16_t*>(kIndices), 6u);
    }

    // The commands of a recorded frame without the submit, whose frame number differs.
    std::vector<render::RecordedCommand> CommandsWithoutSubmit(const std::vector<render::RecordedCommand>& record)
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

    std::vector<std::byte> LightBufferBytes(const StdLight* aLights, size_t numLights, const uint8_t* aLightSlot)
    {
        std::vector<std::byte> bytes(16u + numLights * sizeof(StdLight));
        const uint32_t count = (uint32_t)numLights;
        std::memcpy(bytes.data(), &count, sizeof(count));
        for ( size_t i = 0; i < numLights; ++i )
        {
            StdLight light = aLights[i];
            if ( aLightSlot )
            {
                light.flags = (light.flags & ~STD_LIGHT_SHADOW_SLOT_MASK)
                    | ((aLightSlot[i] << STD_LIGHT_SHADOW_SLOT_SHIFT) & STD_LIGHT_SHADOW_SLOT_MASK);
            }
            std::memcpy(bytes.data() + 16u + i * sizeof(StdLight), &light, sizeof(light));
        }
        return bytes;
    }

    // A depth face texture and its comparison sampler, made through the device.
    struct FaceTexture
    {
        render::TextureHandle texture;
        render::SamplerHandle sampler;
    };

    FaceTexture MakeFaceTexture(render::Device& device)
    {
        render::TextureDesc desc;
        desc.width      = 8;
        desc.height     = 8;
        desc.mipLevels  = 1;
        desc.format     = render::TextureFormat::D32F;
        desc.usage      = render::TextureUsage::DepthTarget | render::TextureUsage::Sampled;
        desc.layers     = (uint32_t)babylon::shadow::kPointShadowLayers;

        render::SamplerDesc samplerDesc;
        samplerDesc.minFilter = render::Filter::Linear;
        samplerDesc.magFilter = render::Filter::Linear;
        samplerDesc.mipFilter = render::Filter::Nearest;
        samplerDesc.addressU  = render::AddressMode::ClampToEdge;
        samplerDesc.addressV  = render::AddressMode::ClampToEdge;
        samplerDesc.compare   = render::CompareOp::LessOrEqual;

        FaceTexture faces;
        faces.texture = device.createTexture(desc);
        if ( faces.texture.isNull() )
        {
            desc.format   = render::TextureFormat::D24S8;
            faces.texture = device.createTexture(desc);
        }
        faces.sampler = device.createSampler(samplerDesc);
        return faces;
    }

    Std3DLightShadowBinding MakeBinding(const FaceTexture& faces, float strength)
    {
        Std3DLightShadowBinding binding{};
        binding.faces         = faces.texture;
        binding.compare       = faces.sampler;
        binding.strength[0]   = strength;
        binding.aLightSlot[0] = 1u;
        return binding;
    }

    // An emitter slot: the strength is in emitterStrength, not aLightSlot, and it adds no light.
    Std3DLightShadowBinding MakeEmitterBinding(const FaceTexture& faces, float strength)
    {
        Std3DLightShadowBinding binding{};
        binding.faces               = faces.texture;
        binding.compare             = faces.sampler;
        binding.strength[0]         = 1.0f;
        binding.emitterStrength[0]  = strength;
        return binding;
    }

    // The lit quad with a grey baked colour, so the emitter's darkening is visible.
    std::array<StdVertexLit, 4> GrayLitQuad()
    {
        std::array<StdVertexLit, 4> aLit = LitQuad();
        for ( StdVertexLit& vertex : aLit )
        {
            vertex.tl.color = 0xFFC0C0C0u;
        }
        return aLit;
    }

    void DrawGrayLitQuad()
    {
        std::array<StdVertexLit, 4> aLit = GrayLitQuad();
        std3D_DrawRenderListLit(nullptr, (Std3DRenderState)0, aLit.data(), aLit.size(),
            const_cast<uint16_t*>(kIndices), 6u);
    }

    // The face's view to face texture matrix from ShadowMath.h's comment, in the same space as
    // lightPos. pointFaceViewProj() has no implementation in this tree yet, so this mirrors it.
    babylon::shadow::Matrix4 FaceMatrix(babylon::shadow::PointFace face, const float lightPos[3], float nearPlane, float farPlane)
    {
        const float aForward[6][3] = {
            { 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f },
            { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f },
        };
        const float aUp[6][3] = {
            { 0.0f, -1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f },
            { 0.0f, -1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f },
        };
        const size_t index = (size_t)face;
        const float* forward = aForward[index];
        const float* up      = aUp[index];

        // right = up x forward, as the cube-map faces' left-handed view basis.
        const float right[3] = {
            up[1] * forward[2] - up[2] * forward[1],
            up[2] * forward[0] - up[0] * forward[2],
            up[0] * forward[1] - up[1] * forward[0],
        };

        const auto dot = [](const float a[3], const float b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };

        const float scale = farPlane / (farPlane - nearPlane);
        const float bias  = -farPlane * nearPlane / (farPlane - nearPlane);

        babylon::shadow::Matrix4 viewToClip{};
        for ( size_t column = 0; column < 3u; ++column )
        {
            viewToClip.m[0 * 4 + column] = 0.5f * (right[column] + forward[column]);
            viewToClip.m[1 * 4 + column] = 0.5f * (forward[column] - up[column]);
            viewToClip.m[2 * 4 + column] = scale * forward[column];
            viewToClip.m[3 * 4 + column] = forward[column];
        }
        viewToClip.m[0 * 4 + 3] = -0.5f * (dot(right, lightPos) + dot(forward, lightPos));
        viewToClip.m[1 * 4 + 3] = -0.5f * (dot(forward, lightPos) - dot(up, lightPos));
        viewToClip.m[2 * 4 + 3] = bias - scale * dot(forward, lightPos);
        viewToClip.m[3 * 4 + 3] = -dot(forward, lightPos);

        return babylon::shadow::multiply(babylon::shadow::shadowClipToTexture(), viewToClip);
    }

    babylon::shadow::PointShadowUniforms MakeUniforms(const float lightPos[3], float nearPlane, float farPlane, float faceSize)
    {
        babylon::shadow::PointShadowUniforms uniforms{};
        for ( uint32_t slot = 0; slot < (uint32_t)babylon::shadow::kMaxPointShadowLights; ++slot )
        {
            for ( uint32_t face = 0; face < (uint32_t)babylon::shadow::kPointShadowFaces; ++face )
            {
                uniforms.viewToFaceTexture[slot * babylon::shadow::kPointShadowFaces + face] =
                    FaceMatrix((babylon::shadow::PointFace)face, lightPos, nearPlane, farPlane);
            }
            std::memcpy(uniforms.lightPositionFar[slot], lightPos, sizeof(uniforms.lightPositionFar[slot]));
            uniforms.lightPositionFar[slot][3] = farPlane;
        }
        uniforms.viewToFaceAxes = babylon::shadow::identity();
        uniforms.params[0]      = 1.0f / faceSize;
        uniforms.params[1]      = (float)babylon::shadow::kMaxPointShadowLights;
        return uniforms;
    }

    // Clears every layer of the face array in its own depth-only pass.
    bool ClearFaceTexture(render::TextureHandle texture, float depth)
    {
        render::CommandList& frame = stdRenderBabylon_GetFrame();
        for ( uint32_t layer = 0; layer < (uint32_t)babylon::shadow::kPointShadowLayers; ++layer )
        {
            render::PassDesc pass;
            pass.depthTarget = render::DepthAttachment{ texture, render::LoadOp::Clear, render::StoreOp::Store, depth, 0u, layer };
            if ( !frame.beginPass(pass) || !frame.endPass() )
            {
                return false;
            }
        }
        return true;
    }
}

TEST_SETUP(std3DBabylonLightShadows)
{
    StdGeneralTest_Startup();
    stdRenderCapture_ResetGlobals();
    std3D_ResetGlobals();
    stdDisplay_ResetGlobals();
    UseNullDevice();
}

TEST_TEAR_DOWN(std3DBabylonLightShadows)
{
    stdDisplayCapture_Close();
    stdRenderCapture_ResetGlobals();
    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();
    std3DBabylonGpuTest_pWindow.reset();
    std3DBabylonGpuTest_pPlatform.reset();
    StdGeneralTest_Shutdown();
}

// Without a binding, a lit scene records exactly the commands it records with the binding cleared.
TEST(std3DBabylonLightShadows, WithoutABindingTheCommandsAreUnchanged)
{
    OpenStd3D();
    std3D_SetLights(&kLight, 1u);

    // Warm the pipelines and the light buffer, so the compared frames create and upload nothing.
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    DrawLitQuad();
    EndFrame();

    Null().clearRecorded();
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    DrawLitQuad();
    EndFrame();
    const std::vector<render::RecordedCommand> aPlain = CommandsWithoutSubmit(Null().recorded());

    Null().clearRecorded();
    std3D_SetLightShadowBinding(nullptr);
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    DrawLitQuad();
    EndFrame();
    const std::vector<render::RecordedCommand> aCleared = CommandsWithoutSubmit(Null().recorded());

    TEST_ASSERT_EQUAL_size_t(aPlain.size(), aCleared.size());
    TEST_ASSERT_TRUE(aPlain == aCleared);
}

// A binding makes the pass upload the light list with its slot bits, bind the faces and uniforms, and
// draw with the shadow pipeline; the next pass is the plain one again.
TEST(std3DBabylonLightShadows, ABindingAddsTheShadowPipelineResourcesAndSlotBits)
{
    OpenStd3D();
    std3D_SetLights(&kLight, 1u);

    // Warm the plain frame; its commands are the reference for the pass after the binding.
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    DrawLitQuad();
    EndFrame();
    Null().clearRecorded();
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    DrawLitQuad();
    EndFrame();
    const std::vector<render::RecordedCommand> aPlain = CommandsWithoutSubmit(Null().recorded());

    const FaceTexture faces = MakeFaceTexture(*std3DBabylonTest_pDevice);
    TEST_ASSERT_FALSE(faces.texture.isNull());
    TEST_ASSERT_FALSE(faces.sampler.isNull());
    const Std3DLightShadowBinding binding = MakeBinding(faces, 1.0f);

    Null().clearRecorded();
    std3D_SetLightShadowBinding(&binding);
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    DrawLitQuad();
    EndFrame();

    const render::PipelineCreated& created = RecordedAt<render::PipelineCreated>(0);
    TEST_ASSERT_TRUE(created.desc.fragmentShader == stdBabylon::shaders::std3dLitShadowFrag());
    const render::PipelineHandle shadowPipeline = created.pipeline;

    render::BufferHandle lightBuffer;
    bool bShadowTextureBound = false;
    bool bShadowUniformsPushed = false;
    bool bStrengthPushed = false;
    bool bShadowPipelineSet = false;
    for ( const render::RecordedCommand& command : Null().recorded() )
    {
        if ( const render::UpdateBuffer* pUpdate = std::get_if<render::UpdateBuffer>(&command) )
        {
            if ( pUpdate->data.size() == 16u + sizeof(StdLight) )
            {
                lightBuffer = pUpdate->buffer;
            }
        }
        else if ( const render::BindTexture* pBind = std::get_if<render::BindTexture>(&command) )
        {
            if ( pBind->stage == render::ShaderStage::Fragment && pBind->slot == 1u )
            {
                TEST_ASSERT_TRUE(pBind->texture == faces.texture);
                TEST_ASSERT_TRUE(pBind->sampler == faces.sampler);
                bShadowTextureBound = true;
            }
        }
        else if ( const render::PushUniforms* pPush = std::get_if<render::PushUniforms>(&command) )
        {
            if ( pPush->stage == render::ShaderStage::Fragment && pPush->slot == 1u )
            {
                TEST_ASSERT_EQUAL_size_t(sizeof(babylon::shadow::PointShadowUniforms), pPush->data.size());
                bShadowUniformsPushed = true;
            }
            else if ( pPush->stage == render::ShaderStage::Fragment && pPush->slot == 2u )
            {
                TEST_ASSERT_EQUAL_size_t(sizeof(float) * 8u, pPush->data.size());
                bStrengthPushed = true;
            }
        }
        else if ( const render::SetPipeline* pSet = std::get_if<render::SetPipeline>(&command) )
        {
            if ( pSet->pipeline == shadowPipeline )
            {
                bShadowPipelineSet = true;
            }
        }
    }

    TEST_ASSERT_FALSE(lightBuffer.isNull());
    AssertBytes(LightBufferBytes(&kLight, 1u, binding.aLightSlot),
        Null().readBuffer(lightBuffer, 0u, 16u + (uint32_t)sizeof(StdLight)));
    TEST_ASSERT_TRUE(bShadowTextureBound);
    TEST_ASSERT_TRUE(bShadowUniformsPushed);
    TEST_ASSERT_TRUE(bStrengthPushed);
    TEST_ASSERT_TRUE(bShadowPipelineSet);

    // The binding was cleared with the pass; the next pass is the plain command stream again.
    Null().clearRecorded();
    TEST_ASSERT_EQUAL_INT(0, std3D_StartScene());
    DrawLitQuad();
    EndFrame();
    const std::vector<render::RecordedCommand> aAfter = CommandsWithoutSubmit(Null().recorded());
    TEST_ASSERT_EQUAL_size_t(aPlain.size(), aAfter.size());
    TEST_ASSERT_TRUE(aPlain == aAfter);

    std3DBabylonTest_pDevice->destroySampler(faces.sampler);
    std3DBabylonTest_pDevice->destroyTexture(faces.texture);
}

// On the GPU, a face array cleared to 1 leaves the light as it was, one cleared to 0 removes its
// contribution, and a strength of 0 turns the shadow off.
TEST(std3DBabylonLightShadows, GpuTheFaceDepthScalesTheLightContribution)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }

    const FaceTexture faces = MakeFaceTexture(*std3DBabylonTest_pDevice);
    if ( faces.texture.isNull() || faces.sampler.isNull() )
    {
        TEST_IGNORE_MESSAGE("no sampled depth array on this device");
    }

    // The light at rdroid (0, 5, 0) is target (0, 0, -5); the quad is at (0, 0, -10).
    const float aLightPosition[3] = { 0.0f, 0.0f, -5.0f };
    const float nearPlane = 0.1f;
    const float farPlane  = 8.0f;
    const float faceSize  = 8.0f;

    TEST_ASSERT_TRUE(ClearFaceTexture(faces.texture, 1.0f));
    Std3DLightShadowBinding binding = MakeBinding(faces, 1.0f);
    binding.uniforms = MakeUniforms(aLightPosition, nearPlane, farPlane, faceSize);

    RenderScene([]
    {
        std3D_SetLights(&kLight, 1u);
        std3D_SetLightShadowBinding(nullptr);
        DrawLitQuad();
    });
    const std::vector<std::byte> aUnshadowed = std3DBabylonGpuTest_pixels;

    RenderScene([&binding]
    {
        std3D_SetLights(&kLight, 1u);
        std3D_SetLightShadowBinding(&binding);
        DrawLitQuad();
    });
    AssertBytes(aUnshadowed, std3DBabylonGpuTest_pixels);

    // Cleared to 0: every tap fails, so the light is gone. The disabled light is the same image.
    TEST_ASSERT_TRUE(ClearFaceTexture(faces.texture, 0.0f));
    RenderScene([&binding]
    {
        std3D_SetLights(&kLight, 1u);
        std3D_SetLightShadowBinding(&binding);
        DrawLitQuad();
    });
    const std::vector<std::byte> aShadowed = std3DBabylonGpuTest_pixels;

    StdLight disabled = kLight;
    disabled.flags    = 0u;
    RenderScene([&disabled]
    {
        std3D_SetLights(&disabled, 1u);
        std3D_SetLightShadowBinding(nullptr);
        DrawLitQuad();
    });
    AssertBytes(std3DBabylonGpuTest_pixels, aShadowed);

    // Strength 0: the shadow fades out, whatever the faces hold.
    binding.strength[0] = 0.0f;
    RenderScene([&binding]
    {
        std3D_SetLights(&kLight, 1u);
        std3D_SetLightShadowBinding(&binding);
        DrawLitQuad();
    });
    AssertBytes(aUnshadowed, std3DBabylonGpuTest_pixels);

    std3DBabylonTest_pDevice->destroySampler(faces.sampler);
    std3DBabylonTest_pDevice->destroyTexture(faces.texture);
}

// On the GPU, an emitter slot darkens the baked diffuse of a lit surface where a caster blocks the
// flame, by the emitter's strength times the distance ramp and N.L; an unblocked flame leaves the
// baked colour exactly as it was.
TEST(std3DBabylonLightShadows, GpuAnEmitterDarkensTheBakedColourWhereACasterBlocks)
{
    if ( !OpenGpuStd3D(64u, 64u) )
    {
        TEST_IGNORE_MESSAGE("no SDL GPU device");
    }
    TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShadows(false));
    TEST_ASSERT_TRUE(stdRenderBabylon_SetTorchShadows(false));

    const FaceTexture faces = MakeFaceTexture(*std3DBabylonTest_pDevice);
    if ( faces.texture.isNull() || faces.sampler.isNull() )
    {
        TEST_IGNORE_MESSAGE("no sampled depth array on this device");
    }

    // The quad is at target (0, 0, -10); the flame at (0, 0, -5) is 5 units away with a reach of 8.
    const float aFlame[3] = { 0.0f, 0.0f, -5.0f };
    const float nearPlane = 0.1f;
    const float farPlane  = 8.0f;
    const float faceSize  = 8.0f;

    RenderScene([]
    {
        std3D_SetLights(nullptr, 0u);
        std3D_SetLightShadowBinding(nullptr);
        DrawGrayLitQuad();
    });
    const std::vector<std::byte> aBaked = std3DBabylonGpuTest_pixels;

    // Faces cleared to 1: the flame is fully visible, so the baked colour is unchanged, exactly.
    TEST_ASSERT_TRUE(ClearFaceTexture(faces.texture, 1.0f));
    Std3DLightShadowBinding binding = MakeEmitterBinding(faces, 1.0f);
    binding.uniforms = MakeUniforms(aFlame, nearPlane, farPlane, faceSize);

    RenderScene([&binding]
    {
        std3D_SetLights(nullptr, 0u);
        std3D_SetLightShadowBinding(&binding);
        DrawGrayLitQuad();
    });
    AssertBytes(aBaked, std3DBabylonGpuTest_pixels);

    // Faces cleared to 0: a caster hides the flame from every tap, so the baked colour falls by the
    // emitter's strength times ramp = 1 - smoothstep(0, reach, distance).
    const float t = std::clamp(5.0f / farPlane, 0.0f, 1.0f);
    const float smooth = t * t * (3.0f - 2.0f * t);
    const size_t at = (32u * stdRenderBabylon_GetBackBufferWidth() + 32u) * 4u;
    TEST_ASSERT_TRUE(at + 4u <= aBaked.size());
    const int baked = (int)aBaked[at + 2u];

    TEST_ASSERT_TRUE(ClearFaceTexture(faces.texture, 0.0f));
    RenderScene([&binding]
    {
        std3D_SetLights(nullptr, 0u);
        std3D_SetLightShadowBinding(&binding);
        DrawGrayLitQuad();
    });
    TEST_ASSERT_INT_WITHIN(2, (int)std::lround(baked * smooth),
        (int)std3DBabylonGpuTest_pixels[at + 2u]);

    // Half strength: factor = 1 - 0.5 * (1 - smooth).
    binding.emitterStrength[0] = 0.5f;
    RenderScene([&binding]
    {
        std3D_SetLights(nullptr, 0u);
        std3D_SetLightShadowBinding(&binding);
        DrawGrayLitQuad();
    });
    TEST_ASSERT_INT_WITHIN(2, (int)std::lround(baked * (0.5f + 0.5f * smooth)),
        (int)std3DBabylonGpuTest_pixels[at + 2u]);

    // Strength 0: the shadow is off and the baked colour returns.
    binding.emitterStrength[0] = 0.0f;
    RenderScene([&binding]
    {
        std3D_SetLights(nullptr, 0u);
        std3D_SetLightShadowBinding(&binding);
        DrawGrayLitQuad();
    });
    AssertBytes(aBaked, std3DBabylonGpuTest_pixels);

    std3DBabylonTest_pDevice->destroySampler(faces.sampler);
    std3DBabylonTest_pDevice->destroyTexture(faces.texture);
}

TEST_GROUP_RUNNER(std3DBabylonLightShadows)
{
    RUN_TEST_CASE(std3DBabylonLightShadows, WithoutABindingTheCommandsAreUnchanged);
    RUN_TEST_CASE(std3DBabylonLightShadows, ABindingAddsTheShadowPipelineResourcesAndSlotBits);
    RUN_TEST_CASE(std3DBabylonLightShadows, GpuTheFaceDepthScalesTheLightContribution);
    RUN_TEST_CASE(std3DBabylonLightShadows, GpuAnEmitterDarkensTheBakedColourWhereACasterBlocks);
}
