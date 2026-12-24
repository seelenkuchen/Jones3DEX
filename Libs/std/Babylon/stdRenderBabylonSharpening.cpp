// The contrast-adaptive sharpening (CAS) stage of the Babylon render adapter: its effect, its source
// image and its option.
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

    // Added: frees the sharpening stage's presented-size source image. Recreated by the next
    // present that sharpens after a display or window size change.
    void stdRenderBabylon_FreeCasTarget()
    {
        stdRenderBabylon_DestroyTexture(stdRenderBabylon_state.casSourceTarget);
        stdRenderBabylon_state.casSourceTarget = {};
        stdRenderBabylon_state.casWidth        = 0;
        stdRenderBabylon_state.casHeight       = 0;
    }

    // Added: the presented-size Rgba8 image the sharpening stage reads, made when its size
    // changes. False, logging why, when it can't be created; there is none then.
    bool stdRenderBabylon_EnsureCasTarget(uint32_t width, uint32_t height)
    {
        if ( width == 0 || height == 0 )
        {
            return false;
        }

        if ( !stdRenderBabylon_state.casSourceTarget.isNull()
            && stdRenderBabylon_state.casWidth == width
            && stdRenderBabylon_state.casHeight == height )
        {
            return true;
        }

        stdRenderBabylon_FreeCasTarget();

        render::TextureDesc desc;
        desc.width     = width;
        desc.height    = height;
        desc.mipLevels = 1;
        desc.format    = render::TextureFormat::Rgba8;
        desc.usage     = render::TextureUsage::ColorTarget | render::TextureUsage::Sampled;

        const render::TextureHandle target = stdRenderBabylon_state.pDevice->createTexture(desc);
        if ( target.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the %ux%u sharpening source.\n",
                width, height);
            return false;
        }

        stdRenderBabylon_state.casSourceTarget = target;
        stdRenderBabylon_state.casWidth        = width;
        stdRenderBabylon_state.casHeight       = height;
        return true;
    }

    // Added: the sharpening pass from source (the presented-size Rgba8 image) into target (the
    // swapchain for a null handle), in format. False, having logged nothing, when a resource can't be
    // made or a pass can't be started or ended; the caller then presents without sharpening.
    bool stdRenderBabylon_RecordSharpening(render::CommandList& list, render::TextureHandle source,
        render::TextureHandle target, render::TextureFormat format, uint32_t width, uint32_t height)
    {
        if ( source.isNull() || width == 0 || height == 0 )
        {
            return false;
        }

        StdRenderBabylonSharpeningEffect& effect = *stdRenderBabylon_state.pSharpening;
        effect.setStrength(stdRenderBabylon_state.sharpening);
        return stdRenderBabylon_RecordEffect(list, effect,
            StdRenderBabylonImage{ source, render::TextureFormat::Rgba8, width, height },
            StdRenderBabylonImage{ target, format, width, height });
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
