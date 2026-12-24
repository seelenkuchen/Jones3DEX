// The bloom of the Babylon render adapter: its effect and its option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonBloom.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Texture.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    constexpr float stdRenderBabylon_kBloomThreshold = 0.6f;
    constexpr float stdRenderBabylon_kBloomKnee      = 0.3f;
    constexpr int stdRenderBabylon_kBloomLevels      = 5; // half, quarter, eighth, sixteenth, 1/32

    // A bloom target dimension at level 1 (half) to 5 (1/32), rounded to nearest and at least one
    // texel so a tiny scene still has every level.
    uint32_t stdRenderBabylon_BloomDimension(uint32_t size, int level)
    {
        return std::max(1u, (size + (1u << (level - 1))) >> level);
    }

    // The pipeline of one of the full-screen passes; null when the device refuses it.
    render::PipelineHandle stdRenderBabylon_CreateBloomPipeline(render::Device& device,
        const render::ShaderDesc& fragmentShader, render::TextureFormat format,
        const render::BlendState& blend = {})
    {
        render::PipelineDesc desc;
        desc.vertexShader   = stdBabylon::shaders::presentVert();
        desc.fragmentShader = fragmentShader;
        desc.primitive      = render::PrimitiveType::TriangleList;
        desc.colorTargets   = { render::ColorTargetDesc{ format, blend } };
        return device.createPipeline(desc);
    }

    // What a pass reads in one fragment texture slot.
    struct StdRenderBabylonBloomInput
    {
        render::TextureHandle texture;
        render::SamplerHandle sampler;
    };

    // Records one full-screen pass that samples aInputs from fragment slot 0 on and writes output.
    // False when the pass can't be started or ended.
    bool stdRenderBabylon_RecordBloomPass(render::CommandList& list, render::PipelineHandle pipeline,
        std::span<const StdRenderBabylonBloomInput> aInputs, render::TextureHandle output,
        render::LoadOp load, const float (&aParams)[4])
    {
        render::PassDesc pass;
        pass.colorTargets.push_back(render::ColorAttachment{ output, 0, load,
            render::StoreOp::Store, {} });
        if ( !list.beginPass(pass) )
        {
            return false;
        }

        list.setPipeline(pipeline);
        for ( size_t slot = 0; slot < aInputs.size(); ++slot )
        {
            list.bindTexture(render::ShaderStage::Fragment, (uint32_t)slot, aInputs[slot].texture,
                aInputs[slot].sampler);
        }
        list.pushUniforms(render::ShaderStage::Fragment, 0,
            std::as_bytes(std::span<const float>(aParams)));
        list.draw(3);
        return list.endPass();
    }
}

namespace stdRenderBabylonInternal
{
    StdRenderBabylonBloomEffect::StdRenderBabylonBloomEffect(render::TextureFormat sceneFormat)
        : m_sceneFormat(sceneFormat)
    {
    }

    void StdRenderBabylonBloomEffect::setStrength(float strength)
    {
        m_strength = strength;
    }

    bool StdRenderBabylonBloomEffect::prepare(render::Device& device)
    {
        m_pDevice = &device;
        if ( m_prefilterPipeline.isNull() )
        {
            m_prefilterPipeline = stdRenderBabylon_CreateBloomPipeline(device,
                stdBabylon::shaders::bloomPrefilterFrag(), m_sceneFormat);
        }
        if ( m_downsamplePipeline.isNull() )
        {
            m_downsamplePipeline = stdRenderBabylon_CreateBloomPipeline(device,
                stdBabylon::shaders::bloomDownsampleFrag(), m_sceneFormat);
        }
        if ( m_upsamplePipeline.isNull() )
        {
            // Adds to the next larger level, which still holds its downsampled image.
            render::BlendState blend;
            blend.enabled  = true;
            blend.srcColor = render::BlendFactor::One;
            blend.dstColor = render::BlendFactor::One;
            blend.colorOp  = render::BlendOp::Add;
            blend.srcAlpha = render::BlendFactor::One;
            blend.dstAlpha = render::BlendFactor::One;
            blend.alphaOp  = render::BlendOp::Add;
            m_upsamplePipeline = stdRenderBabylon_CreateBloomPipeline(device,
                stdBabylon::shaders::bloomUpsampleFrag(), m_sceneFormat, blend);
        }
        if ( m_compositePipeline.isNull() )
        {
            m_compositePipeline = stdRenderBabylon_CreateBloomPipeline(device,
                stdBabylon::shaders::bloomCompositeFrag(), m_sceneFormat);
        }

        if ( m_prefilterPipeline.isNull() || m_downsamplePipeline.isNull()
            || m_upsamplePipeline.isNull() || m_compositePipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the bloom passes.\n");
            return false;
        }

        return true;
    }

    std::string_view StdRenderBabylonBloomEffect::name() const
    {
        return "bloom";
    }

    postfx::Stage StdRenderBabylonBloomEffect::stage() const
    {
        return postfx::Stage::Hdr;
    }

    bool StdRenderBabylonBloomEffect::active() const
    {
        return m_strength > 0.0f;
    }

    void StdRenderBabylonBloomEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyPipeline(m_prefilterPipeline);
        m_pDevice->destroyPipeline(m_downsamplePipeline);
        m_pDevice->destroyPipeline(m_upsamplePipeline);
        m_pDevice->destroyPipeline(m_compositePipeline);
        m_prefilterPipeline  = {};
        m_downsamplePipeline = {};
        m_upsamplePipeline   = {};
        m_compositePipeline  = {};
        m_pDevice = nullptr;
    }

    bool StdRenderBabylonBloomEffect::doRecord(postfx::PassContext& ctx)
    {
        if ( !prepare(ctx.resources.device()) )
        {
            return false;
        }

        // The upsamples add to what the downsamples left in the levels, so all five stay acquired: the
        // pool must not hand one out again in between.
        struct Level
        {
            render::TextureHandle texture;
            uint32_t width  = 0;
            uint32_t height = 0;
        };
        Level aLevels[stdRenderBabylon_kBloomLevels];
        for ( int i = 0; i < stdRenderBabylon_kBloomLevels; ++i )
        {
            Level& level  = aLevels[i];
            level.width   = stdRenderBabylon_BloomDimension(ctx.inputWidth, i + 1);
            level.height  = stdRenderBabylon_BloomDimension(ctx.inputHeight, i + 1);
            level.texture = ctx.targets.acquire(level.width, level.height, m_sceneFormat);
            if ( level.texture.isNull() )
            {
                STDLOG_ERROR("stdRenderBabylon: could not create the %ux%u bloom target.\n",
                    level.width, level.height);
                return false;
            }
        }

        const render::SamplerHandle linear = ctx.resources.linearClamp();

        const StdRenderBabylonBloomInput aScene[] = { { ctx.input, linear } };
        const float aPrefilter[4] = { stdRenderBabylon_kBloomThreshold, stdRenderBabylon_kBloomKnee,
            1.0f / (float)ctx.inputWidth, 1.0f / (float)ctx.inputHeight };
        if ( !stdRenderBabylon_RecordBloomPass(ctx.list, m_prefilterPipeline, aScene, aLevels[0].texture,
            render::LoadOp::DontCare, aPrefilter) )
        {
            return false;
        }

        // Both chains sample one level into its neighbour, with the texel size of the one they read.
        const auto recordStep = [&ctx, &aLevels, linear](render::PipelineHandle pipeline, int from, int to,
            render::LoadOp load)
        {
            const Level& source = aLevels[from];
            const StdRenderBabylonBloomInput aInputs[] = { { source.texture, linear } };
            const float aParams[4] = { 1.0f / (float)source.width, 1.0f / (float)source.height, 0.0f, 0.0f };
            return stdRenderBabylon_RecordBloomPass(ctx.list, pipeline, aInputs, aLevels[to].texture, load,
                aParams);
        };
        for ( int i = 1; i < stdRenderBabylon_kBloomLevels; ++i )
        {
            if ( !recordStep(m_downsamplePipeline, i - 1, i, render::LoadOp::DontCare) )
            {
                return false;
            }
        }
        for ( int i = stdRenderBabylon_kBloomLevels - 1; i > 0; --i )
        {
            if ( !recordStep(m_upsamplePipeline, i, i - 1, render::LoadOp::Load) )
            {
                return false;
            }
        }

        const StdRenderBabylonBloomInput aComposited[] = { { ctx.input, ctx.resources.nearestClamp() },
            { aLevels[0].texture, linear } };
        const float aComposite[4] = { m_strength, 0.0f, 0.0f, 0.0f };
        return stdRenderBabylon_RecordBloomPass(ctx.list, m_compositePipeline, aComposited, ctx.output,
            render::LoadOp::DontCare, aComposite);
    }

    void stdRenderBabylon_LogBloom(float strength, uint32_t width, uint32_t height)
    {
        STDLOG_STATUS("stdRenderBabylon: bloom on, strength %g; targets %ux%u, %ux%u, %ux%u, %ux%u, %ux%u, composite %ux%u.\n",
            (double)strength,
            stdRenderBabylon_BloomDimension(width, 1), stdRenderBabylon_BloomDimension(height, 1),
            stdRenderBabylon_BloomDimension(width, 2), stdRenderBabylon_BloomDimension(height, 2),
            stdRenderBabylon_BloomDimension(width, 3), stdRenderBabylon_BloomDimension(height, 3),
            stdRenderBabylon_BloomDimension(width, 4), stdRenderBabylon_BloomDimension(height, 4),
            stdRenderBabylon_BloomDimension(width, 5), stdRenderBabylon_BloomDimension(height, 5),
            width, height);
    }
}

bool stdRenderBabylon_SetBloom(float strength)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetBloom: not open.\n");
        return false;
    }

    if ( !std::isfinite(strength) )
    {
        STDLOG_ERROR("stdRenderBabylon_SetBloom: bloom %g is not finite.\n", (double)strength);
        return false;
    }

    const float maxStrength = stdRenderBabylon_aBloomStrength[stdRenderBabylon_kBloomMaxLevel];
    const float clamped     = std::clamp(strength, 0.0f, maxStrength);
    if ( clamped != strength )
    {
        STDLOG_STATUS("stdRenderBabylon: bloom %g is outside 0..%g; using %g.\n",
            (double)strength, (double)maxStrength, (double)clamped);
    }

    stdRenderBabylon_state.bloom             = clamped;
    stdRenderBabylon_state.bBloomSetupFailed = false;
    stdRenderBabylon_state.bBloomLogged      = false;
    return true;
}

float stdRenderBabylon_GetBloom()
{
    return stdRenderBabylon_state.bloom;
}
