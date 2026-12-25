// The light shafts of the Babylon render adapter: their effect and their option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonLightShafts.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>
#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonFullscreenPass.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    constexpr float stdRenderBabylon_kLightShaftDecay     = 0.96f;
    constexpr float stdRenderBabylon_kLightShaftRayLength = 0.95f;
    constexpr float stdRenderBabylon_kLightShaftSkyScale  = 0.15f; // keep the clouds themselves crisp
}

namespace stdRenderBabylonInternal
{
    StdRenderBabylonLightShaftsEffect::StdRenderBabylonLightShaftsEffect(StdRenderBabylonSkyLight& skyLight,
        render::TextureFormat sceneFormat)
        : m_skyLight(skyLight)
        , m_sceneFormat(sceneFormat)
    {
    }

    void StdRenderBabylonLightShaftsEffect::setStrength(float strength)
    {
        m_strength = strength;
    }

    bool StdRenderBabylonLightShaftsEffect::prepare(render::Device& device)
    {
        m_pDevice = &device;
        if ( m_blurPipeline.isNull() )
        {
            m_blurPipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::lightshaftBlurFrag(), m_skyLight.format());
        }
        if ( m_compositePipeline.isNull() )
        {
            m_compositePipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::lightshaftCompositeFrag(), m_sceneFormat);
        }

        if ( m_blurPipeline.isNull() || m_compositePipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the light-shaft passes.\n");
            return false;
        }

        return true;
    }

    render::TextureHandle StdRenderBabylonLightShaftsEffect::blurTarget() const
    {
        return m_blurTarget;
    }

    std::string_view StdRenderBabylonLightShaftsEffect::name() const
    {
        return "light shafts";
    }

    postfx::Stage StdRenderBabylonLightShaftsEffect::stage() const
    {
        return postfx::Stage::Hdr;
    }

    postfx::Needs StdRenderBabylonLightShaftsEffect::needs() const
    {
        postfx::Needs needs;
        needs.normals = true;
        return needs;
    }

    bool StdRenderBabylonLightShaftsEffect::active() const
    {
        return m_strength > 0.0f;
    }

    void StdRenderBabylonLightShaftsEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyPipeline(m_blurPipeline);
        m_pDevice->destroyPipeline(m_compositePipeline);
        m_blurPipeline      = {};
        m_compositePipeline = {};
        m_blurTarget        = {};
        m_pDevice           = nullptr;
    }

    bool StdRenderBabylonLightShaftsEffect::doRecord(postfx::PassContext& ctx)
    {
        const StdRenderBabylonSkyLight::Light* const pLight = m_skyLight.record(ctx);
        if ( !pLight || !prepare(ctx.resources.device()) )
        {
            return false;
        }

        m_blurTarget = ctx.targets.acquire(pLight->maskWidth, pLight->maskHeight, m_skyLight.format());
        if ( m_blurTarget.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the %ux%u light-shaft target.\n", pLight->maskWidth,
                pLight->maskHeight);
            return false;
        }

        const render::SamplerHandle linear  = ctx.resources.linearClamp();
        const render::SamplerHandle nearest = ctx.resources.nearestClamp();

        const StdRenderBabylonPassInput aSky[] = { { pLight->mask, linear }, { pLight->centroid, nearest },
            { pLight->strength, nearest } };
        const float aBlur[4] = { stdRenderBabylon_kLightShaftDecay, stdRenderBabylon_kLightShaftRayLength,
            0.0f, 0.0f };
        if ( !stdRenderBabylon_RecordFullscreenPass(ctx.list, m_blurPipeline, aSky, m_blurTarget, aBlur) )
        {
            return false;
        }

        const StdRenderBabylonPassInput aComposited[] = { { ctx.input, nearest }, { m_blurTarget, linear },
            { ctx.frame.normals, nearest } };
        const float aComposite[4] = { m_strength, stdRenderBabylon_kLightShaftSkyScale,
            stdRenderBabylon_kSurfaceTags.sky, 0.0f };
        return stdRenderBabylon_RecordFullscreenPass(ctx.list, m_compositePipeline, aComposited, ctx.output,
            aComposite);
    }

    void stdRenderBabylon_LogLightShafts(int level, float strength, const StdRenderBabylonSkyLight::Light& light,
        uint32_t width, uint32_t height)
    {
        STDLOG_STATUS("stdRenderBabylon: light shafts on, level %d, strength %g; mask %ux%u, %zu reduce levels, composite %ux%u.\n",
            level, (double)strength, light.maskWidth, light.maskHeight, light.numReduceLevels, width, height);
    }
}

#ifdef J3D_TEST
bool stdRenderBabylonInternal::stdRenderBabylon_RanLightShaftsForTest()
{
    // The status line is due again whenever the option is set, and logged by the first frame that runs.
    return stdRenderBabylon_state.bShaftsLogged
        && stdRenderBabylon_RanInOutputScene(stdRenderBabylon_state.pOutput->lightShafts)
        && stdRenderBabylon_state.pOutput->skyLight.light();
}

bool stdRenderBabylon_GetLightShaftValueForTest(uint32_t x, uint32_t y, float* pValue)
{
    if ( pValue )
    {
        *pValue = 0.0f;
    }

    if ( !stdRenderBabylon_RanLightShaftsForTest() )
    {
        return false;
    }

    const StdRenderBabylonOutput& output = *stdRenderBabylon_state.pOutput;
    const render::TextureFormat format   = output.skyLight.format();
    const uint32_t width      = stdRenderBabylon_state.width;
    const uint32_t height     = stdRenderBabylon_state.height;
    const uint32_t blurWidth  = output.skyLight.light()->maskWidth;
    const uint32_t blurHeight = output.skyLight.light()->maskHeight;
    if ( x >= width || y >= height )
    {
        return false;
    }

    const std::vector<std::byte> texels =
        stdRenderBabylon_state.pDevice->readTexture(output.lightShafts.blurTarget(), 0);
    const size_t expected = (size_t)blurWidth * blurHeight
        * (format == render::TextureFormat::Rgba16F ? 8u : 4u);
    if ( texels.size() != expected )
    {
        return false;
    }

    // The composite samples the half-res blur with a linear sampler at the full-res pixel centre.
    float fx = ((float)x + 0.5f) / (float)width * (float)blurWidth - 0.5f;
    float fy = ((float)y + 0.5f) / (float)height * (float)blurHeight - 0.5f;
    fx = std::clamp(fx, 0.0f, (float)(blurWidth - 1u));
    fy = std::clamp(fy, 0.0f, (float)(blurHeight - 1u));
    const uint32_t x0 = (uint32_t)fx;
    const uint32_t y0 = (uint32_t)fy;
    const uint32_t x1 = std::min(x0 + 1u, blurWidth - 1u);
    const uint32_t y1 = std::min(y0 + 1u, blurHeight - 1u);
    const float tx = fx - (float)x0;
    const float ty = fy - (float)y0;
    const float a = stdRenderBabylon_ReadSkyLightTexel(texels, format,
        (size_t)y0 * blurWidth + x0);
    const float b = stdRenderBabylon_ReadSkyLightTexel(texels, format,
        (size_t)y0 * blurWidth + x1);
    const float c = stdRenderBabylon_ReadSkyLightTexel(texels, format,
        (size_t)y1 * blurWidth + x0);
    const float d = stdRenderBabylon_ReadSkyLightTexel(texels, format,
        (size_t)y1 * blurWidth + x1);
    if ( pValue )
    {
        *pValue = (a * (1.0f - tx) + b * tx) * (1.0f - ty)
            + (c * (1.0f - tx) + d * tx) * ty;
    }
    return true;
}
#endif

bool stdRenderBabylon_SetLightShafts(int level)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetLightShafts: not open.\n");
        return false;
    }

    const int clamped = std::clamp(level, 0, stdRenderBabylon_kLightShaftsMaxLevel);
    if ( clamped != level )
    {
        STDLOG_STATUS("stdRenderBabylon: light shafts level %d is outside 0..%d; using %d.\n",
            level, stdRenderBabylon_kLightShaftsMaxLevel, clamped);
    }

    stdRenderBabylon_state.lightShafts        = clamped;
    stdRenderBabylon_state.lightShaftStrength = stdRenderBabylon_aLightShaftStrength[clamped];
    stdRenderBabylon_state.bShaftsSetupFailed = false;
    stdRenderBabylon_state.bShaftsLogged      = false;
    return true;
}

int stdRenderBabylon_GetLightShafts()
{
    return stdRenderBabylon_state.lightShafts;
}
