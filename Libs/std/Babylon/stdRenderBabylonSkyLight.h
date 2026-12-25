// The light of the visible sky, which the light shafts and the lens flare of the Babylon render adapter
// both start from.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace babylon::postfx
{
    struct PassContext;
}

namespace babylon::render
{
    class Device;
}

namespace stdRenderBabylonInternal
{
    // Finds out where the bright sky is in the scene and how much of it is in view, on the GPU without a
    // readback. The two effects borrow one object: the first one that runs records it, the other one
    // reuses what it found. It smooths its strength from frame to frame, so its owner says when a
    // presented frame starts, and it is never recorded for anything else.
    class StdRenderBabylonSkyLight
    {
    public:
        // The textures of one frame, for sampling. The mask and the centroid are scratch targets that hold
        // their contents until the pool's frame ends.
        struct Light
        {
            babylon::render::TextureHandle mask;     // half size: rgb brightness w, w * u, w * v; a 1 on sky
            babylon::render::TextureHandle centroid; // 1 x 1: the mean of the mask, so yz / x is the light's uv
            babylon::render::TextureHandle strength; // 1 x 1: r the strength, g the visibility at the light
            uint32_t maskWidth  = 0;
            uint32_t maskHeight = 0;
            size_t numReduceLevels = 0; // passes from the mask to the centroid
        };

        // sceneFormat is what it falls back to on a device without Rgba16F targets. Borrows the device.
        StdRenderBabylonSkyLight(babylon::render::Device& device, babylon::render::TextureFormat sceneFormat);
        ~StdRenderBabylonSkyLight(); // frees the pipelines and strength targets
        StdRenderBabylonSkyLight(const StdRenderBabylonSkyLight&) = delete;
        StdRenderBabylonSkyLight& operator=(const StdRenderBabylonSkyLight&) = delete;

        // The next record() is that of a new presented frame.
        void startFrame();

        // The sky light of this frame, recorded from ctx's input and normals (whose alpha has the sky tag)
        // by the first call of a frame. The strength follows the scene over about 0.3 s of ctx's game time;
        // without a previous frame of this size, or when no time passed, it takes the new value at once.
        // Null when a resource or pass failed, which is logged by the first call and not tried again in
        // this frame; the strength hasn't moved then. Valid until startFrame() or restart().
        const Light* record(babylon::postfx::PassContext& ctx);

        // What record() found in this frame; null without.
        const Light* light() const;

        // Forgets the strength of the previous frames, and the light.
        void restart();

        // Of all its textures.
        babylon::render::TextureFormat format() const;

    private:
        bool ensurePipelines();
        bool ensureStrengthTargets();
        std::optional<Light> recordPasses(babylon::postfx::PassContext& ctx);

        babylon::render::Device& m_device;
        const babylon::render::TextureFormat m_format;
        babylon::render::PipelineHandle m_maskPipeline;
        babylon::render::PipelineHandle m_reducePipeline;
        babylon::render::PipelineHandle m_strengthPipeline;

        // Written in turn, each pass reading the other one. The pool can't own them: it may hand a target
        // to someone else between two frames.
        babylon::render::TextureHandle m_aStrengthTargets[2];
        int m_strengthIndex      = 0; // the one written last
        uint32_t m_historyWidth  = 0; // the scene size it was written for; 0 when it holds nothing
        uint32_t m_historyHeight = 0;

        bool m_bRecorded = false; // in this frame, also when it failed
        std::optional<Light> m_light;
    };

#ifdef J3D_TEST
    // One channel of texel index of a texture read back in the sky light's format.
    float stdRenderBabylon_ReadSkyLightTexel(const std::vector<std::byte>& texels,
        babylon::render::TextureFormat format, size_t index, size_t channel = 0);
#endif
}
