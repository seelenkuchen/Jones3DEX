// The water ripples (M9.17) of the Babylon render adapter: their effect and their option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonWaterRipples.h"

#include <babylon/postfx/Resources.h>
#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <span>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonFullscreenPass.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    constexpr float stdRenderBabylon_kWaterRippleAmplitude        = 0.0025f; // fraction of the height of the scene it runs on
    constexpr float stdRenderBabylon_kWaterRippleScale            = 7.0f;    // radians of the waves across the screen
    constexpr float stdRenderBabylon_kWaterRippleSpeed1           = 0.9f;    // radians per second
    constexpr float stdRenderBabylon_kWaterRippleSpeed2           = 1.3f;
    constexpr float stdRenderBabylon_kWaterRippleSlopeScale       = 0.35f;   // slope to highlight normal
    constexpr float stdRenderBabylon_kWaterRippleHighlight        = 0.035f;
    constexpr float stdRenderBabylon_kWaterRippleHighlightPower   = 24.0f;
}

namespace stdRenderBabylonInternal
{
    StdRenderBabylonWaterRipplesEffect::StdRenderBabylonWaterRipplesEffect(render::TextureFormat sceneFormat)
        : m_sceneFormat(sceneFormat)
    {
    }

    void StdRenderBabylonWaterRipplesEffect::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    void StdRenderBabylonWaterRipplesEffect::setTime(float seconds)
    {
        m_time = seconds;
    }

    bool StdRenderBabylonWaterRipplesEffect::prepare(render::Device& device)
    {
        m_pDevice = &device;
        if ( m_pipeline.isNull() )
        {
            m_pipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::waterRipplesFrag(), m_sceneFormat);
        }

        if ( m_pipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the water-ripple pass.\n");
            return false;
        }

        return true;
    }

    std::string_view StdRenderBabylonWaterRipplesEffect::name() const
    {
        return "water ripples";
    }

    postfx::Stage StdRenderBabylonWaterRipplesEffect::stage() const
    {
        return postfx::Stage::Hdr;
    }

    postfx::Needs StdRenderBabylonWaterRipplesEffect::needs() const
    {
        postfx::Needs needs;
        needs.normals = true;
        return needs;
    }

    bool StdRenderBabylonWaterRipplesEffect::active() const
    {
        return m_bEnabled;
    }

    void StdRenderBabylonWaterRipplesEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyPipeline(m_pipeline);
        m_pipeline = {};
        m_pDevice  = nullptr;
    }

    bool StdRenderBabylonWaterRipplesEffect::doRecord(postfx::PassContext& ctx)
    {
        if ( !prepare(ctx.resources.device()) )
        {
            return false;
        }

        const float aWater[4] = { m_time, stdRenderBabylon_kWaterRippleAmplitude,
            stdRenderBabylon_kWaterRippleScale, stdRenderBabylon_kSurfaceTags.water };
        const float aShape[4] = { stdRenderBabylon_kWaterRippleHighlight,
            stdRenderBabylon_kWaterRippleHighlightPower,
            stdRenderBabylon_kWaterRippleSpeed1, stdRenderBabylon_kWaterRippleSpeed2 };
        const float aSize[4] = { (float)ctx.inputWidth, (float)ctx.inputHeight,
            stdRenderBabylon_kWaterRippleSlopeScale, 0.0f };
        const std::span<const float> aBlocks[] = { aWater, aShape, aSize };

        // The pixel's own sample of the scene, the offset one, and the water tag.
        const render::SamplerHandle nearest = ctx.resources.nearestClamp();
        const StdRenderBabylonPassInput aInputs[] = { { ctx.input, nearest },
            { ctx.input, ctx.resources.linearClamp() }, { ctx.frame.normals, nearest } };
        return stdRenderBabylon_RecordFullscreenPass(ctx.list, m_pipeline, aInputs, ctx.output, aBlocks);
    }

    void stdRenderBabylon_LogWaterRipples(uint32_t width, uint32_t height)
    {
        STDLOG_STATUS("stdRenderBabylon: water ripples on, amplitude %g of the height, scale %g, target %ux%u.\n",
            (double)stdRenderBabylon_kWaterRippleAmplitude, (double)stdRenderBabylon_kWaterRippleScale, width, height);
    }
}

bool stdRenderBabylon_SetWaterRipples(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetWaterRipples: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bWaterRipples     = bEnabled;
    stdRenderBabylon_state.bWaterSetupFailed = false;
    stdRenderBabylon_state.bWaterLogged      = false;
    return true;
}

bool stdRenderBabylon_GetWaterRipples()
{
    return stdRenderBabylon_state.bWaterRipples;
}
