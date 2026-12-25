// The lens flare as a postfx effect of the Babylon render adapter.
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
    // Adds tinted ghosts along the line from the sky light's centroid through the screen centre, and a soft
    // halo around it, to the input. The sky light's strength scales both, and its visibility fades them out
    // when the centroid lies on solid geometry between sky openings. Without visible sky, or with the
    // centroid off screen, the shader adds nothing.
    class StdRenderBabylonLensFlareEffect final : public babylon::postfx::Effect
    {
    public:
        // Borrows skyLight, which must outlive it. sceneFormat is the color format of every scene it runs on.
        StdRenderBabylonLensFlareEffect(StdRenderBabylonSkyLight& skyLight,
            babylon::render::TextureFormat sceneFormat);

        // Off at first. Its owner sets it off after a failure, which would log every frame.
        void setEnabled(bool bEnabled);

        // Makes its pipeline, not the sky light's, unless it is there, so a caller can find out before it
        // records. False, logging why, when the device refuses it; the next call tries again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        std::string_view name() const override; // "lens flare"
        babylon::postfx::Stage stage() const override;
        babylon::postfx::Needs needs() const override; // the normals, for the sky tag
        bool active() const override; // while it is enabled
        void releaseResources() override;

    private:
        // False without the sky light or the pipeline of prepare().
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        StdRenderBabylonSkyLight& m_skyLight;
        const babylon::render::TextureFormat m_sceneFormat;
        bool m_bEnabled = false;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what the pipeline belongs to
        babylon::render::PipelineHandle m_pipeline;
    };

    // The status line that shows in a log that the flare runs, and at what size for a width x height scene.
    void stdRenderBabylon_LogLensFlare(uint32_t width, uint32_t height);

#ifdef J3D_TEST
    // Whether the last present ran the flare, with the option not set and the back buffer not freed since.
    bool stdRenderBabylon_RanLensFlareForTest();
#endif
}
