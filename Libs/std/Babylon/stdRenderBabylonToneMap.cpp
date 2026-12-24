// The tone map with color grading as a postfx effect of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonToneMap.h"

#include <babylon/postfx/Resources.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Pipeline.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <cstddef>
#include <span>

namespace render = babylon::render;
namespace postfx = babylon::postfx;

namespace stdRenderBabylonInternal
{
    void StdRenderBabylonToneMapEffect::setSettings(const StdRenderBabylonToneMapSettings& settings)
    {
        m_settings = settings;
    }

    bool StdRenderBabylonToneMapEffect::prepare(render::Device& device, render::TextureFormat format)
    {
        if ( !findPipeline(format).isNull() )
        {
            return true;
        }

        render::PipelineDesc desc;
        desc.vertexShader   = stdBabylon::shaders::presentVert();
        desc.fragmentShader = m_settings.bLegacyPresentation ? stdBabylon::shaders::presentFrag()
                                                             : stdBabylon::shaders::tonemapFrag();
        desc.primitive      = render::PrimitiveType::TriangleList;
        desc.colorTargets   = { render::ColorTargetDesc{ format, {} } };

        const render::PipelineHandle pipeline = device.createPipeline(desc);
        if ( pipeline.isNull() )
        {
            return false;
        }

        m_pDevice = &device;
        m_aPipelines.push_back(Pipeline{ format, m_settings.bLegacyPresentation, pipeline });
        return true;
    }

    std::string_view StdRenderBabylonToneMapEffect::name() const
    {
        return "tone map";
    }

    postfx::Stage StdRenderBabylonToneMapEffect::stage() const
    {
        return postfx::Stage::Resolve;
    }

    bool StdRenderBabylonToneMapEffect::active() const
    {
        return true;
    }

    void StdRenderBabylonToneMapEffect::releaseResources()
    {
        for ( const Pipeline& pipeline : m_aPipelines )
        {
            m_pDevice->destroyPipeline(pipeline.handle);
        }
        m_aPipelines.clear();
        m_pDevice = nullptr;
    }

    bool StdRenderBabylonToneMapEffect::doRecord(postfx::PassContext& ctx)
    {
        const bool bToneMap = !m_settings.bLegacyPresentation;
        if ( (bToneMap && m_settings.gradingLut.isNull())
            || !prepare(ctx.resources.device(), ctx.outputFormat) )
        {
            return false;
        }

        render::PassDesc pass;
        pass.colorTargets.push_back(render::ColorAttachment{ ctx.output, 0,
            render::LoadOp::DontCare, render::StoreOp::Store, {} });
        if ( !ctx.list.beginPass(pass) )
        {
            return false;
        }

        ctx.list.setPipeline(findPipeline(ctx.outputFormat));
        ctx.list.bindTexture(render::ShaderStage::Fragment, 0, ctx.input,
            m_settings.bLinearScene ? ctx.resources.linearClamp() : ctx.resources.nearestClamp());
        if ( bToneMap )
        {
            const float aParams[4] = { m_settings.exposure, (float)m_settings.oper,
                m_settings.brightness, (float)m_settings.colorGrading };
            ctx.list.pushUniforms(render::ShaderStage::Fragment, 0,
                std::as_bytes(std::span<const float>(aParams)));
            // The grading lookup is a linear-sampled strip; preset 0 skips it in the shader.
            ctx.list.bindTexture(render::ShaderStage::Fragment, 1, m_settings.gradingLut,
                ctx.resources.linearClamp());
        }
        ctx.list.draw(3);
        return ctx.list.endPass();
    }

    render::PipelineHandle StdRenderBabylonToneMapEffect::findPipeline(render::TextureFormat format) const
    {
        for ( const Pipeline& pipeline : m_aPipelines )
        {
            if ( pipeline.format == format
                && pipeline.bLegacyPresentation == m_settings.bLegacyPresentation )
            {
                return pipeline.handle;
            }
        }
        return {};
    }
}
