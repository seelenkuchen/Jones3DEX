// The light shafts as a postfx effect of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Effect.h>

#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstdint>
#include <string_view>

#include "stdRenderBabylonSkyLight.h"

namespace stdRenderBabylonInternal
{
    // Adds shafts of light that fan out from the bright sky: a radial blur of the sky light's mask toward
    // its centroid at half the scene size, scaled by its strength, and a composite that adds the result
    // times the shafts' own strength to the input. Sky pixels get little of it, so the clouds stay crisp.
    class StdRenderBabylonLightShaftsEffect final : public babylon::postfx::Effect
    {
    public:
        // Borrows skyLight, which must outlive it. sceneFormat is the color format of every scene it runs on.
        StdRenderBabylonLightShaftsEffect(StdRenderBabylonSkyLight& skyLight,
            babylon::render::TextureFormat sceneFormat);

        // 0 at first, which is off. Its owner sets 0 after a failure, which would log every frame.
        void setStrength(float strength);

        // Makes its two pipelines, not the sky light's, unless they are there, so a caller can find out
        // before it records. False, logging why, when the device refuses one; the next call tries the
        // missing ones again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        // The blurred shafts of the last frame it recorded, in the sky light's format and mask size: a
        // scratch target that holds them until the pool's frame ends. For tests.
        babylon::render::TextureHandle blurTarget() const;

        std::string_view name() const override; // "light shafts"
        babylon::postfx::Stage stage() const override;
        babylon::postfx::Needs needs() const override; // the normals, for the sky tag
        bool active() const override; // while the strength is above 0
        void releaseResources() override;

    private:
        // False without the sky light, the pipelines of prepare() or the blur's target.
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        StdRenderBabylonSkyLight& m_skyLight;
        const babylon::render::TextureFormat m_sceneFormat;
        float m_strength = 0.0f;
        babylon::render::TextureHandle m_blurTarget;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what the pipelines belong to
        babylon::render::PipelineHandle m_blurPipeline;
        babylon::render::PipelineHandle m_compositePipeline;
    };

    // The status line that shows in a log that the shafts run, and at what sizes for a width x height scene.
    void stdRenderBabylon_LogLightShafts(int level, float strength, const StdRenderBabylonSkyLight::Light& light,
        uint32_t width, uint32_t height);

#ifdef J3D_TEST
    // Whether the last present ran the shafts, with the option not set and the back buffer not freed since.
    bool stdRenderBabylon_RanLightShaftsForTest();
#endif
}
