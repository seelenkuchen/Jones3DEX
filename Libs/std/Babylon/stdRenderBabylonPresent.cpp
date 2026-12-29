// The frame submit, final pass and presentation of the Babylon render adapter.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>
#include <babylon/shaders/stdBabylonShaders.h>
#include <babylon/platform/Window.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <variant>
#include <vector>

#include <std/General/std.h>
#include <std/General/stdConfig.h>

#include "stdBabylon.h"
#include "std3DBabylonInternal.h"
#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
using namespace stdRenderBabylonInternal;

#ifdef J3D_TEST
namespace stdRenderBabylonInternal
{
    bool stdRenderBabylon_bLegacyPresentationForTest = false;
}
#endif

namespace
{
    // Added: the size of the presented frame in pixels: the window's drawable size, or the game's
    // display size without a window.
    void stdRenderBabylon_GetPresentedSize(uint32_t* pWidth, uint32_t* pHeight)
    {
        uint32_t width  = stdRenderBabylon_state.modeWidth;
        uint32_t height = stdRenderBabylon_state.modeHeight;

        StdBabylonContext* pContext = stdBabylon_GetContext();
        if ( pContext && pContext->pWindow )
        {
            const babylon::platform::Size size = pContext->pWindow->size();
            if ( size.width > 0 && size.height > 0 )
            {
                width  = static_cast<std::uint32_t>(size.width);
                height = static_cast<std::uint32_t>(size.height);
            }
        }

        *pWidth  = width;
        *pHeight = height;
    }

    // The gameplay HUD overlay, then the present overlay, so that a menu covers a prompt.
    void stdRenderBabylon_RunOverlays(render::CommandList& list, const StdRenderBabylonOverlayTarget& target)
    {
        if ( stdRenderBabylon_state.hudOverlay )
        {
            static_cast<void>(stdRenderBabylon_state.hudOverlay(
                stdRenderBabylon_state.hudOverlayUser, list, target));
        }

        if ( stdRenderBabylon_state.presentOverlay )
        {
            static_cast<void>(stdRenderBabylon_state.presentOverlay(
                stdRenderBabylon_state.presentOverlayUser, list, target));
        }
    }

    // ---- The steps of a presented frame, in their order ----

    // What the shadow effects of the output chain read, from the casters that the scene's draws collected.
    // It comes before the chain and needs nothing from it: the maps draw the casters alone, and the mask
    // draws them against the scene's depth, which no effect writes. Whatever is left out, because its option
    // is off, there is no caster or it failed, only leaves its shadows out of this frame.
    void stdRenderBabylon_RecordShadowMaps(render::CommandList& list)
    {
        // Added: M11.2d. The character-shadow map.
        stdRenderBabylon_state.bShadowMapRecorded = false;
        if ( stdRenderBabylon_state.bShadows
            && !stdRenderBabylon_state.bShadowsSetupFailed
            && stdRenderBabylon_state.bHasCameraTransform )
        {
            static_cast<void>(stdRenderBabylon_RecordShadowMap(list));
        }

        // Added: M11.2g. The caster mask. It only runs when this frame's map was recorded and a caster draw
        // was collected; otherwise the effects get none.
        stdRenderBabylon_state.bShadowMaskRan = false;
        if ( stdRenderBabylon_state.bShadowMapRecorded )
        {
            static_cast<void>(stdRenderBabylon_RecordShadowMask(list));
        }

        // Added: M11.3. The level's static geometry casts onto the characters through a second map, fitted
        // around the same characters and drawing only the level set. It needs this frame's character map and
        // caster mask. The casters are consumed after it, since both maps fit around them; a later present
        // without a new scene must not reuse them.
        stdRenderBabylon_state.bLevelMapRecorded = false;
        if ( stdRenderBabylon_state.bShadowMapRecorded
            && stdRenderBabylon_state.bShadowMaskRan )
        {
            static_cast<void>(stdRenderBabylon_RecordLevelShadowMap(list));
        }
        std3DBabylonInternal::std3DBabylon_ResetShadowCasters();
    }

    // The kept scene into the window: the tone map and the output effects. bScene is false without one.
    void stdRenderBabylon_RecordWindowOutput(render::CommandList& list, bool bScene)
    {
        const render::TextureFormat swapchainFormat =
            stdRenderBabylon_state.pDevice->info().swapchainFormat;
        uint32_t width  = 0;
        uint32_t height = 0;
        stdRenderBabylon_GetPresentedSize(&width, &height);

        if ( !bScene
            || !stdRenderBabylon_RecordOutput(list, render::TextureHandle{}, swapchainFormat,
                width, height) )
        {
            STDLOG_ERROR("stdRenderBabylon_SubmitFrame: could not record the final pass.\n");
        }
    }

    // Added: the HUD layer over the tone-mapped scene in the window, after the output chain, so no effect
    // touches the HUD, and before the prompt and menu overlays.
    void stdRenderBabylon_RecordWindowHud(render::CommandList& list)
    {
        if ( stdRenderBabylon_state.bHudLayerDrawn
            && !stdRenderBabylon_RecordHudComposite(list, render::TextureHandle{},
                stdRenderBabylon_state.pDevice->info().swapchainFormat) )
        {
            STDLOG_ERROR("stdRenderBabylon_SubmitFrame: could not record the HUD composite.\n");
        }
    }

    // The overlays over the window. They also run on a device without a swapchain.
    void stdRenderBabylon_RecordWindowOverlays(render::CommandList& list)
    {
        if ( !stdRenderBabylon_state.hudOverlay && !stdRenderBabylon_state.presentOverlay )
        {
            return;
        }

        StdRenderBabylonOverlayTarget target;
        target.texture = {};
        target.format  = stdRenderBabylon_state.pDevice->info().hasSwapchain
            ? stdRenderBabylon_state.pDevice->info().swapchainFormat
            : render::TextureFormat::Bgra8;
        // Without a window the overlay's native size is the game's display size, not
        // the scaled scene target.
        target.width  = stdRenderBabylon_state.modeWidth;
        target.height = stdRenderBabylon_state.modeHeight;

        StdBabylonContext* pContext = stdBabylon_GetContext();
        if ( pContext && pContext->pWindow )
        {
            const babylon::platform::Size size = pContext->pWindow->size();
            target.width  = size.width > 0 ? static_cast<std::uint32_t>(size.width) : 0;
            target.height = size.height > 0 ? static_cast<std::uint32_t>(size.height) : 0;
        }

        if ( target.width > 0 && target.height > 0 )
        {
            stdRenderBabylon_RunOverlays(list, target);
        }
    }

    // Everything a present adds to the frame that drew the scene. Without a swapchain the scene still runs
    // through the Hdr effects, for a capture.
    void stdRenderBabylon_RecordPresent(render::CommandList& list)
    {
        stdRenderBabylon_RecordShadowMaps(list);
        const bool bScene = stdRenderBabylon_RecordOutputScene(list);
        if ( stdRenderBabylon_state.pDevice->info().hasSwapchain )
        {
            stdRenderBabylon_RecordWindowOutput(list, bScene);
            stdRenderBabylon_RecordWindowHud(list);
        }
        stdRenderBabylon_RecordWindowOverlays(list);

        // Added: end the frame of the scratch-target pool once every effect has recorded, so
        // its targets are reused and an idle one is freed. This is the one place that does it.
        stdRenderBabylon_state.pOutput->chain.endFrame();
    }

    // Submits the recorded frame and counts a change of the back buffer. A refusal is logged once until a
    // submit succeeds.
    bool stdRenderBabylon_SubmitList(render::CommandList& list)
    {
        const bool bDrawsBackBuffer = stdRenderBabylon_DrawsBackBuffer(list);
        if ( !stdRenderBabylon_state.pDevice->submit(list) )
        {
            // A lost device has logged why; the run ends now.
            if ( !stdRenderBabylon_state.bSubmitFrameRefused && !stdRenderBabylon_state.pDevice->isLost() )
            {
                STDLOG_ERROR("stdRenderBabylon_SubmitFrame: the device refused the frame.\n");
                stdRenderBabylon_state.bSubmitFrameRefused = true;
            }
            return false;
        }

        stdRenderBabylon_state.bSubmitFrameRefused = false;
        if ( bDrawsBackBuffer )
        {
            ++stdRenderBabylon_state.backBufferVersion;
        }
        return true;
    }

    // The submit of SubmitFrame and FlushFrame; bPresent records the steps of a present first.
    bool stdRenderBabylon_Submit(bool bPresent)
    {
        if ( !stdRenderBabylon_state.frame )
        {
            return true;
        }

        render::CommandList& list = *stdRenderBabylon_state.frame;
        bool bSubmitted = false;
        if ( list.inPass() )
        {
            STDLOG_ERROR("stdRenderBabylon_SubmitFrame: a pass is still open, the frame is dropped.\n");
        }
        else
        {
            // Added: remember whether this frame drew the HUD layer, for its composite and for
            // a later RenderPresentToTexture; a frame without a HUD pass leaves no HUD behind.
            stdRenderBabylon_state.bHudLayerDrawn = stdRenderBabylon_DrawsHudLayer(list);
            if ( bPresent )
            {
                stdRenderBabylon_RecordPresent(list);
            }
            bSubmitted = stdRenderBabylon_SubmitList(list);
        }

        stdRenderBabylon_state.frame.reset();
        stdRenderBabylon_DestroyDeferred();
        return bSubmitted;
    }

}

#ifdef J3D_TEST
void stdRenderBabylon_ForceLegacyPresentationForTest(bool bLegacy)
{
    stdRenderBabylon_bLegacyPresentationForTest = bLegacy;
}

#endif

bool stdRenderBabylon_SubmitFrame()
{
    return stdRenderBabylon_Submit(true);
}

bool stdRenderBabylon_FlushFrame()
{
    return stdRenderBabylon_Submit(false);
}

bool stdRenderBabylon_PresentFrame()
{
    (void)stdRenderBabylon_GetFrame();
    return stdRenderBabylon_Submit(true);
}

void stdRenderBabylon_SetPresentOverlay(StdRenderBabylonPresentOverlay pfn, void* pUser)
{
    stdRenderBabylon_state.presentOverlay     = pfn;
    stdRenderBabylon_state.presentOverlayUser = pfn ? pUser : nullptr;
}

bool stdRenderBabylon_HasPresentOverlay()
{
    return stdRenderBabylon_state.presentOverlay != nullptr;
}

bool stdRenderBabylon_RenderPresentToTexture(render::TextureHandle target,
    std::uint32_t width, std::uint32_t height)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_RenderPresentToTexture: not open.\n");
        return false;
    }
    if ( stdRenderBabylon_state.colorTarget.isNull() )
    {
        STDLOG_ERROR("stdRenderBabylon_RenderPresentToTexture: no back buffer.\n");
        return false;
    }
    if ( stdRenderBabylon_state.frame )
    {
        STDLOG_ERROR("stdRenderBabylon_RenderPresentToTexture: a frame is being recorded.\n");
        return false;
    }
    if ( target.isNull() || width == 0 || height == 0 )
    {
        STDLOG_ERROR("stdRenderBabylon_RenderPresentToTexture: bad target or size %ux%u.\n",
            width, height);
        return false;
    }

    render::CommandList list = stdRenderBabylon_state.pDevice->beginFrame();
    if ( !stdRenderBabylon_EnsureOutputScene(list)
        || !stdRenderBabylon_RecordOutput(list, target, render::TextureFormat::Bgra8, width, height) )
    {
        STDLOG_ERROR("stdRenderBabylon_RenderPresentToTexture: could not record the final pass.\n");
        return false;
    }

    // Added: the captured presented frame includes the HUD layer, before the prompt and menu
    // overlays, like the window.
    if ( !stdRenderBabylon_RecordHudComposite(list, target, render::TextureFormat::Bgra8) )
    {
        STDLOG_ERROR("stdRenderBabylon_RenderPresentToTexture: could not record the HUD composite.\n");
        return false;
    }

    stdRenderBabylon_RunOverlays(list, StdRenderBabylonOverlayTarget{ target,
        render::TextureFormat::Bgra8, width, height });

    if ( !stdRenderBabylon_state.pDevice->submit(list) )
    {
        if ( !stdRenderBabylon_state.bCaptureSubmitRefused && !stdRenderBabylon_state.pDevice->isLost() )
        {
            STDLOG_ERROR("stdRenderBabylon_RenderPresentToTexture: the device refused the frame.\n");
            stdRenderBabylon_state.bCaptureSubmitRefused = true;
        }
        return false;
    }
    stdRenderBabylon_state.bCaptureSubmitRefused = false;

    return true;
}

render::TextureHandle stdRenderBabylon_GetPresentSource()
{
    const render::TextureHandle kept = stdRenderBabylon_state.pOutput
        ? stdRenderBabylon_state.pOutput->chain.sceneResult() : render::TextureHandle{};
    return kept.isNull() ? stdRenderBabylon_state.colorTarget : kept;
}
