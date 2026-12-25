// The lens flare of the Babylon render adapter: its effect and its option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonLensFlare.h"

#include <babylon/postfx/Resources.h>
#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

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
    struct StdRenderBabylonFlareGhost
    {
        float t;         // fraction along the light-to-centre line, 1 at the centre
        float radius;    // screen-height units
        float intensity;
        float aTint[3];
    };
    constexpr StdRenderBabylonFlareGhost stdRenderBabylon_aFlareGhosts[] = {
        { 0.75f, 0.045f, 0.45f, { 1.00f, 0.72f, 0.38f } },
        { 1.40f, 0.025f, 0.35f, { 0.40f, 0.78f, 1.00f } },
        { 1.95f, 0.035f, 0.30f, { 0.55f, 1.00f, 0.65f } },
        { 2.60f, 0.055f, 0.22f, { 1.00f, 0.50f, 0.90f } },
    };
    constexpr int stdRenderBabylon_kNumFlareGhosts =
        (int)(sizeof(stdRenderBabylon_aFlareGhosts) / sizeof(stdRenderBabylon_aFlareGhosts[0]));
    constexpr float stdRenderBabylon_kFlareGain          = 0.65f;
    constexpr float stdRenderBabylon_kFlareHaloRadius    = 0.25f;
    constexpr float stdRenderBabylon_kFlareHaloIntensity = 0.30f;
}

namespace stdRenderBabylonInternal
{
    StdRenderBabylonLensFlareEffect::StdRenderBabylonLensFlareEffect(StdRenderBabylonSkyLight& skyLight,
        render::TextureFormat sceneFormat)
        : m_skyLight(skyLight)
        , m_sceneFormat(sceneFormat)
    {
    }

    void StdRenderBabylonLensFlareEffect::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    bool StdRenderBabylonLensFlareEffect::prepare(render::Device& device)
    {
        m_pDevice = &device;
        if ( m_pipeline.isNull() )
        {
            m_pipeline = stdRenderBabylon_CreateFullscreenPipeline(device,
                stdBabylon::shaders::lensFlareFrag(), m_sceneFormat);
        }

        if ( m_pipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the lens-flare pass.\n");
            return false;
        }

        return true;
    }

    std::string_view StdRenderBabylonLensFlareEffect::name() const
    {
        return "lens flare";
    }

    postfx::Stage StdRenderBabylonLensFlareEffect::stage() const
    {
        return postfx::Stage::Hdr;
    }

    postfx::Needs StdRenderBabylonLensFlareEffect::needs() const
    {
        postfx::Needs needs;
        needs.normals = true;
        return needs;
    }

    bool StdRenderBabylonLensFlareEffect::active() const
    {
        return m_bEnabled;
    }

    void StdRenderBabylonLensFlareEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyPipeline(m_pipeline);
        m_pipeline = {};
        m_pDevice  = nullptr;
    }

    bool StdRenderBabylonLensFlareEffect::doRecord(postfx::PassContext& ctx)
    {
        const StdRenderBabylonSkyLight::Light* const pLight = m_skyLight.record(ctx);
        if ( !pLight || !prepare(ctx.resources.device()) )
        {
            return false;
        }

        // One float4 of settings, then one per ghost, then one tint per ghost.
        float aUniforms[4 * (1 + 2 * stdRenderBabylon_kNumFlareGhosts)] = { stdRenderBabylon_kFlareGain,
            (float)ctx.inputWidth / (float)ctx.inputHeight, stdRenderBabylon_kFlareHaloRadius,
            stdRenderBabylon_kFlareHaloIntensity };
        for ( int i = 0; i < stdRenderBabylon_kNumFlareGhosts; ++i )
        {
            const StdRenderBabylonFlareGhost& ghost = stdRenderBabylon_aFlareGhosts[i];
            const size_t ghostAt = 4u + (size_t)i * 4u;
            aUniforms[ghostAt + 0u] = ghost.t;
            aUniforms[ghostAt + 1u] = ghost.radius;
            aUniforms[ghostAt + 2u] = ghost.intensity;
            aUniforms[ghostAt + 3u] = 0.0f;
            const size_t tintAt = 4u + (size_t)stdRenderBabylon_kNumFlareGhosts * 4u
                + (size_t)i * 4u;
            aUniforms[tintAt + 0u] = ghost.aTint[0];
            aUniforms[tintAt + 1u] = ghost.aTint[1];
            aUniforms[tintAt + 2u] = ghost.aTint[2];
            aUniforms[tintAt + 3u] = 0.0f;
        }

        const render::SamplerHandle nearest = ctx.resources.nearestClamp();
        const StdRenderBabylonPassInput aInputs[] = { { ctx.input, nearest }, { pLight->centroid, nearest },
            { pLight->strength, nearest } };
        return stdRenderBabylon_RecordFullscreenPass(ctx.list, m_pipeline, aInputs, ctx.output, aUniforms);
    }

    void stdRenderBabylon_LogLensFlare(uint32_t width, uint32_t height)
    {
        STDLOG_STATUS("stdRenderBabylon: lens flare on, gain %g, %d ghosts, target %ux%u.\n",
            (double)stdRenderBabylon_kFlareGain, stdRenderBabylon_kNumFlareGhosts, width, height);
    }
}

#ifdef J3D_TEST
bool stdRenderBabylonInternal::stdRenderBabylon_RanLensFlareForTest()
{
    // The status line is due again whenever the option is set, and logged by the first frame that runs.
    return stdRenderBabylon_state.bFlareLogged
        && stdRenderBabylon_RanInOutputScene(stdRenderBabylon_state.pOutput->lensFlare)
        && stdRenderBabylon_state.pOutput->skyLight.light();
}

bool stdRenderBabylon_GetLensFlareStateForTest(float* pU, float* pV, float* pStrength)
{
    if ( pU ) { *pU = 0.0f; }
    if ( pV ) { *pV = 0.0f; }
    if ( pStrength ) { *pStrength = 0.0f; }

    if ( !stdRenderBabylon_RanLensFlareForTest()
        || !stdRenderBabylon_GetLightShaftCentroidForTest(pU, pV, nullptr) )
    {
        return false;
    }

    const StdRenderBabylonSkyLight& skyLight = stdRenderBabylon_state.pOutput->skyLight;
    const std::vector<std::byte> strength = stdRenderBabylon_state.pDevice->readTexture(skyLight.light()->strength, 0);
    if ( strength.empty() )
    {
        return false;
    }

    if ( pStrength )
    {
        *pStrength = stdRenderBabylon_ReadSkyLightTexel(strength, skyLight.format(), 0);
    }
    return true;
}

// Reads the smoothed lens-flare visibility from the green channel of the 1 x 1 strength target.
bool stdRenderBabylon_GetLensFlareVisibilityForTest(float* pVisibility)
{
    if ( pVisibility )
    {
        *pVisibility = 0.0f;
    }

    if ( !stdRenderBabylon_RanLensFlareForTest() )
    {
        return false;
    }

    const StdRenderBabylonSkyLight& skyLight = stdRenderBabylon_state.pOutput->skyLight;
    const std::vector<std::byte> strength = stdRenderBabylon_state.pDevice->readTexture(skyLight.light()->strength, 0);
    if ( strength.empty() )
    {
        return false;
    }

    if ( pVisibility )
    {
        *pVisibility = stdRenderBabylon_ReadSkyLightTexel(strength, skyLight.format(), 0, 1u);
    }
    return true;
}
#endif

bool stdRenderBabylon_SetLensFlare(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetLensFlare: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bLensFlare        = bEnabled;
    stdRenderBabylon_state.bFlareSetupFailed = false;
    stdRenderBabylon_state.bFlareLogged      = false;
    return true;
}

bool stdRenderBabylon_GetLensFlare()
{
    return stdRenderBabylon_state.bLensFlare;
}
