// The SMAA 1x anti-aliasing as a postfx effect of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Effect.h>

#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Texture.h>

#include <string_view>
#include <utility>
#include <vector>

namespace babylon::render
{
    class Device;
}

namespace stdRenderBabylonInternal
{
    // Smooths the edges of the tone-mapped image in three Ldr passes: luma edges, blending weights
    // with SMAA's area and search textures, then neighbourhood blending into the output. The edges
    // and weights are scratch targets of the context's pool. It depends on the pass context only.
    class StdRenderBabylonSmaaEffect final : public babylon::postfx::Effect
    {
    public:
        // Off at first. Its owner keeps it off after a failed prepare(), which would log every frame.
        void setEnabled(bool bEnabled);

        // Makes the precomputed textures and the edge and weight pipelines, all that doesn't depend
        // on the output, unless they are there, so a caller can find out before it records. False,
        // logging why, when the device refuses one; the next call tries the missing ones again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        std::string_view name() const override; // "SMAA"
        babylon::postfx::Stage stage() const override;
        bool active() const override; // while enabled
        void releaseResources() override;

    private:
        // False without the resources of prepare(), a scratch target or the blending pipeline.
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        // The blending pipeline for format, made on first use; null when the device refuses it.
        babylon::render::PipelineHandle ensureBlendPipeline(babylon::render::TextureFormat format);

        bool m_bEnabled = false;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what everything belongs to
        babylon::render::TextureHandle m_areaTexture;
        babylon::render::TextureHandle m_searchTexture;
        babylon::render::PipelineHandle m_edgePipeline;
        babylon::render::PipelineHandle m_weightsPipeline;
        std::vector<std::pair<babylon::render::TextureFormat, babylon::render::PipelineHandle>>
            m_aBlendPipelines; // one per output format
    };
}
