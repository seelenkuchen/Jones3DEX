// The camera motion blur of the Babylon render adapter: its effect and its option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonMotionBlur.h"

#include <babylon/postfx/Resources.h>
#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <algorithm>
#include <cstring>
#include <span>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonFullscreenPass.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace stdRenderBabylonInternal
{
    StdRenderBabylonMotionBlurEffect::StdRenderBabylonMotionBlurEffect(render::TextureFormat sceneFormat)
        : m_sceneFormat(sceneFormat)
    {
    }

    void StdRenderBabylonMotionBlurEffect::setSettings(const StdRenderBabylonMotionBlurSettings& settings)
    {
        m_settings = settings;
    }

    bool StdRenderBabylonMotionBlurEffect::prepare(render::Device& device)
    {
        m_pDevice = &device;
        if ( m_pipeline.isNull() )
        {
            m_pipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::motionBlurFrag(), m_sceneFormat);
        }

        if ( m_pipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the motion-blur pass.\n");
            return false;
        }

        return true;
    }

    std::string_view StdRenderBabylonMotionBlurEffect::name() const
    {
        return "motion blur";
    }

    postfx::Stage StdRenderBabylonMotionBlurEffect::stage() const
    {
        return postfx::Stage::Hdr;
    }

    postfx::Needs StdRenderBabylonMotionBlurEffect::needs() const
    {
        postfx::Needs needs;
        needs.depth   = true;
        needs.normals = true;
        return needs;
    }

    bool StdRenderBabylonMotionBlurEffect::active() const
    {
        return m_settings.level > 0;
    }

    void StdRenderBabylonMotionBlurEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyPipeline(m_pipeline);
        m_pipeline = {};
        m_pDevice  = nullptr;
    }

    bool StdRenderBabylonMotionBlurEffect::doRecord(postfx::PassContext& ctx)
    {
        if ( !prepare(ctx.resources.device()) )
        {
            return false;
        }

        const StdRenderBabylonMotionBlurLevel& level = stdRenderBabylon_aMotionBlurLevels[m_settings.level];
        const postfx::Projection& projection         = ctx.frame.projection;
        const float width  = (float)ctx.inputWidth;
        const float height = (float)ctx.inputHeight;

        float aCameras[24];
        std::memcpy(aCameras, m_settings.aCurrentCamera, sizeof(m_settings.aCurrentCamera));
        std::memcpy(aCameras + 12, m_settings.aPreviousCamera, sizeof(m_settings.aPreviousCamera));
        const float aParams0[4] = { projection.nearPlane, projection.farPlane, level.shutter,
            level.maxLength * height };
        const float aParams1[4] = { width, height, projection.tanHalfFovX, (float)level.taps };
        const float aParams2[4] = { level.depthFalloff, 0.0f, 0.0f, 0.0f };
        const std::span<const float> aBlocks[] = { aCameras, aParams0, aParams1, aParams2 };

        const render::SamplerHandle nearest = ctx.resources.nearestClamp();
        const StdRenderBabylonPassInput aInputs[] = { { ctx.input, ctx.resources.linearClamp() },
            { ctx.frame.depth, nearest }, { ctx.frame.normals, nearest } };
        return stdRenderBabylon_RecordFullscreenPass(ctx.list, m_pipeline, aInputs, ctx.output, aBlocks);
    }

    void stdRenderBabylon_LogMotionBlur(int level, uint32_t height)
    {
        const StdRenderBabylonMotionBlurLevel& values = stdRenderBabylon_aMotionBlurLevels[level];
        STDLOG_STATUS("stdRenderBabylon: motion blur on, level %d, %d taps, shutter %g, up to %g px.\n",
            level, values.taps, (double)values.shutter, (double)(values.maxLength * (float)height));
    }
}

bool stdRenderBabylon_SetMotionBlur(int level)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetMotionBlur: not open.\n");
        return false;
    }

    const int clamped = std::clamp(level, 0, stdRenderBabylon_kMotionBlurMaxLevel);
    if ( clamped != level )
    {
        STDLOG_STATUS("stdRenderBabylon: motion-blur level %d is outside 0..%d; using %d.\n",
            level, stdRenderBabylon_kMotionBlurMaxLevel, clamped);
    }

    stdRenderBabylon_state.motionBlur             = clamped;
    stdRenderBabylon_state.bMotionBlurSetupFailed = false;
    stdRenderBabylon_state.bMotionBlurLogged      = false;
    // A new level starts a fresh history, so the first frame after the change has no blur.
    stdRenderBabylon_state.bMotionBlurActive      = false;
    stdRenderBabylon_state.bHasCameraTransform    = false;
    return true;
}

int stdRenderBabylon_GetMotionBlur()
{
    return stdRenderBabylon_state.motionBlur;
}
