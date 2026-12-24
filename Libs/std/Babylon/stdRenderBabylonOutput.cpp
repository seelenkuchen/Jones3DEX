// The postfx chain that turns the scene into the presented frame, and its effects' settings.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonOutput.h"

#include <babylon/postfx/FrameInputs.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>

#include <algorithm>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    constexpr float stdRenderBabylon_kVignetteStrength = 0.35f;
    constexpr float stdRenderBabylon_kVignetteInner    = 0.45f;
    constexpr float stdRenderBabylon_kVignetteOuter    = 1.00f;

    constexpr float stdRenderBabylon_kFilmGrainAmplitude = 0.035f;

    void stdRenderBabylon_SetToneMapSettings(StdRenderBabylonOutput& output, render::TextureHandle gradingLut)
    {
        StdRenderBabylonToneMapSettings settings;
        settings.exposure     = stdRenderBabylon_state.toneMap.exposure;
        settings.oper         = stdRenderBabylon_state.toneMap.oper;
        settings.brightness   = stdRenderBabylon_state.toneMap.brightness;
        settings.colorGrading = stdRenderBabylon_state.toneMap.colorGrading;
        settings.gradingLut   = gradingLut;
        // At render scale 1 the present is the pre-M9.4 1:1 nearest sample; at any other scale the
        // final pass resolves the scaled scene into the presented size with linear filtering.
        settings.bLinearScene = stdRenderBabylon_state.renderScale != 1.0f;
        output.toneMap.setSettings(settings);
    }

    // The effects after the tone map read its image from an Rgba8 target of the chain, so the pipeline
    // that writes it is part of their setup. False when the device refuses it.
    bool stdRenderBabylon_PrepareEffectSource(StdRenderBabylonOutput& output)
    {
        return !stdRenderBabylon_state.bToneMap
            || output.toneMap.prepare(*stdRenderBabylon_state.pDevice, render::TextureFormat::Rgba8);
    }

    bool stdRenderBabylon_PrepareSmaa(StdRenderBabylonOutput& output)
    {
        if ( !output.smaa.prepare(*stdRenderBabylon_state.pDevice) )
        {
            return false; // logged there
        }
        if ( !stdRenderBabylon_PrepareEffectSource(output) )
        {
            STDLOG_ERROR("stdRenderBabylon: could not create the anti-aliasing passes.\n");
            return false;
        }
        return true;
    }

    // Whether an Hdr effect that is wanted can run: its pipelines are made here, before a scene is
    // recorded. When that fails, which the effect logs, it stays off until its option is set.
    template<class HdrEffect>
    bool stdRenderBabylon_PrepareHdrEffect(HdrEffect& effect, bool bWanted, bool& bFailed)
    {
        if ( bWanted && !bFailed )
        {
            bFailed = !effect.prepare(*stdRenderBabylon_state.pDevice);
        }
        return bWanted && !bFailed;
    }

    // Gives every Hdr effect its settings before a scene is recorded: those of its option for a present,
    // off for a capture.
    void stdRenderBabylon_SetHdrSettings(StdRenderBabylonOutput& output, bool bPresent)
    {
        StdRenderBabylonState& state = stdRenderBabylon_state;

        const bool bShafts = stdRenderBabylon_PrepareHdrEffect(output.lightShafts,
            bPresent && state.lightShaftStrength > 0.0f, state.bShaftsSetupFailed);
        output.lightShafts.setStrength(bShafts ? state.lightShaftStrength : 0.0f);

        output.lensFlare.setEnabled(stdRenderBabylon_PrepareHdrEffect(output.lensFlare,
            bPresent && state.bLensFlare, state.bFlareSetupFailed));

        const bool bBloom = stdRenderBabylon_PrepareHdrEffect(output.bloom,
            bPresent && state.bloom > 0.0f, state.bBloomSetupFailed);
        output.bloom.setStrength(bBloom ? state.bloom : 0.0f);
    }

    // After a present recorded its scene: an Hdr effect that was on but isn't in it failed. It is logged
    // with pFailure and stays off until its option is set, or it would fail, and Babylon warn, in every frame.
    // Only a frame without the normals it needs is no failure. True when it ran and its status line,
    // one per open and option change, is due.
    bool stdRenderBabylon_CheckHdrEffect(const postfx::Effect& effect, const char* pFailure, bool& bFailed,
        bool& bLogged)
    {
        if ( !effect.active() )
        {
            return false;
        }

        if ( !stdRenderBabylon_RanInOutputScene(effect) )
        {
            if ( !effect.needs().normals || !stdRenderBabylon_state.normalTarget.isNull() )
            {
                STDLOG_ERROR("stdRenderBabylon: could not record the %s.\n", pFailure);
                bFailed = true;
            }
            return false;
        }

        const bool bDue = !bLogged;
        bLogged = true;
        return bDue;
    }

    void stdRenderBabylon_CheckHdrEffects(const StdRenderBabylonOutput& output)
    {
        StdRenderBabylonState& state = stdRenderBabylon_state;

        if ( stdRenderBabylon_CheckHdrEffect(output.lightShafts, "light shafts; presenting without them",
            state.bShaftsSetupFailed, state.bShaftsLogged) )
        {
            stdRenderBabylon_LogLightShafts(state.lightShafts, state.lightShaftStrength,
                *output.skyLight.light(), state.width, state.height);
        }
        if ( stdRenderBabylon_CheckHdrEffect(output.lensFlare, "lens flare; presenting without it",
            state.bFlareSetupFailed, state.bFlareLogged) )
        {
            stdRenderBabylon_LogLensFlare(state.width, state.height);
        }
        if ( stdRenderBabylon_CheckHdrEffect(output.bloom, "bloom; presenting without it",
            state.bBloomSetupFailed, state.bBloomLogged) )
        {
            stdRenderBabylon_LogBloom(state.bloom, state.width, state.height);
        }
    }

    // Records the scene the stages left with the Hdr effects as they are set, and keeps it. False without
    // a back buffer; no scene is kept then.
    bool stdRenderBabylon_KeepScene(StdRenderBabylonOutput& output, render::CommandList& list)
    {
        output.scene = {};
        if ( stdRenderBabylon_state.colorTarget.isNull() )
        {
            output.chain.dropScene();
            return false;
        }

        postfx::FrameInputs frame;
        frame.color        = stdRenderBabylon_SceneSource();
        frame.normals      = stdRenderBabylon_state.normalTarget;
        frame.colorFormat  = stdRenderBabylon_state.colorFormat;
        frame.width        = stdRenderBabylon_state.width;
        frame.height       = stdRenderBabylon_state.height;
        frame.frameIndex   = stdRenderBabylon_state.grainFrame;
        frame.deltaSeconds = stdRenderBabylon_state.frameDeltaTime;
        if ( !output.chain.recordScene(list, frame) )
        {
            return false;
        }

        output.scene = frame.color;
        return true;
    }

    // Gives every Resolve and Ldr effect its settings before an output is recorded. An effect whose setup
    // failed is logged once and stays off until its option is set.
    void stdRenderBabylon_SetOutputSettings(StdRenderBabylonOutput& output)
    {
        StdRenderBabylonState& state = stdRenderBabylon_state;

        // Without the strip, which logs why, the tone map fails and the chain copies the scene.
        const bool bGradingLut = state.bToneMap && stdRenderBabylon_EnsureColorGradingLut();
        stdRenderBabylon_SetToneMapSettings(output, bGradingLut ? state.colorGradingLut : render::TextureHandle{});

        if ( state.bAntiAliasing && !state.bSmaaSetupFailed )
        {
            state.bSmaaSetupFailed = !stdRenderBabylon_PrepareSmaa(output);
        }
        output.smaa.setEnabled(state.bAntiAliasing && !state.bSmaaSetupFailed);

        if ( state.sharpening > 0.0f && !state.bCasSetupFailed
            && !stdRenderBabylon_PrepareEffectSource(output) )
        {
            STDLOG_ERROR("stdRenderBabylon: could not set up sharpening; presenting without it.\n");
            state.bCasSetupFailed = true;
        }
        output.sharpening.setStrength(state.bCasSetupFailed ? 0.0f : state.sharpening);

        if ( (state.bVignette || state.bFilmGrain) && !state.bFxSetupFailed
            && !stdRenderBabylon_PrepareEffectSource(output) )
        {
            STDLOG_ERROR("stdRenderBabylon: could not set up the camera effects; presenting without them.\n");
            state.bFxSetupFailed = true;
        }

        postfx::VignetteSettings vignette;
        vignette.strength = state.bVignette && !state.bFxSetupFailed ? stdRenderBabylon_kVignetteStrength : 0.0f;
        vignette.inner    = stdRenderBabylon_kVignetteInner;
        vignette.outer    = stdRenderBabylon_kVignetteOuter;
        output.vignette.setSettings(vignette);

        postfx::FilmGrainSettings grain;
        grain.amplitude = state.bFilmGrain && !state.bFxSetupFailed ? stdRenderBabylon_kFilmGrainAmplitude : 0.0f;
        output.filmGrain.setSettings(grain);
    }
}

namespace stdRenderBabylonInternal
{
    bool stdRenderBabylon_OpenOutput()
    {
        render::Device& device = *stdRenderBabylon_state.pDevice;
        std::unique_ptr<StdRenderBabylonOutput> pOutput = std::make_unique<StdRenderBabylonOutput>(device,
            stdRenderBabylon_state.colorFormat);

        // The legacy presentation has no tone map: the chain's plain copy takes its place.
        if ( !pOutput->chain.open() || !pOutput->chain.add(pOutput->lightShafts)
            || !pOutput->chain.add(pOutput->lensFlare) || !pOutput->chain.add(pOutput->bloom)
            || (stdRenderBabylon_state.bToneMap && !pOutput->chain.add(pOutput->toneMap))
            || !pOutput->chain.add(pOutput->smaa) || !pOutput->chain.add(pOutput->sharpening)
            || !pOutput->chain.add(pOutput->vignette) || !pOutput->chain.add(pOutput->filmGrain) )
        {
            STDLOG_ERROR("stdRenderBabylon_OpenOutput: could not open the output chain.\n");
            return false;
        }

        // The window has to get a tone-mapped image, so this fails now instead of in every frame.
        if ( device.info().hasSwapchain && stdRenderBabylon_state.bToneMap
            && !pOutput->toneMap.prepare(device, device.info().swapchainFormat) )
        {
            STDLOG_ERROR("stdRenderBabylon_OpenOutput: could not create the final pass pipeline.\n");
            return false;
        }

        stdRenderBabylon_state.pOutput = std::move(pOutput);
        return true;
    }

    void stdRenderBabylon_CloseOutput()
    {
        stdRenderBabylon_state.pOutput.reset();
    }

    bool stdRenderBabylon_RecordOutputScene(render::CommandList& list)
    {
        StdRenderBabylonOutput& output = *stdRenderBabylon_state.pOutput;
        stdRenderBabylon_SetHdrSettings(output, true);
        output.skyLight.startFrame();
        if ( !stdRenderBabylon_KeepScene(output, list) )
        {
            return false;
        }

        stdRenderBabylon_CheckHdrEffects(output);
        return true;
    }

    bool stdRenderBabylon_EnsureOutputScene(render::CommandList& list)
    {
        StdRenderBabylonOutput& output = *stdRenderBabylon_state.pOutput;
        if ( !output.scene.isNull() )
        {
            return true;
        }

        stdRenderBabylon_SetHdrSettings(output, false); // the next present sets them again
        return stdRenderBabylon_KeepScene(output, list);
    }

    bool stdRenderBabylon_RecordOutput(render::CommandList& list, render::TextureHandle target,
        render::TextureFormat format, uint32_t width, uint32_t height)
    {
        StdRenderBabylonOutput& output = *stdRenderBabylon_state.pOutput;
        stdRenderBabylon_SetOutputSettings(output);
        return output.chain.recordOutput(list, postfx::OutputTarget{ target, format, width, height });
    }

    bool stdRenderBabylon_RanInOutputScene(const postfx::Effect& effect)
    {
        const StdRenderBabylonOutput* const pOutput = stdRenderBabylon_state.pOutput.get();
        if ( !pOutput )
        {
            return false;
        }

        const std::vector<std::string_view>& aRun = pOutput->chain.lastRun();
        return std::find(aRun.begin(), aRun.end(), effect.name()) != aRun.end();
    }

    void stdRenderBabylon_RestartOutputHistory()
    {
        if ( stdRenderBabylon_state.pOutput )
        {
            stdRenderBabylon_state.pOutput->skyLight.restart();
        }
    }

    void stdRenderBabylon_ForgetOutputScene(render::TextureHandle texture)
    {
        StdRenderBabylonOutput* const pOutput = stdRenderBabylon_state.pOutput.get();
        if ( pOutput && !texture.isNull() && pOutput->scene == texture )
        {
            pOutput->chain.dropScene();
            pOutput->scene = {};
        }
    }
}
