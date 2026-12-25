// The full-screen passes of the Babylon render adapter's Hdr effects.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/render/CommandList.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Texture.h>

#include <span>

namespace babylon::render
{
    class Device;
}

namespace stdRenderBabylonInternal
{
    // The pipeline of a pass that draws fragmentShader over a whole target of format; null when the
    // device refuses it. The caller destroys it.
    babylon::render::PipelineHandle stdRenderBabylon_CreateFullscreenPipeline(babylon::render::Device& device,
        const babylon::render::ShaderDesc& fragmentShader, babylon::render::TextureFormat format,
        const babylon::render::BlendState& blend = {});

    // What a pass reads in one fragment texture slot.
    struct StdRenderBabylonPassInput
    {
        babylon::render::TextureHandle texture;
        babylon::render::SamplerHandle sampler;
    };

    // Records a pass that samples aInputs from fragment slot 0 on, reads aParams as uniform block 0 and
    // writes output. Unlike postfx::Resources::recordFullscreenPass each input has its own sampler, and
    // the target may be loaded. False when the pass can't be started or ended.
    bool stdRenderBabylon_RecordFullscreenPass(babylon::render::CommandList& list,
        babylon::render::PipelineHandle pipeline, std::span<const StdRenderBabylonPassInput> aInputs,
        babylon::render::TextureHandle output, std::span<const float> aParams,
        babylon::render::LoadOp load = babylon::render::LoadOp::DontCare);

    // The same for a shader with several uniform blocks: it reads aBlocks as blocks 0 on.
    bool stdRenderBabylon_RecordFullscreenPass(babylon::render::CommandList& list,
        babylon::render::PipelineHandle pipeline, std::span<const StdRenderBabylonPassInput> aInputs,
        babylon::render::TextureHandle output, std::span<const std::span<const float>> aBlocks,
        babylon::render::LoadOp load = babylon::render::LoadOp::DontCare);
}
