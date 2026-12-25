// The bloom as a postfx effect of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Effect.h>

#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstdint>
#include <string_view>

namespace babylon::render
{
    class Device;
}

namespace stdRenderBabylonInternal
{
    // Adds a glow around the bright parts of the scene, before the tone map: a soft-knee prefilter at
    // half the scene size, a downsample chain to 1/32, additive upsamples back to 1/2, and a composite
    // that adds the result times the strength to the input. The five levels are scratch targets of the
    // context's pool.
    class StdRenderBabylonBloomEffect final : public babylon::postfx::Effect
    {
    public:
        // sceneFormat is the color format of every scene it runs on; the pipelines and levels have it.
        explicit StdRenderBabylonBloomEffect(babylon::render::TextureFormat sceneFormat);

        // 0 at first, which is off. Its owner sets 0 after a failure, which would log every frame.
        void setStrength(float strength);

        // Makes the four pipelines unless they are there, so a caller can find out before it records.
        // False, logging why, when the device refuses one; the next call tries the missing ones again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        std::string_view name() const override; // "bloom"
        babylon::postfx::Stage stage() const override;
        bool active() const override; // while the strength is above 0
        void releaseResources() override;

    private:
        // False without the pipelines of prepare() or one of the levels.
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        const babylon::render::TextureFormat m_sceneFormat;
        float m_strength = 0.0f;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what the pipelines belong to
        babylon::render::PipelineHandle m_prefilterPipeline;
        babylon::render::PipelineHandle m_downsamplePipeline;
        babylon::render::PipelineHandle m_upsamplePipeline;
        babylon::render::PipelineHandle m_compositePipeline;
    };

    // The status line that shows in a log that bloom runs, and at what sizes for a width x height scene.
    void stdRenderBabylon_LogBloom(float strength, uint32_t width, uint32_t height);
}
