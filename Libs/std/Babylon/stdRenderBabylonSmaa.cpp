// The anti-aliasing (SMAA 1x) of the Babylon render adapter: its effect and its option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonSmaa.h"

#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Texture.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"
#include "SmaaTextures.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    // Added: an Rgba8, linearly sampled texture from SMAA's RG8 or R8 precomputed data. Babylon has
    // no two- or one-channel format, so the extra channels are padded. Null on failure.
    render::TextureHandle stdRenderBabylon_CreateSmaaDataTexture(render::Device& device, uint32_t width,
        uint32_t height, const unsigned char* pSrc, uint32_t numChannels)
    {
        render::TextureDesc desc;
        desc.width     = width;
        desc.height    = height;
        desc.mipLevels = 1;
        desc.format    = render::TextureFormat::Rgba8;
        desc.usage     = render::TextureUsage::Sampled;

        const render::TextureHandle texture = device.createTexture(desc);
        if ( texture.isNull() )
        {
            return {};
        }

        std::vector<std::byte> data((size_t)width * height * 4u);
        for ( size_t i = 0; i < (size_t)width * height; ++i )
        {
            data[i * 4u + 0u] = (std::byte)pSrc[i * numChannels + 0u];
            data[i * 4u + 1u] = numChannels > 1u ? (std::byte)pSrc[i * numChannels + 1u]
                                                 : (std::byte)0;
            data[i * 4u + 2u] = (std::byte)0;
            data[i * 4u + 3u] = (std::byte)0xFF;
        }

        if ( !device.uploadTexture(texture, 0, std::span<const std::byte>(data)) )
        {
            device.destroyTexture(texture);
            return {};
        }

        return texture;
    }

    // Added: the pipeline of one of the stage's full-screen passes; null when the device refuses it.
    render::PipelineHandle stdRenderBabylon_CreateSmaaPipeline(render::Device& device,
        const render::ShaderDesc& fragmentShader, render::TextureFormat format)
    {
        render::PipelineDesc desc;
        desc.vertexShader   = stdBabylon::shaders::presentVert();
        desc.fragmentShader = fragmentShader;
        desc.primitive      = render::PrimitiveType::TriangleList;
        desc.colorTargets   = { render::ColorTargetDesc{ format, {} } };
        return device.createPipeline(desc);
    }
}

namespace stdRenderBabylonInternal
{
    bool StdRenderBabylonSmaaEffect::prepare(render::Device& device)
    {
        m_pDevice = &device;
        if ( m_areaTexture.isNull() )
        {
            m_areaTexture = stdRenderBabylon_CreateSmaaDataTexture(device, stdSmaaTextures::kAreaTexWidth,
                stdSmaaTextures::kAreaTexHeight, stdSmaaTextures::kAreaTexBytes, 2u);
            if ( m_areaTexture.isNull() )
            {
                STDLOG_ERROR("stdRenderBabylon: could not create SMAA's area texture.\n");
                return false;
            }
        }

        if ( m_searchTexture.isNull() )
        {
            m_searchTexture = stdRenderBabylon_CreateSmaaDataTexture(device,
                stdSmaaTextures::kSearchTexWidth, stdSmaaTextures::kSearchTexHeight,
                stdSmaaTextures::kSearchTexBytes, 1u);
            if ( m_searchTexture.isNull() )
            {
                STDLOG_ERROR("stdRenderBabylon: could not create SMAA's search texture.\n");
                return false;
            }
        }

        if ( m_edgePipeline.isNull() )
        {
            m_edgePipeline = stdRenderBabylon_CreateSmaaPipeline(device,
                stdBabylon::shaders::smaaEdgeFrag(), render::TextureFormat::Rgba8);
        }
        if ( m_weightsPipeline.isNull() )
        {
            m_weightsPipeline = stdRenderBabylon_CreateSmaaPipeline(device,
                stdBabylon::shaders::smaaWeightsFrag(), render::TextureFormat::Rgba8);
        }
        if ( m_edgePipeline.isNull() || m_weightsPipeline.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the anti-aliasing passes.\n");
            return false;
        }

        return true;
    }

    void StdRenderBabylonSmaaEffect::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
    }

    std::string_view StdRenderBabylonSmaaEffect::name() const
    {
        return "SMAA";
    }

    postfx::Stage StdRenderBabylonSmaaEffect::stage() const
    {
        return postfx::Stage::Ldr;
    }

    bool StdRenderBabylonSmaaEffect::active() const
    {
        return m_bEnabled;
    }

    void StdRenderBabylonSmaaEffect::releaseResources()
    {
        if ( !m_pDevice )
        {
            return;
        }

        m_pDevice->destroyTexture(m_areaTexture);
        m_pDevice->destroyTexture(m_searchTexture);
        m_pDevice->destroyPipeline(m_edgePipeline);
        m_pDevice->destroyPipeline(m_weightsPipeline);
        for ( const auto& entry : m_aBlendPipelines )
        {
            m_pDevice->destroyPipeline(entry.second);
        }
        m_areaTexture     = {};
        m_searchTexture   = {};
        m_edgePipeline    = {};
        m_weightsPipeline = {};
        m_aBlendPipelines.clear();
        m_pDevice = nullptr;
    }

    bool StdRenderBabylonSmaaEffect::doRecord(postfx::PassContext& ctx)
    {
        if ( !prepare(ctx.resources.device()) )
        {
            return false;
        }

        const render::PipelineHandle blendPipeline = ensureBlendPipeline(ctx.outputFormat);
        if ( blendPipeline.isNull() )
        {
            return false;
        }

        const uint32_t width  = ctx.outputWidth;
        const uint32_t height = ctx.outputHeight;
        const render::TextureHandle edges   = ctx.targets.acquire(width, height, render::TextureFormat::Rgba8);
        const render::TextureHandle weights = ctx.targets.acquire(width, height, render::TextureFormat::Rgba8);
        if ( edges.isNull() || weights.isNull() )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the %ux%u anti-aliasing targets.\n",
                width, height);
            return false;
        }

        const float aParams[4] = { 1.0f / (float)width, 1.0f / (float)height, (float)width, (float)height };
        const std::span<const std::byte> uniforms = std::as_bytes(std::span<const float>(aParams));
        const render::SamplerHandle sampler       = ctx.resources.linearClamp();

        // The edge shader discards the texels without an edge, so the target is cleared first.
        render::PassDesc pass;
        pass.colorTargets.push_back(render::ColorAttachment{ edges, 0,
            render::LoadOp::Clear, render::StoreOp::Store, {} });
        if ( !ctx.list.beginPass(pass) )
        {
            return false;
        }
        ctx.list.setPipeline(m_edgePipeline);
        ctx.list.bindTexture(render::ShaderStage::Fragment, 0, ctx.input, sampler);
        ctx.list.pushUniforms(render::ShaderStage::Fragment, 0, uniforms);
        ctx.list.draw(3);
        if ( !ctx.list.endPass() )
        {
            return false;
        }

        const render::TextureHandle aWeightInputs[3] = { edges, m_areaTexture, m_searchTexture };
        const render::TextureHandle aBlendInputs[2]  = { ctx.input, weights };
        return postfx::Resources::recordFullscreenPass(ctx.list, weights, m_weightsPipeline,
                   aWeightInputs, sampler, uniforms)
            && postfx::Resources::recordFullscreenPass(ctx.list, ctx.output, blendPipeline,
                   aBlendInputs, sampler, uniforms);
    }

    render::PipelineHandle StdRenderBabylonSmaaEffect::ensureBlendPipeline(render::TextureFormat format)
    {
        for ( const auto& entry : m_aBlendPipelines )
        {
            if ( entry.first == format )
            {
                return entry.second;
            }
        }

        const render::PipelineHandle pipeline = stdRenderBabylon_CreateSmaaPipeline(*m_pDevice,
            stdBabylon::shaders::smaaBlendFrag(), format);
        if ( !pipeline.isNull() )
        {
            m_aBlendPipelines.emplace_back(format, pipeline);
        }
        return pipeline;
    }
}

bool stdRenderBabylon_SetAntiAliasing(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetAntiAliasing: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bAntiAliasing    = bEnabled;
    stdRenderBabylon_state.bSmaaSetupFailed = false;
    return true;
}

bool stdRenderBabylon_GetAntiAliasing()
{
    return stdRenderBabylon_state.bAntiAliasing;
}
