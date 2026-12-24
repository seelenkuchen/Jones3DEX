// The full-screen passes of the Babylon render adapter's Hdr effects.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonFullscreenPass.h"

#include <babylon/render/Device.h>
#include <babylon/shaders/stdBabylonShaders.h>

#include <cstddef>
#include <cstdint>

namespace render = babylon::render;

namespace stdRenderBabylonInternal
{
    render::PipelineHandle stdRenderBabylon_CreateFullscreenPipeline(render::Device& device,
        const render::ShaderDesc& fragmentShader, render::TextureFormat format, const render::BlendState& blend)
    {
        render::PipelineDesc desc;
        desc.vertexShader   = stdBabylon::shaders::presentVert();
        desc.fragmentShader = fragmentShader;
        desc.primitive      = render::PrimitiveType::TriangleList;
        desc.colorTargets   = { render::ColorTargetDesc{ format, blend } };
        return device.createPipeline(desc);
    }

    bool stdRenderBabylon_RecordFullscreenPass(render::CommandList& list, render::PipelineHandle pipeline,
        std::span<const StdRenderBabylonPassInput> aInputs, render::TextureHandle output,
        std::span<const float> aParams, render::LoadOp load)
    {
        render::PassDesc pass;
        pass.colorTargets.push_back(render::ColorAttachment{ output, 0, load,
            render::StoreOp::Store, {} });
        if ( !list.beginPass(pass) )
        {
            return false;
        }

        list.setPipeline(pipeline);
        for ( size_t slot = 0; slot < aInputs.size(); ++slot )
        {
            list.bindTexture(render::ShaderStage::Fragment, (uint32_t)slot, aInputs[slot].texture,
                aInputs[slot].sampler);
        }
        list.pushUniforms(render::ShaderStage::Fragment, 0, std::as_bytes(aParams));
        list.draw(3);
        return list.endPass();
    }
}
