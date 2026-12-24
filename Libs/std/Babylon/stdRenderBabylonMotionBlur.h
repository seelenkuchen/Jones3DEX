// The camera motion blur as a postfx effect of the Babylon render adapter.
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
    // What the motion blur does in one frame. The cameras are view-to-world transforms in the shader's view
    // convention (x right, y up, z forward): three basis vectors, each with a component of the position in w.
    struct StdRenderBabylonMotionBlurSettings
    {
        int level = 0; // an index into stdRenderBabylon_aMotionBlurLevels; 0 is off
        float aCurrentCamera[12]  = {};
        float aPreviousCamera[12] = {}; // the last frame's
    };

    // Blurs the scene along the camera's motion since the last frame: it takes each pixel from the depth
    // back into the world and into the last frame's camera, and gathers the input along the way it moved on
    // the screen. It keeps nothing from frame to frame; whether a frame blurs, and from which camera, is
    // decided where the camera arrives (stdRenderBabylon_SetCameraTransform).
    class StdRenderBabylonMotionBlurEffect final : public babylon::postfx::Effect
    {
    public:
        // sceneFormat is the color format of every scene it runs on; the pipeline has it.
        explicit StdRenderBabylonMotionBlurEffect(babylon::render::TextureFormat sceneFormat);

        // Off at first. Its owner sets level 0 for a frame without motion and after a failure, which would
        // log every frame.
        void setSettings(const StdRenderBabylonMotionBlurSettings& settings);

        // Makes the pipeline unless it is there, so a caller can find out before it records. False, logging
        // why, when the device refuses it; the next call tries again.
        [[nodiscard]] bool prepare(babylon::render::Device& device);

        std::string_view name() const override; // "motion blur"
        babylon::postfx::Stage stage() const override;
        babylon::postfx::Needs needs() const override; // the depth, and the normals for the surface tags
        bool active() const override; // while the level is above 0
        void releaseResources() override;

    private:
        // False without the pipeline of prepare(). Reads the frame's projection.
        bool doRecord(babylon::postfx::PassContext& ctx) override;

        const babylon::render::TextureFormat m_sceneFormat;
        StdRenderBabylonMotionBlurSettings m_settings;
        babylon::render::Device* m_pDevice = nullptr; // set by prepare(): what the pipeline belongs to
        babylon::render::PipelineHandle m_pipeline;
    };

    // The status line that shows in a log that the motion blur runs, for a scene of that height.
    void stdRenderBabylon_LogMotionBlur(int level, uint32_t height);
}
