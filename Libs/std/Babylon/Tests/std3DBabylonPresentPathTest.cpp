// The std3DBabylonPresentPath suite: the passes a presented frame records for the window, for every
// combination of the output effects and for combinations of the chain's Hdr effects. The pixel tests capture
// through RenderPresentToTexture and never see this half. With J3D_TEST_PIXEL_DUMP_DIR set, each frame is
// also written there as text, so the recordings of two builds can be compared.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

#include <cinttypes>
#include <cstdarg>

using namespace std3DBabylonTest;

TEST_GROUP(std3DBabylonPresentPath);

// The fixture of the std3DBabylonGpu group (std3DBabylonGpuTest.cpp).
void TEST_std3DBabylonGpu_SETUP(void);
void TEST_std3DBabylonGpu_TEAR_DOWN(void);

TEST_SETUP(std3DBabylonPresentPath)
{
    TEST_std3DBabylonGpu_SETUP();
}

TEST_TEAR_DOWN(std3DBabylonPresentPath)
{
    TEST_std3DBabylonGpu_TEAR_DOWN();
}

namespace
{
    enum OutputEffect : uint32_t
    {
        OUTPUT_SMAA       = 1u << 0,
        OUTPUT_SHARPENING = 1u << 1,
        OUTPUT_VIGNETTE   = 1u << 2,
        OUTPUT_FILM_GRAIN = 1u << 3,
    };

    constexpr uint32_t kNumCombinations = 16u;
    constexpr uint32_t kWidth           = 64u;
    constexpr uint32_t kHeight          = 48u;

    // One pass of a frame, its state at the draw gathered from the commands between begin and end.
    struct PresentPass
    {
        render::PassDesc desc;
        render::PipelineHandle pipeline;
        std::vector<render::BindTexture> aTextures; // by stage and slot
        std::vector<render::PushUniforms> aUniforms; // by stage and slot
        std::vector<render::Draw> aDraws;
        size_t numIndexedDraws = 0;
    };

    // Replaces the entry of the same stage and slot, else inserts in stage and slot order, so the
    // order of the calls doesn't matter.
    template <class T>
    void SetSlot(std::vector<T>& aEntries, const T& value)
    {
        const auto before = [](const T& a, const T& b)
        {
            return a.stage != b.stage ? a.stage < b.stage : a.slot < b.slot;
        };
        const auto it = std::lower_bound(aEntries.begin(), aEntries.end(), value, before);
        if ( it != aEntries.end() && it->stage == value.stage && it->slot == value.slot )
        {
            *it = value;
        }
        else
        {
            aEntries.insert(it, value);
        }
    }

    std::vector<PresentPass> ReadPasses(const std::vector<render::Command>& aCommands)
    {
        std::vector<PresentPass> aPasses;
        for ( const render::Command& command : aCommands )
        {
            if ( const render::BeginPass* pBegin = std::get_if<render::BeginPass>(&command) )
            {
                PresentPass pass;
                pass.desc = pBegin->desc;
                aPasses.push_back(pass);
            }
            else if ( const render::SetPipeline* pPipeline = std::get_if<render::SetPipeline>(&command) )
            {
                aPasses.back().pipeline = pPipeline->pipeline;
            }
            else if ( const render::BindTexture* pTexture = std::get_if<render::BindTexture>(&command) )
            {
                SetSlot(aPasses.back().aTextures, *pTexture);
            }
            else if ( const render::PushUniforms* pUniforms = std::get_if<render::PushUniforms>(&command) )
            {
                SetSlot(aPasses.back().aUniforms, *pUniforms);
            }
            else if ( const render::Draw* pDraw = std::get_if<render::Draw>(&command) )
            {
                aPasses.back().aDraws.push_back(*pDraw);
            }
            else if ( std::holds_alternative<render::DrawIndexed>(command) )
            {
                ++aPasses.back().numIndexedDraws;
            }
        }
        return aPasses;
    }

    bool WritesTexture(const PresentPass& pass, render::TextureHandle texture)
    {
        return std::any_of(pass.desc.colorTargets.begin(), pass.desc.colorTargets.end(),
                   [texture](const render::ColorAttachment& target) { return target.target == texture; })
            || (pass.desc.depthTarget && pass.desc.depthTarget->target == texture);
    }

    // The frame's passes over the whole presented image: everything after the last pass that draws the
    // scene or the HUD layer from geometry.
    size_t FirstOutputPass(const std::vector<PresentPass>& aPasses)
    {
        size_t first = 0;
        for ( size_t i = 0; i < aPasses.size(); ++i )
        {
            if ( aPasses[i].numIndexedDraws > 0 || aPasses[i].desc.depthTarget )
            {
                first = i + 1;
            }
        }
        return first;
    }

    // ---- The frame as text ----

    void Append(std::string& text, const char* pFormat, ...)
    {
        char aLine[256];
        va_list args;
        va_start(args, pFormat);
        std::vsnprintf(aLine, sizeof(aLine), pFormat, args);
        va_end(args);
        text += aLine;
    }

    const char* FormatName(render::TextureFormat format)
    {
        switch ( format )
        {
            case render::TextureFormat::Rgba8: return "Rgba8";
            case render::TextureFormat::Bgra8: return "Bgra8";
            case render::TextureFormat::B5G6R5: return "B5G6R5";
            case render::TextureFormat::B5G5R5A1: return "B5G5R5A1";
            case render::TextureFormat::B4G4R4A4: return "B4G4R4A4";
            case render::TextureFormat::D24S8: return "D24S8";
            case render::TextureFormat::D32F: return "D32F";
            case render::TextureFormat::R10G10B10A2: return "R10G10B10A2";
            case render::TextureFormat::Rgba16F: return "Rgba16F";
        }
        return "?";
    }

    const char* LoadName(render::LoadOp load)
    {
        return load == render::LoadOp::Load ? "load" : load == render::LoadOp::Clear ? "clear" : "don't care";
    }

    // A shader's name where this suite knows it, and a hash of its code and resource counts (FNV-1a),
    // which also tells the ones it doesn't know apart.
    void AppendShader(std::string& text, const render::ShaderDesc& shader)
    {
        namespace shaders = stdBabylon::shaders;
        const struct { const char* pName; const render::ShaderDesc& desc; } aKnown[] = {
            { "present.vert", shaders::presentVert() }, { "present.frag", shaders::presentFrag() },
            { "tonemap.frag", shaders::tonemapFrag() }, { "smaa_edge.frag", shaders::smaaEdgeFrag() },
            { "smaa_weights.frag", shaders::smaaWeightsFrag() },
            { "smaa_blend.frag", shaders::smaaBlendFrag() }, { "cas.frag", shaders::casFrag() },
        };
        uint64_t hash = 14695981039346656037ull;
        const auto add = [&hash](uint64_t value) { hash = (hash ^ value) * 1099511628211ull; };
        for ( const render::ShaderBlob& blob : shader.blobs )
        {
            add((uint64_t)blob.format);
            for ( const std::byte code : blob.code )
            {
                add((uint64_t)code);
            }
        }
        add(shader.textureCount);
        add(shader.uniformCount);

        const auto it = std::find_if(std::begin(aKnown), std::end(aKnown),
            [&shader](const auto& known) { return known.desc == shader; });
        Append(text, "%s %016" PRIx64, it != std::end(aKnown) ? it->pName : "other", hash);
    }

    // Writes the frame's passes without a handle value: textures by what filled them.
    std::string DescribeFrame(const SwapchainDevice& device, const std::vector<PresentPass>& aPasses)
    {
        std::string text;
        for ( size_t i = 0; i < aPasses.size(); ++i )
        {
            const PresentPass& pass = aPasses[i];
            Append(text, "pass %zu\n", i + 1);
            for ( const render::ColorAttachment& target : pass.desc.colorTargets )
            {
                const render::TextureDesc* pDesc = device.GetTextureDesc(target.target);
                if ( target.target.isNull() )
                {
                    Append(text, "  target swapchain");
                }
                else
                {
                    Append(text, "  target %ux%u %s", pDesc->width, pDesc->height, FormatName(pDesc->format));
                }
                Append(text, ", %s, %s", LoadName(target.load),
                    target.store == render::StoreOp::Store ? "store" : "discard");
                if ( target.load == render::LoadOp::Clear )
                {
                    Append(text, ", color %g %g %g %g", target.clear.r, target.clear.g, target.clear.b,
                        target.clear.a);
                }
                text += "\n";
            }
            if ( pass.desc.depthTarget )
            {
                Append(text, "  depth, %s\n", LoadName(pass.desc.depthTarget->load));
            }
            if ( const render::PipelineDesc* pPipeline = device.GetPipelineDesc(pass.pipeline) )
            {
                text += "  shaders ";
                AppendShader(text, pPipeline->vertexShader);
                text += ", ";
                AppendShader(text, pPipeline->fragmentShader);
                text += "\n";
                for ( const render::ColorTargetDesc& target : pPipeline->colorTargets )
                {
                    Append(text, "  pipeline color %s%s\n", FormatName(target.format),
                        target.blend.enabled ? ", blended" : "");
                }
            }
            for ( const render::BindTexture& binding : pass.aTextures )
            {
                const render::TextureDesc* pDesc = device.GetTextureDesc(binding.texture);
                const render::SamplerDesc* pSampler = device.GetSamplerDesc(binding.sampler);
                size_t writer = 0;
                for ( size_t j = 0; j < i; ++j )
                {
                    if ( WritesTexture(aPasses[j], binding.texture) )
                    {
                        writer = j + 1;
                    }
                }
                Append(text, "  %s texture %u: ",
                    binding.stage == render::ShaderStage::Fragment ? "fragment" : "vertex", binding.slot);
                if ( binding.texture == stdRenderBabylon_GetColorTarget() )
                {
                    text += "scene";
                }
                else if ( writer > 0 )
                {
                    Append(text, "the output of pass %zu", writer);
                }
                else
                {
                    Append(text, "%ux%u %s", pDesc->width, pDesc->height, FormatName(pDesc->format));
                }
                const auto filter = [](render::Filter value)
                {
                    return value == render::Filter::Linear ? "linear" : "nearest";
                };
                const auto address = [](render::AddressMode value)
                {
                    return value == render::AddressMode::ClampToEdge ? "clamp"
                        : value == render::AddressMode::Repeat ? "repeat" : "mirror";
                };
                Append(text, "; min %s, mag %s, mip %s, %s, %s, anisotropy %g%s\n",
                    filter(pSampler->minFilter), filter(pSampler->magFilter), filter(pSampler->mipFilter),
                    address(pSampler->addressU), address(pSampler->addressV), pSampler->maxAnisotropy,
                    pSampler->compare ? ", compare" : "");
            }
            for ( const render::PushUniforms& uniforms : pass.aUniforms )
            {
                Append(text, "  %s uniforms %u:",
                    uniforms.stage == render::ShaderStage::Fragment ? "fragment" : "vertex", uniforms.slot);
                for ( size_t at = 0; at + 4u <= uniforms.data.size(); at += 4u )
                {
                    float value = 0.0f;
                    std::memcpy(&value, uniforms.data.data() + at, sizeof(value));
                    Append(text, " %.9g", value);
                }
                text += "\n";
            }
            for ( const render::Draw& draw : pass.aDraws )
            {
                Append(text, "  draw %u from %u\n", draw.vertexCount, draw.firstVertex);
            }
            if ( pass.numIndexedDraws > 0 )
            {
                Append(text, "  %zu indexed draws\n", pass.numIndexedDraws);
            }
        }
        return text;
    }

    // Writes text to <J3D_TEST_PIXEL_DUMP_DIR>/PresentPath-<name>.txt, when that is set.
    void DumpText(const std::string& name, const std::string& text)
    {
        const char* pDir = SDL_getenv("J3D_TEST_PIXEL_DUMP_DIR");
        if ( !pDir || !pDir[0] )
        {
            return;
        }

        bool bWritten = false;
        {
            std::error_code error;
            std::filesystem::create_directories(pDir, error); // the write below fails without it
            std::ofstream file(std::filesystem::path(pDir) / ("PresentPath-" + name + ".txt"),
                std::ios::binary | std::ios::trunc);
            file << text;
            file.close();
            bWritten = !file.fail();
        }
        TEST_ASSERT_TRUE_MESSAGE(bWritten, "J3D_TEST_PIXEL_DUMP_DIR: could not write a present path file");
    }

    // ---- The checks ----

    // std3D on a new device with a swapchain; the render scale before the display makes its targets.
    SwapchainDevice& OpenWindowPath(float renderScale)
    {
        std::unique_ptr<SwapchainDevice> pOwned = std::make_unique<SwapchainDevice>();
        SwapchainDevice* pDevice = pOwned.get();
        UseDevice(std::move(pOwned));
        OpenStd3D(kWidth, kHeight);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetRenderScale(renderScale));
        TEST_ASSERT_EQUAL_UINT32((uint32_t)((float)kWidth * renderScale), stdRenderBabylon_GetRenderWidth());
        return *pDevice;
    }

    void SetOutputEffects(uint32_t effects)
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing((effects & OUTPUT_SMAA) != 0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening((effects & OUTPUT_SHARPENING) ? 0.3f : 0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette((effects & OUTPUT_VIGNETTE) != 0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain((effects & OUTPUT_FILM_GRAIN) != 0));
    }

    // Presents one scene with a HUD, and with a character that casts a shadow, and returns its passes. The
    // device drops a command that breaks its rules with a warning, so every warning fails the test.
    std::vector<PresentPass> PresentScene(SwapchainDevice& device, bool bCaster = false)
    {
        device.aFrames.clear();
        std::vector<std::string> aWarnings;
        int startResult  = 1;
        int updateResult = 1;
        {
            babylon::log::CaptureSink sink;
            startResult = std3D_StartScene();
            if ( startResult == 0 )
            {
                DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 32.0f, 48.0f, 0.5f, 0xFF3080C0u);
                if ( bCaster )
                {
                    const float aCaster[12] = { 0.766f, 2.5f, 0.7f, 0.966f, 2.5f, 0.7f, 0.966f, 2.5f, 0.9f,
                        0.766f, 2.5f, 0.9f };
                    DrawQuad(nullptr, STD3D_RS_SHADOW_CASTER, 40.0f, 20.0f, 48.0f, 30.0f, 0.4f, 0xFFCC3030u);
                    std3D_AddShadowCasterPolygon(aCaster, 4u);
                }
                std3D_BeginHudLayer();
                DrawQuad(nullptr, (Std3DRenderState)0, 4.0f, 4.0f, 12.0f, 8.0f, 0.0f, 0xFFFFFFFFu);
                std3D_EndHudLayer();
                std3D_EndScene();
                updateResult = stdDisplay_Update();
            }
            for ( const babylon::log::CapturedRecord& record : sink.records() )
            {
                aWarnings.push_back(record.message);
            }
        }
        TEST_ASSERT_EQUAL_INT(0, startResult);
        TEST_ASSERT_EQUAL_INT(0, updateResult);
        for ( const std::string& warning : aWarnings )
        {
            TEST_FAIL_MESSAGE(warning.c_str());
        }
        TEST_ASSERT_EQUAL_size_t(1u, device.aFrames.size());
        return ReadPasses(device.aFrames[0]);
    }

    // The shadow maps and the caster mask come before the water ripples, the chain's first effect, and neither
    // they nor the scene's passes sample or load a texture that the ripples or a later pass writes.
    void AssertNothingBeforeTheWaterReadsWhatFollows(const SwapchainDevice& device,
        const std::vector<PresentPass>& aPasses, bool bShadows, const char* pName)
    {
        const render::ShaderDesc& ripples = stdBabylon::shaders::waterRipplesFrag();
        const auto itWater = std::find_if(aPasses.begin(), aPasses.end(), [&](const PresentPass& pass)
        {
            const render::PipelineDesc* pPipeline = device.GetPipelineDesc(pass.pipeline);
            return pPipeline && pPipeline->fragmentShader == ripples;
        });
        TEST_ASSERT_TRUE_MESSAGE(itWater != aPasses.end(), pName);

        // The scene and the HUD, then the character map, the mask and the level map.
        const size_t numDepthPasses = (size_t)std::count_if(aPasses.begin(), itWater,
            [](const PresentPass& pass) { return pass.desc.depthTarget.has_value(); });
        TEST_ASSERT_EQUAL_size_t_MESSAGE(bShadows ? 5u : 2u, numDepthPasses, pName);
        for ( auto itLater = itWater; itLater != aPasses.end(); ++itLater )
        {
            TEST_ASSERT_FALSE_MESSAGE(itLater->desc.depthTarget.has_value(), pName);
            for ( auto itEarlier = aPasses.begin(); itEarlier != itWater; ++itEarlier )
            {
                for ( const render::BindTexture& binding : itEarlier->aTextures )
                {
                    TEST_ASSERT_FALSE_MESSAGE(WritesTexture(*itLater, binding.texture), pName);
                }
                for ( const render::ColorAttachment& target : itEarlier->desc.colorTargets )
                {
                    TEST_ASSERT_FALSE_MESSAGE(WritesTexture(*itLater, target.target), pName);
                }
                TEST_ASSERT_FALSE_MESSAGE(itEarlier->desc.depthTarget
                    && WritesTexture(*itLater, itEarlier->desc.depthTarget->target), pName);
            }
        }
    }

    // Captures the presented frame and returns the capture's passes.
    std::vector<PresentPass> CaptureScene(SwapchainDevice& device)
    {
        const render::TextureHandle target = device.createTexture(render::TextureDesc{ kWidth, kHeight, 1,
            render::TextureFormat::Bgra8, render::TextureUsage::ColorTarget });
        TEST_ASSERT_TRUE(stdRenderBabylon_RenderPresentToTexture(target, kWidth, kHeight));
        device.destroyTexture(target);
        return ReadPasses(device.aFrames.back());
    }

    // What holds however the effects are recorded: one pass puts the scene into the window, after
    // every other scene pass; the HUD follows on top of it; no pass samples a missing texture or its
    // own target, or draws nothing.
    void AssertPresentPath(const SwapchainDevice& device, const std::vector<PresentPass>& aPasses,
        const char* pName)
    {
        const size_t first = FirstOutputPass(aPasses);
        TEST_ASSERT_TRUE_MESSAGE(first > 0 && first + 2u <= aPasses.size(), pName);

        for ( size_t i = 0; i < aPasses.size(); ++i )
        {
            const PresentPass& pass = aPasses[i];
            for ( const render::BindTexture& binding : pass.aTextures )
            {
                TEST_ASSERT_FALSE_MESSAGE(binding.texture.isNull(), pName);
                TEST_ASSERT_NOT_NULL_MESSAGE(device.GetTextureDesc(binding.texture), pName);
                TEST_ASSERT_FALSE_MESSAGE(WritesTexture(pass, binding.texture), pName);
            }

            const bool bWindow = WritesTexture(pass, render::TextureHandle{});
            if ( i < first )
            {
                TEST_ASSERT_FALSE_MESSAGE(bWindow, pName);
                continue;
            }
            TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, pass.aDraws.size(), pName);
            TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, pass.desc.colorTargets.size(), pName);
            TEST_ASSERT_TRUE_MESSAGE(pass.aTextures.size() >= 1u, pName);

            // The last pass is the HUD, on top of what the scene's one window pass, before it, wrote. Only a
            // pass that blends, as the HUD and bloom's upsamples do, loads its target.
            const bool bHud = i + 1u == aPasses.size();
            const render::PipelineDesc* pPipeline = device.GetPipelineDesc(pass.pipeline);
            TEST_ASSERT_NOT_NULL_MESSAGE(pPipeline, pName);
            const bool bBlended = pPipeline->colorTargets[0].blend.enabled;
            TEST_ASSERT_EQUAL_INT_MESSAGE(i + 2u >= aPasses.size(), bWindow, pName);
            TEST_ASSERT_EQUAL_INT_MESSAGE(bBlended, pass.desc.colorTargets[0].load == render::LoadOp::Load, pName);
            TEST_ASSERT_FALSE_MESSAGE(bWindow && bBlended != bHud, pName);
            if ( bHud )
            {
                TEST_ASSERT_TRUE_MESSAGE(
                    pass.aTextures[0].texture == stdRenderBabylon_GetHudColorTarget(), pName);
            }
        }

        // Each pass before the window's is read by a later one, so none is recorded for nothing.
        for ( size_t i = first; i + 2u < aPasses.size(); ++i )
        {
            const render::TextureHandle output = aPasses[i].desc.colorTargets[0].target;
            bool bRead = false;
            for ( size_t j = i + 1u; j < aPasses.size(); ++j )
            {
                for ( const render::BindTexture& binding : aPasses[j].aTextures )
                {
                    bRead = bRead || binding.texture == output;
                }
            }
            TEST_ASSERT_TRUE_MESSAGE(bRead, pName);
        }
    }

    void CheckEveryCombination(float renderScale, const char* pScaleName)
    {
        SwapchainDevice& device = OpenWindowPath(renderScale);
        for ( uint32_t effects = 0; effects < kNumCombinations; ++effects )
        {
            std::string name = pScaleName;
            name += (effects & OUTPUT_SMAA) ? "-smaa" : "";
            name += (effects & OUTPUT_SHARPENING) ? "-sharpening" : "";
            name += (effects & OUTPUT_VIGNETTE) ? "-vignette" : "";
            name += (effects & OUTPUT_FILM_GRAIN) ? "-grain" : "";
            name += effects == 0 ? "-off" : "";

            SetOutputEffects(effects);
            const std::vector<PresentPass> aPasses = PresentScene(device);
            DumpText(name, DescribeFrame(device, aPasses));
            AssertPresentPath(device, aPasses, name.c_str());
        }
    }

    // Three frames of every combination of the light shafts, the lens flare and the bloom, the second one
    // without game time.
    void CheckEveryHdrCombination(float renderScale, const char* pScaleName)
    {
        SwapchainDevice& device = OpenWindowPath(renderScale);
        SetOutputEffects(0u);
        for ( uint32_t effects = 1u; effects < 8u; ++effects )
        {
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts((effects & 1u) ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare((effects & 2u) != 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom((effects & 4u) ? 0.3f : 0.0f));
            std::string name = pScaleName;
            name += (effects & 1u) ? "-shafts" : "";
            name += (effects & 2u) ? "-flare" : "";
            name += (effects & 4u) ? "-bloom" : "";

            const float aDeltaTimes[] = { 0.016f, 0.0f, 0.1f };
            for ( size_t frame = 0; frame < std::size(aDeltaTimes); ++frame )
            {
                std3D_SetFrameTime(aDeltaTimes[frame]);
                const std::vector<PresentPass> aPasses = PresentScene(device);
                DumpText(name + "-frame" + std::to_string(frame + 1u), DescribeFrame(device, aPasses));
                AssertPresentPath(device, aPasses, name.c_str());
            }
        }
    }

    // Three frames of a turning camera and a moving focus for motion blur, depth of field and both, alone
    // and before the light shafts, the lens flare and the bloom. The second frame is a cutscene's.
    void CheckMotionBlurAndDepthOfField(float renderScale, const char* pScaleName)
    {
        SwapchainDevice& device = OpenWindowPath(renderScale);
        SetOutputEffects(0u);
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(80.0f, 0.2f, 60.0f));
        for ( uint32_t effects = 1u; effects < 8u; ++effects )
        {
            const bool bRest = (effects & 4u) != 0;
            TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur((effects & 1u) ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField((effects & 2u) != 0, (effects & 2u) != 0, 1.5f));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(bRest ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(bRest));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(bRest ? 0.3f : 0.0f));
            std::string name = pScaleName;
            name += (effects & 1u) ? "-motion" : "";
            name += (effects & 2u) ? "-focus" : "";
            name += bRest ? "-rest" : "";

            for ( uint32_t frame = 0; frame < 3u; ++frame )
            {
                const float yaw = 0.05f * (float)frame;
                const float aCamera[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
                    0.0f, 0.0f, 1.0f, 0.1f * (float)frame, 0.2f, 0.3f };
                std3D_SetFrameTime(0.016f);
                std3D_SetFocus(0.5f + (float)frame, frame == 1u, 0.016f);
                std3D_SetCameraTransform(aCamera, false);
                const std::vector<PresentPass> aPasses = PresentScene(device);
                DumpText(name + "-frame" + std::to_string(frame + 1u), DescribeFrame(device, aPasses));
                AssertPresentPath(device, aPasses, name.c_str());
            }
        }
    }

    // Two frames of a turning camera for every level of the ambient occlusion, alone and before all the other
    // Hdr effects.
    void CheckAmbientOcclusion(float renderScale, const char* pScaleName)
    {
        SwapchainDevice& device = OpenWindowPath(renderScale);
        SetOutputEffects(0u);
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(80.0f, 0.2f, 60.0f));
        for ( const bool bRest : { false, true } )
        {
            TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(bRest ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(bRest, bRest, 1.5f));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(bRest ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(bRest));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(bRest ? 0.3f : 0.0f));
            for ( int level = 0; level <= 3; ++level )
            {
                TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(level));
                const std::string name = pScaleName + ("-occlusion" + std::to_string(level)) + (bRest ? "-rest" : "");
                for ( uint32_t frame = 0; frame < 2u; ++frame )
                {
                    const float yaw = 0.05f * (float)frame;
                    const float aCamera[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw),
                        0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
                    std3D_SetFrameTime(0.016f);
                    std3D_SetFocus(0.5f + (float)frame, false, 0.016f);
                    std3D_SetCameraTransform(aCamera, false);
                    const std::vector<PresentPass> aPasses = PresentScene(device);
                    DumpText(name + "-frame" + std::to_string(frame + 1u), DescribeFrame(device, aPasses));
                    AssertPresentPath(device, aPasses, name.c_str());
                }
            }
        }
    }

    // Three frames of a turning camera for every combination of the contact shadows, the level's casters and
    // the character shadows, alone and before the ambient occlusion. The second frame has no caster.
    void CheckShadows(float renderScale, const char* pScaleName)
    {
        SwapchainDevice& device = OpenWindowPath(renderScale);
        SetOutputEffects(0u);
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(80.0f, 0.2f, 60.0f));
        const float aLedge[9] = { 0.7f, 2.3f, 1.0f, 1.1f, 2.3f, 1.0f, 1.1f, 2.8f, 1.0f };
        for ( uint32_t effects = 1u; effects < 16u; ++effects )
        {
            TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows((effects & 1u) != 0));
            std3D_SetStaticShadowCasters((effects & 2u) ? aLedge : nullptr, (effects & 2u) ? 3u : 0u);
            TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows((effects & 4u) != 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao((effects & 8u) ? 2 : 0));
            std::string name = pScaleName;
            name += (effects & 1u) ? "-contact" : "";
            name += (effects & 2u) ? "-level" : "";
            name += (effects & 4u) ? "-character" : "";
            name += (effects & 8u) ? "-occlusion" : "";

            for ( uint32_t frame = 0; frame < 3u; ++frame )
            {
                const float yaw = 0.05f * (float)frame;
                const float aCamera[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
                    0.0f, 0.0f, 1.0f, 0.1f * (float)frame, 0.2f, 0.3f };
                std3D_SetFrameTime(0.016f);
                std3D_SetCameraTransform(aCamera, false);
                const std::vector<PresentPass> aPasses = PresentScene(device, frame != 1u);
                DumpText(name + "-frame" + std::to_string(frame + 1u), DescribeFrame(device, aPasses));
                AssertPresentPath(device, aPasses, name.c_str());
            }
        }
        std3D_SetStaticShadowCasters(nullptr, 0u);
    }

    // Three frames of a turning camera for the water ripples alone, with the effects after them and with
    // everything, which is captured too. The second frame has no game time.
    void CheckWaterRipples(float renderScale, const char* pScaleName)
    {
        SwapchainDevice& device = OpenWindowPath(renderScale);
        TEST_ASSERT_EQUAL_INT(0, std3D_SetProjection(80.0f, 0.2f, 60.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(true));
        const float aLedge[9] = { 0.7f, 2.3f, 1.0f, 1.1f, 2.3f, 1.0f, 1.1f, 2.8f, 1.0f };
        std3D_SetStaticShadowCasters(aLedge, 3u);
        for ( const char* const pWith : { "", "-contact", "-shadows", "-everything" } )
        {
            const std::string with(pWith);
            const bool bAll = with == "-everything";
            SetOutputEffects(bAll ? kNumCombinations - 1u : 0u);
            TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(bAll || with == "-contact"));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(bAll || with == "-shadows"));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(bAll ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(bAll ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(bAll, bAll, 1.5f));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(bAll ? 2 : 0));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(bAll));
            TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(bAll ? 0.3f : 0.0f));

            for ( uint32_t frame = 0; frame < 3u; ++frame )
            {
                const float yaw = 0.05f * (float)frame;
                const float aCamera[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
                    0.0f, 0.0f, 1.0f, 0.1f * (float)frame, 0.2f, 0.3f };
                std3D_SetFrameTime(frame == 1u ? 0.0f : 0.016f);
                std3D_SetFocus(0.5f + (float)frame, false, 0.016f);
                std3D_SetCameraTransform(aCamera, false);
                const std::string name = pScaleName + ("-water" + with) + "-frame" + std::to_string(frame + 1u);
                const std::vector<PresentPass> aPasses = PresentScene(device, true);
                DumpText(name, DescribeFrame(device, aPasses));
                AssertPresentPath(device, aPasses, name.c_str());
                AssertNothingBeforeTheWaterReadsWhatFollows(device, aPasses, bAll || with == "-shadows", name.c_str());
                if ( bAll )
                {
                    DumpText(name + "-capture", DescribeFrame(device, CaptureScene(device)));
                }
            }
        }
        std3D_SetStaticShadowCasters(nullptr, 0u);
    }
}

TEST(std3DBabylonPresentPath, EveryOutputCombinationReachesTheWindowOnceAtScaleOne)
{
    CheckEveryCombination(1.0f, "scale100");
}

TEST(std3DBabylonPresentPath, EveryOutputCombinationReachesTheWindowOnceAtScaleHalf)
{
    CheckEveryCombination(0.5f, "scale050");
}

TEST(std3DBabylonPresentPath, EveryHdrCombinationReachesTheWindowOnceAtScaleOne)
{
    CheckEveryHdrCombination(1.0f, "scale100");
}

TEST(std3DBabylonPresentPath, EveryHdrCombinationReachesTheWindowOnceAtScaleHalf)
{
    CheckEveryHdrCombination(0.5f, "scale050");
}

TEST(std3DBabylonPresentPath, MotionBlurAndDepthOfFieldReachTheWindowOnceAtBothScales)
{
    CheckMotionBlurAndDepthOfField(1.0f, "scale100");
    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();
    CheckMotionBlurAndDepthOfField(0.5f, "scale050");
}

TEST(std3DBabylonPresentPath, EveryLevelOfTheOcclusionReachesTheWindowOnceAtBothScales)
{
    CheckAmbientOcclusion(1.0f, "scale100");
    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();
    CheckAmbientOcclusion(0.5f, "scale050");
}

TEST(std3DBabylonPresentPath, EveryCombinationOfTheShadowsReachesTheWindowOnceAtBothScales)
{
    CheckShadows(1.0f, "scale100");
    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();
    CheckShadows(0.5f, "scale050");
}

TEST(std3DBabylonPresentPath, WaterRipplesReachTheWindowOnceAtBothScales)
{
    CheckWaterRipples(1.0f, "scale100");
    CloseStd3D();
    stdRenderBabylon_Close();
    DropDevice();
    CheckWaterRipples(0.5f, "scale050");
}

TEST_GROUP_RUNNER(std3DBabylonPresentPath)
{
    RUN_TEST_CASE(std3DBabylonPresentPath, EveryOutputCombinationReachesTheWindowOnceAtScaleOne);
    RUN_TEST_CASE(std3DBabylonPresentPath, EveryOutputCombinationReachesTheWindowOnceAtScaleHalf);
    RUN_TEST_CASE(std3DBabylonPresentPath, EveryHdrCombinationReachesTheWindowOnceAtScaleOne);
    RUN_TEST_CASE(std3DBabylonPresentPath, EveryHdrCombinationReachesTheWindowOnceAtScaleHalf);
    RUN_TEST_CASE(std3DBabylonPresentPath, MotionBlurAndDepthOfFieldReachTheWindowOnceAtBothScales);
    RUN_TEST_CASE(std3DBabylonPresentPath, EveryLevelOfTheOcclusionReachesTheWindowOnceAtBothScales);
    RUN_TEST_CASE(std3DBabylonPresentPath, EveryCombinationOfTheShadowsReachesTheWindowOnceAtBothScales);
    RUN_TEST_CASE(std3DBabylonPresentPath, WaterRipplesReachTheWindowOnceAtBothScales);
}
