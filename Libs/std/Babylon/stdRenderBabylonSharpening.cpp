// The contrast-adaptive sharpening (CAS) of the Babylon render adapter: its effect and its option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonSharpening.h"

#include <babylon/postfx/Resources.h>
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

namespace stdRenderBabylonInternal
{
    void StdRenderBabylonSharpeningEffect::setStrength(float strength)
    {
        m_strength = strength;
    }

    std::string_view StdRenderBabylonSharpeningEffect::name() const
    {
        return "sharpening";
    }

    postfx::Stage StdRenderBabylonSharpeningEffect::stage() const
    {
        return postfx::Stage::Ldr;
    }

    bool StdRenderBabylonSharpeningEffect::active() const
    {
        return m_strength > 0.0f;
    }

    void StdRenderBabylonSharpeningEffect::releaseResources()
    {
        for ( const auto& entry : m_aPipelines )
        {
            m_pDevice->destroyPipeline(entry.second);
        }
        m_aPipelines.clear();
        m_pDevice = nullptr;
    }

    bool StdRenderBabylonSharpeningEffect::doRecord(postfx::PassContext& ctx)
    {
        render::PipelineHandle pipeline;
        for ( const auto& entry : m_aPipelines )
        {
            if ( entry.first == ctx.outputFormat )
            {
                pipeline = entry.second;
                break;
            }
        }

        if ( pipeline.isNull() )
        {
            render::PipelineDesc desc;
            desc.vertexShader   = stdBabylon::shaders::presentVert();
            desc.fragmentShader = stdBabylon::shaders::casFrag();
            desc.primitive      = render::PrimitiveType::TriangleList;
            desc.colorTargets   = { render::ColorTargetDesc{ ctx.outputFormat, {} } };

            m_pDevice = &ctx.resources.device();
            pipeline  = m_pDevice->createPipeline(desc);
            if ( pipeline.isNull() )
            {
                return false;
            }
            m_aPipelines.emplace_back(ctx.outputFormat, pipeline);
        }

        const float aParams[4] = { 1.0f / (float)ctx.outputWidth, 1.0f / (float)ctx.outputHeight,
            m_strength, 0.0f };
        const render::TextureHandle aInputs[1] = { ctx.input };
        return postfx::Resources::recordFullscreenPass(ctx.list, ctx.output, pipeline, aInputs,
            ctx.resources.nearestClamp(), std::as_bytes(std::span<const float>(aParams)));
    }
}

bool stdRenderBabylon_SetSharpening(float strength)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetSharpening: not open.\n");
        return false;
    }

    if ( !std::isfinite(strength) )
    {
        STDLOG_ERROR("stdRenderBabylon_SetSharpening: sharpening %g is not finite.\n",
            (double)strength);
        return false;
    }

    const float clamped = std::clamp(strength, 0.0f, stdRenderBabylon_kMaxSharpening);
    if ( clamped != strength )
    {
        STDLOG_STATUS("stdRenderBabylon: sharpening %g is outside 0..%g; using %g.\n",
            (double)strength, (double)stdRenderBabylon_kMaxSharpening, (double)clamped);
    }

    stdRenderBabylon_state.sharpening      = clamped;
    stdRenderBabylon_state.bCasSetupFailed = false;
    return true;
}

float stdRenderBabylon_GetSharpening()
{
    return stdRenderBabylon_state.sharpening;
}
