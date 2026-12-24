// The tone map with color grading as a postfx effect of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Effect.h>

#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace babylon::render
{
    class Device;
}

namespace stdRenderBabylonInternal
{
    // What the tone map does with the scene. exposure, oper, brightness and colorGrading mean what
    // they do in StdRenderBabylonToneMap.
    struct StdRenderBabylonToneMapSettings
    {
        float exposure        = 1.0f;
        uint32_t oper         = 0;
        float brightness      = 1.0f;
        uint32_t colorGrading = 0;

        // The 1024 x 32 grading strip made for colorGrading, borrowed from the caller. Required at
        // every preset but in the legacy presentation: the shader always declares the slot.
        babylon::render::TextureHandle gradingLut;

        // Sample the scene linearly (a render scale other than 1) instead of texel by texel.
        bool bLinearScene = false;

        // Copy the scene without a tone map or grading: the pre-M9.3 presentation, for tests.
        bool bLegacyPresentation = false;
    };

    // The Resolve stage: maps the HDR scene to the LDR image at the output size in one pass, with
    // exposure, operator, brightness gamma and the color-grading lookup. It depends on its settings
    // and the pass context only; set the settings before recording.
    class StdRenderBabylonToneMapEffect final : public babylon::postfx::Effect
    {
    public:
        void setSettings(const StdRenderBabylonToneMapSettings& settings);

        // Makes the pipeline that writes format with the current settings, unless there is one, so a
        // caller can find out before it records. False when the device refuses it; the next call
        // tries again.
        [[nodiscard]] bool prepare(babylon::render::Device& device, babylon::render::TextureFormat format);

        std::string_view name() const override; // "tone map"
        babylon::postfx::Stage stage() const override;
        bool active() const override; // always: the scene has to reach the output
        void releaseResources() override;

    private:
        struct Pipeline
        {
            babylon::render::TextureFormat format;
            bool bLegacyPresentation;
            babylon::render::PipelineHandle handle;
        };

        // False without a pipeline for ctx.outputFormat or, but in the legacy presentation, without a
        // grading strip.
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        // The pipeline for format and the current presentation; null when prepare() has made none.
        babylon::render::PipelineHandle findPipeline(babylon::render::TextureFormat format) const;

        StdRenderBabylonToneMapSettings m_settings;
        babylon::render::Device* m_pDevice = nullptr; // the one the pipelines belong to
        std::vector<Pipeline> m_aPipelines;           // one per output format
    };
}
