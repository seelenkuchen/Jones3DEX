// The water ripples as a postfx effect of the Babylon render adapter.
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
    // Animates the water of the scene: on pixels whose normal carries the water tag it samples the input at
    // a small animated offset, a fraction of the input's height, and adds a faint highlight; every other pixel
    // is copied unchanged. A sample that takes in a pixel without the tag falls back to the unoffset one, so
    // geometry next to water never smears in. It keeps nothing from frame to frame; the phase follows the time
    // its owner sets.
    class StdRenderBabylonWaterRipplesEffect final : public babylon::postfx::Effect
    {
    public:
        // sceneFormat is the color format of every scene it runs on; the pipeline has it.
        explicit StdRenderBabylonWaterRipplesEffect(babylon::render::TextureFormat sceneFormat);

        // Off at first. Its owner sets it off after a failure, which would log every frame.
        void setEnabled(bool bEnabled);

        // The game time in seconds that the phase of the waves follows, for the next scenes.
        void setTime(float seconds);

        // Makes the pipeline unless it is there, so a caller can find out before it records. False, logging
        // why, when the device refuses it; the next call tries again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        std::string_view name() const override; // "water ripples"
        babylon::postfx::Stage stage() const override;
        babylon::postfx::Needs needs() const override; // the normals for the water tag, not the depth
        bool active() const override; // while it is enabled
        void releaseResources() override;

    private:
        // False without the pipeline of prepare().
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        const babylon::render::TextureFormat m_sceneFormat;
        bool m_bEnabled = false;
        float m_time    = 0.0f;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what the pipeline belongs to
        babylon::render::PipelineHandle m_pipeline;
    };

    // The status line that shows in a log that the water ripples run, for a width x height scene.
    void stdRenderBabylon_LogWaterRipples(uint32_t width, uint32_t height);
}
