// The depth of field of the Babylon render adapter: its effect, its options and the focus tracking.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonDepthOfField.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>
#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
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
    constexpr float stdRenderBabylon_kDofFocusSmoothingTime = 0.2f; // seconds to reach a new focus
    constexpr float stdRenderBabylon_kDofMaxRadius          = 6.0f; // half-res texels at strength 1
    constexpr float stdRenderBabylon_kDofGameplayStartScale = 6.0f;
    constexpr float stdRenderBabylon_kDofGameplayMinStart    = 1.5f;
    constexpr float stdRenderBabylon_kDofGameplaySpanScale  = 24.0f;
    constexpr float stdRenderBabylon_kDofGameplayMinSpan     = 6.0f;
    constexpr float stdRenderBabylon_kDofCutsceneDeadScale  = 0.25f;
    constexpr float stdRenderBabylon_kDofCutsceneSpanScale  = 1.2f;
    constexpr float stdRenderBabylon_kDofCutsceneMinDead     = 0.1f;
    constexpr float stdRenderBabylon_kDofCutsceneMinSpan     = 1.0f;

    // The game draws its sky at a depth of 0.99996948, behind everything but what touches the far plane.
    constexpr float stdRenderBabylon_kDofSkyDepth = 0.99996f;
}

namespace stdRenderBabylonInternal
{
    StdRenderBabylonDepthOfFieldEffect::StdRenderBabylonDepthOfFieldEffect(render::TextureFormat sceneFormat)
        : m_sceneFormat(sceneFormat)
    {
    }

    void StdRenderBabylonDepthOfFieldEffect::setSettings(const StdRenderBabylonDepthOfFieldSettings& settings)
    {
        m_settings = settings;
    }

    bool StdRenderBabylonDepthOfFieldEffect::prepare(render::Device& device)
    {
        m_pDevice = &device;
        if ( m_gatherPipeline.isNull() )
        {
            m_gatherPipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::dofGatherFrag(), m_sceneFormat);
        }
        if ( m_compositePipeline.isNull() )
        {
            m_compositePipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::dofCompositeFrag(), m_sceneFormat);
        }

        if ( m_gatherPipeline.isNull() || m_compositePipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the depth-of-field passes.\n");
            return false;
        }

        return true;
    }

    std::string_view StdRenderBabylonDepthOfFieldEffect::name() const
    {
        return "depth of field";
    }

    postfx::Stage StdRenderBabylonDepthOfFieldEffect::stage() const
    {
        return postfx::Stage::Hdr;
    }

    postfx::Needs StdRenderBabylonDepthOfFieldEffect::needs() const
    {
        postfx::Needs needs;
        needs.depth = true;
        return needs;
    }

    bool StdRenderBabylonDepthOfFieldEffect::active() const
    {
        return m_settings.bEnabled;
    }

    void StdRenderBabylonDepthOfFieldEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyPipeline(m_gatherPipeline);
        m_pDevice->destroyPipeline(m_compositePipeline);
        m_gatherPipeline    = {};
        m_compositePipeline = {};
        m_pDevice           = nullptr;
    }

    bool StdRenderBabylonDepthOfFieldEffect::doRecord(postfx::PassContext& ctx)
    {
        if ( !prepare(ctx.resources.device()) )
        {
            return false;
        }

        const uint32_t blurWidth  = std::max(1u, (ctx.inputWidth + 1u) / 2u);
        const uint32_t blurHeight = std::max(1u, (ctx.inputHeight + 1u) / 2u);
        const render::TextureHandle blur = ctx.targets.acquire(blurWidth, blurHeight, m_sceneFormat);
        if ( blur.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the %ux%u depth-of-field blur target.\n",
                blurWidth, blurHeight);
            return false;
        }

        // The circle of confusion's ramp. In gameplay x is where the blur starts and y its span; in cutscene
        // mode x is the dead zone around the focus and y its span. Keeping the tuning here means the shaders
        // carry no magic numbers of their own.
        const float focus = m_settings.focus;
        const float ramp  = m_settings.bCutscene
            ? std::max(focus * stdRenderBabylon_kDofCutsceneDeadScale, stdRenderBabylon_kDofCutsceneMinDead)
            : std::max(focus * stdRenderBabylon_kDofGameplayStartScale, stdRenderBabylon_kDofGameplayMinStart);
        const float span  = m_settings.bCutscene
            ? std::max(focus * stdRenderBabylon_kDofCutsceneSpanScale, stdRenderBabylon_kDofCutsceneMinSpan)
            : std::max(focus * stdRenderBabylon_kDofGameplaySpanScale, stdRenderBabylon_kDofGameplayMinSpan);
        // A sharp sky needs the blur's radius in the pixels of the input, twice the half-size texels.
        const float aCoC[4] = { ramp, span, m_settings.bSharpSky ? stdRenderBabylon_kDofSkyDepth : 0.0f,
            m_settings.bSharpSky ? 2.0f * m_settings.strength * stdRenderBabylon_kDofMaxRadius : 0.0f };
        const float aDof[4] = { focus, m_settings.nearPlane, m_settings.farPlane,
            m_settings.bCutscene ? 1.0f : 0.0f };
        const float aParams[4] = { m_settings.strength, stdRenderBabylon_kDofMaxRadius,
            1.0f / (float)blurWidth, 1.0f / (float)blurHeight };

        const render::SamplerHandle nearest = ctx.resources.nearestClamp();
        const StdRenderBabylonPassInput aGathered[] = { { ctx.input, nearest }, { ctx.frame.depth, nearest } };
        const std::span<const float> aGatherBlocks[] = { aDof, aParams, aCoC };
        if ( !stdRenderBabylon_RecordFullscreenPass(ctx.list, m_gatherPipeline, aGathered, blur, aGatherBlocks) )
        {
            return false;
        }

        const StdRenderBabylonPassInput aComposited[] = { { ctx.input, nearest },
            { blur, ctx.resources.linearClamp() }, { ctx.frame.depth, nearest } };
        const std::span<const float> aCompositeBlocks[] = { aDof, aCoC };
        return stdRenderBabylon_RecordFullscreenPass(ctx.list, m_compositePipeline, aComposited, ctx.output,
            aCompositeBlocks);
    }

    void stdRenderBabylon_LogDepthOfField(bool bCutscene, float strength, float focus)
    {
        STDLOG_STATUS("stdRenderBabylon: depth of field on, %s, strength %g, focus %g.\n",
            bCutscene ? "cutscenes" : "gameplay", (double)strength, (double)focus);
    }
}

bool stdRenderBabylon_SetDepthOfField(bool bCutscenes, bool bGameplay, float strength)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetDepthOfField: not open.\n");
        return false;
    }

    if ( !std::isfinite(strength) )
    {
        STDLOG_ERROR("stdRenderBabylon_SetDepthOfField: strength %g is not finite.\n",
            (double)strength);
        return false;
    }

    const float clamped = std::clamp(strength, stdRenderBabylon_kMinDofStrength,
        stdRenderBabylon_kMaxDofStrength);
    if ( clamped != strength )
    {
        STDLOG_STATUS("stdRenderBabylon: depth of field strength %g is outside %g..%g; using %g.\n",
            (double)strength, (double)stdRenderBabylon_kMinDofStrength,
            (double)stdRenderBabylon_kMaxDofStrength, (double)clamped);
    }

    stdRenderBabylon_state.bDofCutscenes  = bCutscenes;
    stdRenderBabylon_state.bDofGameplay   = bGameplay;
    stdRenderBabylon_state.dofStrength    = clamped;
    stdRenderBabylon_state.bDofSetupFailed = false;
    stdRenderBabylon_state.bDofLogged      = false;
    return true;
}

bool stdRenderBabylon_GetDepthOfFieldCutscenes()
{
    return stdRenderBabylon_state.bDofCutscenes;
}

bool stdRenderBabylon_GetDepthOfFieldGameplay()
{
    return stdRenderBabylon_state.bDofGameplay;
}

float stdRenderBabylon_GetDepthOfFieldStrength()
{
    return stdRenderBabylon_state.dofStrength;
}

void stdRenderBabylon_SetFocus(float distance, bool bCutscene, float nearPlane, float farPlane,
    float deltaTime)
{
    if ( !stdRenderBabylon_state.pDevice || !std::isfinite(distance) )
    {
        return;
    }

    const float clamped = std::max(distance, 0.0f);
    stdRenderBabylon_state.bFocusCutscene = bCutscene;
    stdRenderBabylon_state.focusNearPlane = std::isfinite(nearPlane) ? nearPlane : 0.1f;
    stdRenderBabylon_state.focusFarPlane  = std::isfinite(farPlane) ? farPlane : 1000.0f;
    stdRenderBabylon_state.focusTarget    = clamped;

    if ( !stdRenderBabylon_state.bHasFocus )
    {
        stdRenderBabylon_state.focusDistance = clamped;
        stdRenderBabylon_state.bHasFocus     = true;
        return;
    }

    // Added: an exponential approach whose remaining gap falls to about 2% over the first 0.2 s of
    // game time, so the transition is frame-rate independent and settles quickly. A non-positive
    // step snaps instead (a paused or reset clock).
    const float alpha = deltaTime > 0.0f
        ? 1.0f - std::exp(-4.0f * deltaTime / stdRenderBabylon_kDofFocusSmoothingTime)
        : 1.0f;
    stdRenderBabylon_state.focusDistance +=
        (stdRenderBabylon_state.focusTarget - stdRenderBabylon_state.focusDistance) * alpha;
}

float stdRenderBabylon_GetFocusDistance()
{
    return stdRenderBabylon_state.focusDistance;
}

void stdRenderBabylon_SetSharpSky(bool bSharp)
{
    stdRenderBabylon_state.bSharpSky = bSharp;
}

bool stdRenderBabylon_GetSharpSky()
{
    return stdRenderBabylon_state.bSharpSky;
}
