// The depth of field as a postfx effect of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Effect.h>

#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <string_view>

namespace babylon::render
{
    class Device;
}

namespace stdRenderBabylonInternal
{
    // What the depth of field does in one frame. Distances are in view-space units.
    struct StdRenderBabylonDepthOfFieldSettings
    {
        bool bEnabled  = false;
        bool bCutscene = false; // blurs on both sides of the focus; else only what is far behind it
        bool bSharpSky = false; // leaves the pixels at the sky's depth as they are, but for a soft edge to blurred geometry
        float strength = 1.0f;  // scales the blur's radius
        float focus    = 0.0f;
        float nearPlane = 0.1f; // what turns the depth into distance; they come with the focus
        float farPlane  = 1000.0f;
    };

    // Blurs what is out of focus: a gather at half the scene size, weighted by the circle of confusion of
    // each sample, and a composite that blends it over the input by the same weight. The half-size blur is a
    // scratch target of the context's pool. It keeps nothing from frame to frame; the focus is smoothed
    // where it arrives (stdRenderBabylon_SetFocus).
    class StdRenderBabylonDepthOfFieldEffect final : public babylon::postfx::Effect
    {
    public:
        // sceneFormat is the color format of every scene it runs on; the pipelines and the blur have it.
        explicit StdRenderBabylonDepthOfFieldEffect(babylon::render::TextureFormat sceneFormat);

        // Off at first. Its owner sets it off for a frame whose camera has its option off and after a
        // failure, which would log every frame.
        void setSettings(const StdRenderBabylonDepthOfFieldSettings& settings);

        // Makes the two pipelines unless they are there, so a caller can find out before it records. False,
        // logging why, when the device refuses one; the next call tries the missing ones again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        std::string_view name() const override; // "depth of field"
        babylon::postfx::Stage stage() const override;
        babylon::postfx::Needs needs() const override; // the depth
        bool active() const override; // while it is enabled
        void releaseResources() override;

    private:
        // False without the pipelines of prepare() or the blur's target.
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        const babylon::render::TextureFormat m_sceneFormat;
        StdRenderBabylonDepthOfFieldSettings m_settings;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what the pipelines belong to
        babylon::render::PipelineHandle m_gatherPipeline;
        babylon::render::PipelineHandle m_compositePipeline;
    };

    // The status line that shows in a log that the depth of field runs, and how it does.
    void stdRenderBabylon_LogDepthOfField(bool bCutscene, float strength, float focus);
}
