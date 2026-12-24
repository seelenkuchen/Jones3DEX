// The Babylon postfx objects of the stages before the final pass: the contact-shadow and shadow-receive
// effects and what they draw with. The effects after it are in stdRenderBabylonOutput.cpp.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <babylon/postfx/ContactShadowEffect.h>
#include <babylon/postfx/Resources.h>
#include <babylon/postfx/ShadowReceiveEffect.h>
#include <babylon/postfx/TargetPool.h>

#include <cstddef>
#include <memory>
#include <utility>

#include <std/General/std.h>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace stdRenderBabylonInternal
{
    // Added: the Babylon postfx objects and the effects that draw with them. A failure, logged here,
    // fails the open.
    bool stdRenderBabylon_OpenPostfx()
    {
        if ( !stdRenderBabylon_state.pDevice )
        {
            return false;
        }

        std::unique_ptr<postfx::Resources> pResources =
            std::make_unique<postfx::Resources>(*stdRenderBabylon_state.pDevice);
        if ( !pResources->open() )
        {
            STDLOG_ERROR("stdRenderBabylon_OpenPostfx: could not open the postfx resources.\n");
            return false;
        }

        stdRenderBabylon_state.pPostfxResources = std::move(pResources);
        stdRenderBabylon_state.pPostfxTargets =
            std::make_unique<postfx::TargetPool>(*stdRenderBabylon_state.pDevice);
        stdRenderBabylon_state.pPostfxContactShadows =
            std::make_unique<postfx::ContactShadowEffect>();

        // Added: M11.2d. The character-shadow receive effect is created with the other postfx objects;
        // its map is opened on first use (or now when the option is on) so a build with the stage off
        // allocates nothing and leaves every recorded frame exactly as before.
        stdRenderBabylon_state.pPostfxShadowReceive =
            std::make_unique<postfx::ShadowReceiveEffect>();
        // Added: M11.3. The level-shadow receive effect is a second instance of the same effect, created
        // with the character one and applied through the caster mask in include mode.
        stdRenderBabylon_state.pPostfxLevelShadowReceive =
            std::make_unique<postfx::ShadowReceiveEffect>();
        if ( stdRenderBabylon_state.bShadows )
        {
            static_cast<void>(stdRenderBabylon_EnsureShadowMap());
        }
        return true;
    }

    // Added: releases the effects and their pooled targets, then the shared resources. Safe when
    // nothing was made.
    void stdRenderBabylon_ClosePostfx()
    {
        if ( stdRenderBabylon_state.pPostfxContactShadows )
        {
            stdRenderBabylon_state.pPostfxContactShadows->releaseResources();
        }
        if ( stdRenderBabylon_state.pPostfxShadowReceive )
        {
            stdRenderBabylon_state.pPostfxShadowReceive->releaseResources();
        }
        // Added: M11.3. Release the level-shadow effect, map and static set before the device goes.
        if ( stdRenderBabylon_state.pPostfxLevelShadowReceive )
        {
            stdRenderBabylon_state.pPostfxLevelShadowReceive->releaseResources();
        }
        if ( stdRenderBabylon_state.pShadowMap )
        {
            stdRenderBabylon_state.pShadowMap->close();
        }
        if ( stdRenderBabylon_state.pLevelShadowMap )
        {
            stdRenderBabylon_state.pLevelShadowMap->close();
        }
        stdRenderBabylon_state.pLevelStaticCasters.reset();
        if ( stdRenderBabylon_state.pPostfxTargets )
        {
            stdRenderBabylon_state.pPostfxTargets->releaseAll();
        }
        if ( stdRenderBabylon_state.pPostfxResources )
        {
            stdRenderBabylon_state.pPostfxResources->close();
        }

        stdRenderBabylon_state.pPostfxContactShadows.reset();
        stdRenderBabylon_state.pPostfxShadowReceive.reset();
        stdRenderBabylon_state.pPostfxLevelShadowReceive.reset();
        stdRenderBabylon_state.pShadowMap.reset();
        stdRenderBabylon_state.pLevelShadowMap.reset();
        stdRenderBabylon_state.pPostfxTargets.reset();
        stdRenderBabylon_state.pPostfxResources.reset();
    }
}

#ifdef J3D_TEST
std::size_t stdRenderBabylon_GetPostfxTargetCountForTest()
{
    if ( !stdRenderBabylon_state.pPostfxTargets )
    {
        return 0;
    }
    return stdRenderBabylon_state.pPostfxTargets->textureCount();
}
#endif
