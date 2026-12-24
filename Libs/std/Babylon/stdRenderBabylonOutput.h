// The end of a presented frame in the Babylon render adapter: one postfx chain. The contact, level
// and character shadows, the ambient occlusion, the motion blur, the depth of field, the light shafts, the lens
// flare and the bloom work on the scene, once per present; the tone map, SMAA, sharpening, the vignette and the film grain follow in every
// output, for the window and for captures.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <babylon/postfx/Chain.h>
#include <babylon/postfx/ContactShadowEffect.h>
#include <babylon/postfx/FilmGrainEffect.h>
#include <babylon/postfx/ShadowReceiveEffect.h>
#include <babylon/postfx/VignetteEffect.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstdint>

#include "stdRenderBabylonBloom.h"
#include "stdRenderBabylonDepthOfField.h"
#include "stdRenderBabylonLensFlare.h"
#include "stdRenderBabylonLightShafts.h"
#include "stdRenderBabylonMotionBlur.h"
#include "stdRenderBabylonSharpening.h"
#include "stdRenderBabylonSkyLight.h"
#include "stdRenderBabylonSmaa.h"
#include "stdRenderBabylonSsao.h"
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
        StdRenderBabylonOutput(babylon::render::Device& device, babylon::render::TextureFormat sceneFormat)
            : skyLight(device, sceneFormat)
            , ssao(sceneFormat)
            , motionBlur(sceneFormat)
            , depthOfField(sceneFormat)
            , lightShafts(skyLight, sceneFormat)
            , lensFlare(skyLight, sceneFormat)
            , bloom(sceneFormat)
            , chain(device)
        {
        }

        StdRenderBabylonSkyLight skyLight; // what the shafts and the flare share; before them, they borrow it

        // Hdr, on the scene, in this order. Only a present records them, once; a capture never does.
        babylon::postfx::ContactShadowEffect contactShadows;
        babylon::postfx::ShadowReceiveEffect levelShadows;     // the level's, on the characters
        babylon::postfx::ShadowReceiveEffect characterShadows; // the characters', on everything else
        StdRenderBabylonSsaoEffect ssao;
        StdRenderBabylonMotionBlurEffect motionBlur;
        StdRenderBabylonDepthOfFieldEffect depthOfField;
        StdRenderBabylonLightShaftsEffect lightShafts;
        StdRenderBabylonLensFlareEffect lensFlare;
        StdRenderBabylonBloomEffect bloom;

        // Resolve and Ldr, in every output.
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

    // For a present: runs the Hdr effects that are on over the scene as the stages left it
    // (stdRenderBabylon_SceneSource) and keeps the result for the outputs of this present and the
    // captures after it. An effect that fails is logged once, left out, and stays off until its option is
    // set. Without an effect the result is the stages' texture itself, borrowed, not copied: later draws
    // into it show up in later outputs. False without a back buffer; no scene is kept then.
    bool stdRenderBabylon_RecordOutputScene(babylon::render::CommandList& list);

    // For a capture, which shows the scene of the last present, also when an option was set since. Only
    // when none is kept, because nothing was presented since the back buffer was made or a texture the
    // chain borrowed was destroyed, it keeps the stages' scene without any Hdr effect. A capture must not
    // run one: an effect may carry state from frame to frame, which only a present may advance.
    bool stdRenderBabylon_EnsureOutputScene(babylon::render::CommandList& list);

    // Records the final pass and the output effects that are on from the kept scene over the whole
    // width x height target (the swapchain for a null handle) in format. An effect that fails is left
    // out. False without a kept scene or for a target the chain refuses; nothing is recorded then.
    bool stdRenderBabylon_RecordOutput(babylon::render::CommandList& list,
        babylon::render::TextureHandle target, babylon::render::TextureFormat format, uint32_t width,
        uint32_t height);

    // Whether effect, an Hdr one, ran in the last scene a present or a capture kept. False when closed. The
    // effect is told by its name, which the level and the character shadows share.
    bool stdRenderBabylon_RanInOutputScene(const babylon::postfx::Effect& effect);

    // For a new back buffer: what the Hdr effects carry from frame to frame starts anew. Safe when closed.
    void stdRenderBabylon_RestartOutputHistory();

    // Forgets the kept scene when it was recorded from texture, which is about to be destroyed.
    // stdRenderBabylon_DestroyTexture calls it, so everything a stage frees through that is covered.
    void stdRenderBabylon_ForgetOutputScene(babylon::render::TextureHandle texture);
}
