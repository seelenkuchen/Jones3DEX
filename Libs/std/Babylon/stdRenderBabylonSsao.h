// The screen-space ambient occlusion as a postfx effect of the Babylon render adapter.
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
    // Darkens creases of the scene: it reconstructs view-space positions and normals from the depth, gathers
    // a normal-oriented hemisphere kernel at half the scene size in a fixed 4 x 4 rotation pattern, blurs
    // that depth-aware and multiplies the input by it. Sky, water, the first-person overlay and pixels with
    // nothing drawn stay unchanged. The two half-size occlusion targets are scratch targets of the context's
    // pool; it keeps nothing from frame to frame.
    class StdRenderBabylonSsaoEffect final : public babylon::postfx::Effect
    {
    public:
        // sceneFormat is the color format of every scene it runs on; the composite's pipeline has it.
        explicit StdRenderBabylonSsaoEffect(babylon::render::TextureFormat sceneFormat);

        // An index into stdRenderBabylon_aSsaoLevels; 0 at first, which is off. Its owner sets 0 after a
        // failure, which would log every frame.
        void setLevel(int level);

        // Makes the three pipelines unless they are there, so a caller can find out before it records.
        // False, logging why, when the device refuses one; the next call tries the missing ones again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        std::string_view name() const override; // "ambient occlusion"
        babylon::postfx::Stage stage() const override;
        babylon::postfx::Needs needs() const override; // the depth, and the normals for the surface tags
        bool active() const override; // while the level is above 0
        void releaseResources() override;

    private:
        // False without the pipelines of prepare() or one of the occlusion targets. Reads the frame's projection.
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        const babylon::render::TextureFormat m_sceneFormat;
        // Of the occlusion targets: half floats where the device has them, else the scene's. Set by prepare().
        babylon::render::TextureFormat m_occlusionFormat;
        int m_level = 0;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what the pipelines belong to
        babylon::render::PipelineHandle m_occlusionPipeline;
        babylon::render::PipelineHandle m_blurPipeline;
        babylon::render::PipelineHandle m_compositePipeline;
    };

    // The status line that shows in a log that the ambient occlusion runs, and at what sizes for a width x
    // height scene.
    void stdRenderBabylon_LogSsao(int level, uint32_t width, uint32_t height);
}
