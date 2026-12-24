// The light of the visible sky for the light shafts and the lens flare of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonSkyLight.h"

#include <babylon/postfx/Effect.h>
#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <algorithm>
#include <cmath>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonFullscreenPass.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    constexpr float stdRenderBabylon_kSkyLumaThreshold = 0.4f;
    constexpr float stdRenderBabylon_kSkyLumaKnee      = 0.2f;
    constexpr float stdRenderBabylon_kSkyMinCoverage   = 0.0002f;
    constexpr float stdRenderBabylon_kSkyFullCoverage  = 0.002f;
    constexpr float stdRenderBabylon_kSkyFadeTime      = 0.3f; // seconds to reach a new strength

    // The strength pass also measures the visibility at the light, for the lens flare, from the mask's
    // alpha (sky coverage regardless of brightness): the centre tap with weight 4 and 12 fixed ring taps
    // within this radius (a fraction of the screen height). It is smoothed over the same fade time.
    constexpr float stdRenderBabylon_kSkyVisibilityRadius       = 0.03f;
    constexpr float stdRenderBabylon_kSkyVisibilityMinCoverage  = 0.05f;
    constexpr float stdRenderBabylon_kSkyVisibilityFullCoverage = 0.25f;

    constexpr render::TextureUsage stdRenderBabylon_kSkyLightUsage =
        render::TextureUsage::ColorTarget | render::TextureUsage::Sampled;

    // One dimension of the next smaller level, halved and at least one texel.
    uint32_t stdRenderBabylon_SkyLightHalf(uint32_t size)
    {
        return std::max(1u, (size + 1u) / 2u);
    }

    render::TextureHandle stdRenderBabylon_AcquireSkyLightTarget(postfx::TargetPool& targets, uint32_t width,
        uint32_t height, render::TextureFormat format)
    {
        const render::TextureHandle target = targets.acquire(width, height, format);
        if ( target.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the %ux%u sky-light target.\n", width, height);
        }
        return target;
    }
}

namespace stdRenderBabylonInternal
{
    StdRenderBabylonSkyLight::StdRenderBabylonSkyLight(render::Device& device, render::TextureFormat sceneFormat)
        : m_device(device)
        , m_format(device.supportsFormat(render::TextureFormat::Rgba16F, stdRenderBabylon_kSkyLightUsage)
            ? render::TextureFormat::Rgba16F
            : sceneFormat)
    {
    }

    StdRenderBabylonSkyLight::~StdRenderBabylonSkyLight()
    {
        m_device.destroyPipeline(m_maskPipeline);
        m_device.destroyPipeline(m_reducePipeline);
        m_device.destroyPipeline(m_strengthPipeline);
        for ( const render::TextureHandle target : m_aStrengthTargets )
        {
            m_device.destroyTexture(target);
        }
    }

    void StdRenderBabylonSkyLight::startFrame()
    {
        m_bRecorded = false;
        m_light.reset();
    }

    const StdRenderBabylonSkyLight::Light* StdRenderBabylonSkyLight::record(postfx::PassContext& ctx)
    {
        if ( !m_bRecorded )
        {
            m_bRecorded = true;
            m_light     = recordPasses(ctx);
        }
        return light();
    }

    const StdRenderBabylonSkyLight::Light* StdRenderBabylonSkyLight::light() const
    {
        return m_light ? &*m_light : nullptr;
    }

    void StdRenderBabylonSkyLight::restart()
    {
        m_historyWidth  = 0;
        m_historyHeight = 0;
        m_light.reset();
    }

    render::TextureFormat StdRenderBabylonSkyLight::format() const
    {
        return m_format;
    }

    bool StdRenderBabylonSkyLight::ensurePipelines()
    {
        if ( m_maskPipeline.isNull() )
        {
            m_maskPipeline = stdRenderBabylon_CreateFullscreenPipeline(m_device,
                stdBabylon::shaders::lightshaftMaskFrag(), m_format);
        }
        if ( m_reducePipeline.isNull() )
        {
            m_reducePipeline = stdRenderBabylon_CreateFullscreenPipeline(m_device,
                stdBabylon::shaders::lightshaftReduceFrag(), m_format);
        }
        if ( m_strengthPipeline.isNull() )
        {
            m_strengthPipeline = stdRenderBabylon_CreateFullscreenPipeline(m_device,
                stdBabylon::shaders::lightshaftStrengthFrag(), m_format);
        }

        if ( m_maskPipeline.isNull() || m_reducePipeline.isNull() || m_strengthPipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the sky-light passes.\n");
            return false;
        }

        return true;
    }

    bool StdRenderBabylonSkyLight::ensureStrengthTargets()
    {
        for ( render::TextureHandle& target : m_aStrengthTargets )
        {
            if ( target.isNull() )
            {
                target = m_device.createTexture(render::TextureDesc{ 1, 1, 1, m_format,
                    stdRenderBabylon_kSkyLightUsage });
            }
            if ( target.isNull() )
            {
                STDLOG_ERROR("stdRenderBabylon: could not create the sky-light strength targets.\n");
                return false;
            }
        }

        return true;
    }

    std::optional<StdRenderBabylonSkyLight::Light> StdRenderBabylonSkyLight::recordPasses(
        postfx::PassContext& ctx)
    {
        if ( !ensurePipelines() || !ensureStrengthTargets() )
        {
            return std::nullopt;
        }

        const render::SamplerHandle linear  = ctx.resources.linearClamp();
        const render::SamplerHandle nearest = ctx.resources.nearestClamp();

        Light light;
        light.maskWidth  = stdRenderBabylon_SkyLightHalf(ctx.inputWidth);
        light.maskHeight = stdRenderBabylon_SkyLightHalf(ctx.inputHeight);
        light.mask       = stdRenderBabylon_AcquireSkyLightTarget(ctx.targets, light.maskWidth, light.maskHeight,
            m_format);
        if ( light.mask.isNull() )
        {
            return std::nullopt;
        }

        const StdRenderBabylonPassInput aScene[] = { { ctx.input, linear }, { ctx.frame.normals, nearest } };
        const float aMask[4] = { stdRenderBabylon_kSurfaceTags.sky, stdRenderBabylon_kSkyLumaThreshold,
            stdRenderBabylon_kSkyLumaKnee, 0.0f };
        if ( !stdRenderBabylon_RecordFullscreenPass(ctx.list, m_maskPipeline, aScene, light.mask, aMask) )
        {
            return std::nullopt;
        }

        // Down to 1 x 1, which holds the mean of the whole mask.
        light.centroid  = light.mask;
        uint32_t width  = light.maskWidth;
        uint32_t height = light.maskHeight;
        while ( width > 1u || height > 1u )
        {
            const StdRenderBabylonPassInput aLarger[] = { { light.centroid, linear } };
            const float aReduce[4] = { 1.0f / (float)width, 1.0f / (float)height, 0.0f, 0.0f };
            width  = stdRenderBabylon_SkyLightHalf(width);
            height = stdRenderBabylon_SkyLightHalf(height);
            const render::TextureHandle smaller = stdRenderBabylon_AcquireSkyLightTarget(ctx.targets, width,
                height, m_format);
            if ( smaller.isNull()
                || !stdRenderBabylon_RecordFullscreenPass(ctx.list, m_reducePipeline, aLarger, smaller, aReduce) )
            {
                return std::nullopt;
            }
            light.centroid = smaller;
            ++light.numReduceLevels;
        }

        // A blend of 1 also keeps the shader from using the previous target, which holds nothing yet.
        const bool bHistory = m_historyWidth == ctx.inputWidth && m_historyHeight == ctx.inputHeight;
        const float blend   = bHistory && ctx.frame.deltaSeconds > 0.0f
            ? 1.0f - std::exp(-ctx.frame.deltaSeconds / stdRenderBabylon_kSkyFadeTime)
            : 1.0f;
        const int nextIndex = 1 - m_strengthIndex;
        const StdRenderBabylonPassInput aStrengthInputs[] = { { light.centroid, nearest },
            { m_aStrengthTargets[m_strengthIndex], nearest }, { light.mask, linear } };
        const float aStrength[8] = { blend, stdRenderBabylon_kSkyMinCoverage, stdRenderBabylon_kSkyFullCoverage,
            0.0f, stdRenderBabylon_kSkyVisibilityRadius, (float)ctx.inputWidth / (float)ctx.inputHeight,
            stdRenderBabylon_kSkyVisibilityMinCoverage, stdRenderBabylon_kSkyVisibilityFullCoverage };
        light.strength = m_aStrengthTargets[nextIndex];
        if ( !stdRenderBabylon_RecordFullscreenPass(ctx.list, m_strengthPipeline, aStrengthInputs, light.strength,
            aStrength) )
        {
            return std::nullopt;
        }

        m_strengthIndex = nextIndex;
        m_historyWidth  = ctx.inputWidth;
        m_historyHeight = ctx.inputHeight;
        return light;
    }
}

#ifdef J3D_TEST
namespace stdRenderBabylonInternal
{
    float stdRenderBabylon_ReadSkyLightTexel(const std::vector<std::byte>& texels,
        render::TextureFormat format, size_t index, size_t channel)
    {
        const size_t texelBytes = format == render::TextureFormat::Rgba16F ? 8u : 4u;
        if ( texels.size() < (index + 1u) * texelBytes )
        {
            return 0.0f;
        }

        const uint8_t* pBytes = reinterpret_cast<const uint8_t*>(texels.data());
        if ( format == render::TextureFormat::Rgba16F )
        {
            const uint16_t half = (uint16_t)(pBytes[index * 8u + channel * 2u]
                | ((uint16_t)pBytes[index * 8u + channel * 2u + 1u] << 8));
            return stdRenderBabylon_HalfToFloat(half);
        }
        return (float)pBytes[index * 4u + channel] / 255.0f;
    }
}

bool stdRenderBabylon_GetLightShaftCentroidForTest(float* pU, float* pV, float* pWeight)
{
    if ( pU ) { *pU = 0.0f; }
    if ( pV ) { *pV = 0.0f; }
    if ( pWeight ) { *pWeight = 0.0f; }

    if ( !stdRenderBabylon_RanLightShaftsForTest() && !stdRenderBabylon_RanLensFlareForTest() )
    {
        return false;
    }

    const StdRenderBabylonSkyLight& skyLight = stdRenderBabylon_state.pOutput->skyLight;
    const std::vector<std::byte> texel = stdRenderBabylon_state.pDevice->readTexture(skyLight.light()->centroid, 0);
    if ( texel.empty() )
    {
        return false;
    }

    const float weight = stdRenderBabylon_ReadSkyLightTexel(texel, skyLight.format(), 0);
    if ( pWeight ) { *pWeight = weight; }
    if ( weight > 1.0e-6f )
    {
        if ( pU ) { *pU = stdRenderBabylon_ReadSkyLightTexel(texel, skyLight.format(), 0, 1u) / weight; }
        if ( pV ) { *pV = stdRenderBabylon_ReadSkyLightTexel(texel, skyLight.format(), 0, 2u) / weight; }
    }
    return true;
}
#endif
