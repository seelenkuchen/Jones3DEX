// The second half of a presented frame in the Babylon render adapter: one postfx chain with the tone
// map, SMAA, sharpening, the vignette and the film grain, for the window and for captures.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Chain.h>
#include <babylon/postfx/FilmGrainEffect.h>
#include <babylon/postfx/VignetteEffect.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstdint>

#include "stdRenderBabylonSharpening.h"
#include "stdRenderBabylonSmaa.h"
#include "stdRenderBabylonToneMap.h"

namespace babylon::render
{
    class CommandList;
    class Device;
}

namespace stdRenderBabylonInternal
{
    // The chain and the effects it borrows.
    struct StdRenderBabylonOutput
    {
        explicit StdRenderBabylonOutput(babylon::render::Device& device) : chain(device) {}

        StdRenderBabylonToneMapEffect toneMap;
        StdRenderBabylonSmaaEffect smaa;
        StdRenderBabylonSharpeningEffect sharpening;
        babylon::postfx::VignetteEffect vignette;
        babylon::postfx::FilmGrainEffect filmGrain;

        babylon::render::TextureHandle scene; // what the kept scene was recorded from; null without one
        babylon::postfx::Chain chain;         // last, so it lets go of the effects before they go
    };

    // Makes the chain with its effects and, on a device with a swapchain, the final pass's pipeline
    // for it. Nothing can be presented without, so when it fails, logging why, so does the open.
    // stdRenderBabylon_CloseOutput frees it all, before the device goes; safe when nothing was made.
    bool stdRenderBabylon_OpenOutput();
    void stdRenderBabylon_CloseOutput();

    // Keeps the scene as the stages left it (stdRenderBabylon_PresentSource) for the outputs of this
    // present and the captures after it. The texture is borrowed, not copied: later draws into it show
    // up in later outputs. False without a back buffer; no scene is kept then.
    bool stdRenderBabylon_RecordOutputScene(babylon::render::CommandList& list);

    // The same for a capture, which shows the scene of the last present: records only when none is kept,
    // before the first present of a back buffer, or when the present source has changed since, because a
    // stage's option was set.
    bool stdRenderBabylon_EnsureOutputScene(babylon::render::CommandList& list);

    // Records the final pass and the output effects that are on from the kept scene over the whole
    // width x height target (the swapchain for a null handle) in format. An effect that fails is left
    // out. False without a kept scene or for a target the chain refuses; nothing is recorded then.
    bool stdRenderBabylon_RecordOutput(babylon::render::CommandList& list,
        babylon::render::TextureHandle target, babylon::render::TextureFormat format, uint32_t width,
        uint32_t height);

    // Forgets the kept scene when it is texture, which is about to be destroyed.
    // stdRenderBabylon_DestroyTexture calls it, so everything a stage frees through that is covered.
    void stdRenderBabylon_ForgetOutputScene(babylon::render::TextureHandle texture);
}
