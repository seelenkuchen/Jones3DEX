// The screen-space ambient occlusion of the Babylon render adapter: its effect and its option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonSsao.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>
#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <algorithm>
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
    // A dimension of the occlusion targets: half the scene's, rounded up.
    uint32_t stdRenderBabylon_SsaoDimension(uint32_t size)
    {
        return std::max(1u, (size + 1u) / 2u);
    }
}

namespace stdRenderBabylonInternal
{
    StdRenderBabylonSsaoEffect::StdRenderBabylonSsaoEffect(render::TextureFormat sceneFormat)
        : m_sceneFormat(sceneFormat)
        , m_occlusionFormat(sceneFormat)
    {
    }

    void StdRenderBabylonSsaoEffect::setLevel(int level)
    {
        m_level = level;
    }

    bool StdRenderBabylonSsaoEffect::prepare(render::Device& device)
    {
        m_pDevice         = &device;
        m_occlusionFormat = device.supportsFormat(render::TextureFormat::Rgba16F,
            render::TextureUsage::ColorTarget | render::TextureUsage::Sampled)
            ? render::TextureFormat::Rgba16F : m_sceneFormat;
        if ( m_occlusionPipeline.isNull() )
        {
            m_occlusionPipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::ssaoFrag(), m_occlusionFormat);
        }
        if ( m_blurPipeline.isNull() )
        {
            m_blurPipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::ssaoBlurFrag(), m_occlusionFormat);
        }
        if ( m_compositePipeline.isNull() )
        {
            m_compositePipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::ssaoCompositeFrag(), m_sceneFormat);
        }

        if ( m_occlusionPipeline.isNull() || m_blurPipeline.isNull() || m_compositePipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the ambient-occlusion passes.\n");
            return false;
        }

        return true;
    }

    std::string_view StdRenderBabylonSsaoEffect::name() const
    {
        return "ambient occlusion";
    }

    postfx::Stage StdRenderBabylonSsaoEffect::stage() const
    {
        return postfx::Stage::Hdr;
    }

    postfx::Needs StdRenderBabylonSsaoEffect::needs() const
    {
        postfx::Needs needs;
        needs.depth   = true;
        needs.normals = true;
        return needs;
    }

    bool StdRenderBabylonSsaoEffect::active() const
    {
        return m_level > 0;
    }

    void StdRenderBabylonSsaoEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyPipeline(m_occlusionPipeline);
        m_pDevice->destroyPipeline(m_blurPipeline);
        m_pDevice->destroyPipeline(m_compositePipeline);
        m_occlusionPipeline = {};
        m_blurPipeline      = {};
        m_compositePipeline = {};
        m_pDevice           = nullptr;
    }

    bool StdRenderBabylonSsaoEffect::doRecord(postfx::PassContext& ctx)
    {
        if ( !prepare(ctx.resources.device()) )
        {
            return false;
        }

        const uint32_t width  = stdRenderBabylon_SsaoDimension(ctx.inputWidth);
        const uint32_t height = stdRenderBabylon_SsaoDimension(ctx.inputHeight);
        const render::TextureHandle raw     = ctx.targets.acquire(width, height, m_occlusionFormat);
        const render::TextureHandle blurred = raw.isNull() ? render::TextureHandle{}
            : ctx.targets.acquire(width, height, m_occlusionFormat);
        if ( blurred.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the %ux%u ambient-occlusion targets.\n", width, height);
            return false;
        }

        const StdRenderBabylonSsaoLevel& level = stdRenderBabylon_aSsaoLevels[m_level];
        const postfx::Projection& projection   = ctx.frame.projection;
        const render::SamplerHandle nearest    = ctx.resources.nearestClamp();
        const float texelWidth  = 1.0f / (float)width;
        const float texelHeight = 1.0f / (float)height;

        const float aSsao[4]       = { projection.nearPlane, projection.farPlane, level.radius, level.bias };
        const float aParams[4]     = { level.intensity, (float)level.samples, texelWidth, texelHeight };
        const float aProjection[4] = { projection.tanHalfFovX, projection.tanHalfFovY, (float)width, (float)height };
        const std::span<const float> aOcclusionBlocks[] = { aSsao, aParams, aProjection };
        const StdRenderBabylonPassInput aGeometry[]     = { { ctx.frame.depth, nearest }, { ctx.frame.normals, nearest } };
        if ( !stdRenderBabylon_RecordFullscreenPass(ctx.list, m_occlusionPipeline, aGeometry, raw, aOcclusionBlocks) )
        {
            return false;
        }

        // The blur's depth weight follows the level's radius, so its reach stays the same fraction of
        // the occlusion kernel and it does not bleed across a nearer silhouette.
        const float aBlur[4]      = { texelWidth, texelHeight, projection.nearPlane, projection.farPlane };
        const float aBlurDepth[4] = { 1.0f / std::max(level.radius * 4.0f, 1.0e-4f), 0.0f, 0.0f, 0.0f };
        const std::span<const float> aBlurBlocks[] = { aBlur, aBlurDepth };
        const StdRenderBabylonPassInput aRaw[]     = { { raw, nearest }, { ctx.frame.depth, nearest } };
        if ( !stdRenderBabylon_RecordFullscreenPass(ctx.list, m_blurPipeline, aRaw, blurred, aBlurBlocks) )
        {
            return false;
        }

        const float aComposite[4] = { stdRenderBabylon_kSurfaceTags.ordinary, 0.0f, 0.0f, 0.0f };
        const StdRenderBabylonPassInput aComposited[] = { { ctx.input, nearest },
            { blurred, ctx.resources.linearClamp() }, { ctx.frame.normals, nearest } };
        return stdRenderBabylon_RecordFullscreenPass(ctx.list, m_compositePipeline, aComposited, ctx.output, aComposite);
    }

    void stdRenderBabylon_LogSsao(int level, uint32_t width, uint32_t height)
    {
        const StdRenderBabylonSsaoLevel& values = stdRenderBabylon_aSsaoLevels[level];
        STDLOG_STATUS("stdRenderBabylon: ambient occlusion on, level %d, %d samples, radius %g; targets %ux%u, composite %ux%u.\n",
            level, values.samples, (double)values.radius, stdRenderBabylon_SsaoDimension(width),
            stdRenderBabylon_SsaoDimension(height), width, height);
    }
}

bool stdRenderBabylon_SetSsao(int level)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetSsao: not open.\n");
        return false;
    }

    const int clamped = std::clamp(level, 0, stdRenderBabylon_kSsaoMaxLevel);
    if ( clamped != level )
    {
        STDLOG_STATUS("stdRenderBabylon: ambient-occlusion level %d is outside 0..%d; using %d.\n",
            level, stdRenderBabylon_kSsaoMaxLevel, clamped);
    }

    stdRenderBabylon_state.ssao             = clamped;
    stdRenderBabylon_state.bSsaoSetupFailed = false;
    stdRenderBabylon_state.bSsaoLogged      = false;
    return true;
}

int stdRenderBabylon_GetSsao()
{
    return stdRenderBabylon_state.ssao;
}
