// The contrast-adaptive sharpening (CAS) as a postfx effect of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Effect.h>

#include <babylon/render/Handle.h>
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
    // Sharpens the tone-mapped image, less where the contrast is already high. One Ldr pass. It
    // depends on its strength and the pass context only; set the strength before recording.
    class StdRenderBabylonSharpeningEffect final : public babylon::postfx::Effect
    {
    public:
        // 0 (off) to 1 (strongest); the caller keeps it in range.
        void setStrength(float strength);

        std::string_view name() const override; // "sharpening"
        babylon::postfx::Stage stage() const override;
        bool active() const override; // strength > 0
        void releaseResources() override;

    private:
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        float m_strength = 0.0f;
        // one pipeline per output format, made with the Resources' device on first use
        babylon::render::Device* m_pDevice = nullptr;
        std::vector<std::pair<babylon::render::TextureFormat, babylon::render::PipelineHandle>> m_aPipelines;
    };
}
