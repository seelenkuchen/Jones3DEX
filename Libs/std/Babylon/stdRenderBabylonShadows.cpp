// The character shadows of the Babylon render adapter (M11.2d): the overhead shadow map of the casters the std3D
// draw path collected, and the settings of Babylon's receive effect, which runs in the output chain.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <babylon/postfx/ShadowReceiveEffect.h>
#include <babylon/render/CommandList.h>
#include <babylon/shadow/DirectionalShadowMap.h>

#include <cstring>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include <std/General/std.h>

#include "std3DBabylonInternal.h"
#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
namespace shadow = babylon::shadow;
using namespace stdRenderBabylonInternal;

namespace
{
    // Added: M11.6b. The character-shadow receive look. The game's scale has Indy about 0.2 view
    // units tall, so the fades are a few body lengths: the penumbra widens with the receiver's gap
    // behind the caster, and the shadow is gone before the level's far geometry.
    constexpr float stdRenderBabylon_kCharacterShadowStrength            = 0.4f;   // 1 - strength is a fully shadowed pixel's brightness
    constexpr float stdRenderBabylon_kCharacterShadowPenumbra            = 0.002f; // view units: minimum soft edge
    constexpr float stdRenderBabylon_kCharacterShadowPenumbraPerDistance = 0.03f;  // extra view units per view unit behind the map
    constexpr float stdRenderBabylon_kCharacterShadowDistanceFadeStart   = 0.3f;   // view units behind the map's far side where the fade starts
    constexpr float stdRenderBabylon_kCharacterShadowDistanceFadeEnd     = 1.0f;   // where the shadow behind the caster is gone
    constexpr float stdRenderBabylon_kCharacterShadowFadeStart           = 3.0f;   // view distance where the shadow starts to fade
    constexpr float stdRenderBabylon_kCharacterShadowFadeEnd             = 6.0f;   // view distance where it is gone
    constexpr float stdRenderBabylon_kCharacterShadowMinLight            = 0.03f;  // luminance below which no shadow applies
    constexpr float stdRenderBabylon_kCharacterShadowFullLight           = 0.25f;  // luminance at which the full shadow applies
}

namespace stdRenderBabylonInternal
{
    // Added: M11.6d. The frame camera's view-to-world transform for the world-anchored shadow fit.
    // The shader camera's rows are right, up and forward, each carrying the position in w; the
    // result's columns are those axes followed by the position.
    void stdRenderBabylon_ViewToWorld(const float aCamera[12], shadow::Matrix4* pViewToWorld)
    {
        if ( !pViewToWorld )
        {
            return;
        }

        shadow::Matrix4 viewToWorld = shadow::identity();
        for ( int row = 0; row < 3; ++row )
        {
            viewToWorld.m[row * 4 + 0] = aCamera[row];
            viewToWorld.m[row * 4 + 1] = aCamera[4 + row];
            viewToWorld.m[row * 4 + 2] = aCamera[8 + row];
            viewToWorld.m[row * 4 + 3] = aCamera[row * 4 + 3];
        }
        *pViewToWorld = viewToWorld;
    }

    // Added: opens the character-shadow map on first use. A build or test with the stage off never
    // allocates it, so it records no commands then. False, having logged once, when it can't be made.
    bool stdRenderBabylon_EnsureShadowMap()
    {
        if ( stdRenderBabylon_state.pShadowMap )
        {
            return stdRenderBabylon_state.pShadowMap->isOpen();
        }

        if ( !stdRenderBabylon_state.pDevice )
        {
            return false;
        }

        std::unique_ptr<shadow::DirectionalShadowMap> pShadowMap =
            std::make_unique<shadow::DirectionalShadowMap>(*stdRenderBabylon_state.pDevice);
        shadow::ShadowMapDesc desc;
        desc.size = stdRenderBabylon_kShadowMapSize;
        if ( !pShadowMap->open(desc) )
        {
            STDLOG_WARNING("stdRenderBabylon: could not open the character-shadow map; the blob shadow stays.\n");
            stdRenderBabylon_state.bShadowsSetupFailed = true;
            return false;
        }

        stdRenderBabylon_state.pShadowMap = std::move(pShadowMap);
        return true;
    }

    // Added: true while the shadow map is open. std3D_DrawsThingShadows reads it.
    bool stdRenderBabylon_AreShadowObjectsOpen()
    {
        return stdRenderBabylon_state.pShadowMap
            && stdRenderBabylon_state.pShadowMap->isOpen();
    }

    void stdRenderBabylon_OpenShadowMaps()
    {
        if ( stdRenderBabylon_state.bShadows )
        {
            static_cast<void>(stdRenderBabylon_EnsureShadowMap());
        }
    }

    void stdRenderBabylon_CloseShadowMaps()
    {
        stdRenderBabylon_state.pShadowMap.reset();
        stdRenderBabylon_state.pLevelShadowMap.reset();
        stdRenderBabylon_state.pLevelStaticCasters.reset();
    }

    // Added: records this frame's shadow map from the casters the std3D draw path collected, before
    // the post chain. False, having logged nothing, when the stage is off, no camera transform has
    // arrived, no caster was collected, or the map refuses the casters; bShadowMapRecorded stays
    // false so the receive effect stays off.
    bool stdRenderBabylon_RecordShadowMap(render::CommandList& list)
    {
        if ( !stdRenderBabylon_state.bShadows
            || !stdRenderBabylon_state.bHasCameraTransform
            || !stdRenderBabylon_EnsureShadowMap() )
        {
            return false;
        }

        const std::vector<float>& aPositions = std3DBabylonInternal::std3DBabylon_GetShadowCasterPositions();
        if ( aPositions.empty() )
        {
            return false;
        }

        shadow::CasterBatch batch;
        batch.pPositions = aPositions.data();
        batch.numVertices = aPositions.size() / 3u;

        float aLight[3];
        stdRenderBabylon_ContactLightDirection(stdRenderBabylon_state.aLastCameraMatrix, aLight);

        // Added: M11.6d. Anchor the fit in the world, so a camera rotation about its own position
        // leaves a fixed caster's shadow at the same world place instead of turning the texel grid.
        shadow::Matrix4 viewToWorld;
        stdRenderBabylon_ViewToWorld(stdRenderBabylon_state.aLastCameraMatrix, &viewToWorld);
        stdRenderBabylon_state.pShadowMap->setViewToWorld(viewToWorld);

        if ( !stdRenderBabylon_state.pShadowMap->record(list, aLight,
                std::span<const shadow::CasterBatch>(&batch, 1)) )
        {
            return false;
        }

        std::memcpy(stdRenderBabylon_state.aShadowLightDirection, aLight,
            sizeof(stdRenderBabylon_state.aShadowLightDirection));
        stdRenderBabylon_state.bShadowMapRecorded = true;
        return true;
    }

    // The effect reconstructs each pixel's view position from the depth, looks it up in the map and
    // darkens ordinary surfaces whose path to the overhead light is blocked.
    void stdRenderBabylon_SetShadowReceiveSettings(postfx::ShadowReceiveEffect& effect, bool bEnabled)
    {
        if ( !bEnabled )
        {
            effect.clearShadowMap();
            return;
        }

        postfx::ShadowReceiveSettings settings;
        settings.strength            = stdRenderBabylon_kCharacterShadowStrength;
        settings.penumbra            = stdRenderBabylon_kCharacterShadowPenumbra;
        settings.penumbraPerDistance = stdRenderBabylon_kCharacterShadowPenumbraPerDistance;
        settings.distanceFadeStart   = stdRenderBabylon_kCharacterShadowDistanceFadeStart;
        settings.distanceFadeEnd     = stdRenderBabylon_kCharacterShadowDistanceFadeEnd;
        settings.fadeStart           = stdRenderBabylon_kCharacterShadowFadeStart;
        settings.fadeEnd             = stdRenderBabylon_kCharacterShadowFadeEnd;
        settings.minLight            = stdRenderBabylon_kCharacterShadowMinLight;
        settings.fullLight           = stdRenderBabylon_kCharacterShadowFullLight;
        settings.receiverClasses     = 0x8; // only ordinary surfaces, class 3 of the surface tags
        effect.setSettings(settings);

        postfx::ShadowMapInput shadowMap;
        shadowMap.texture        = stdRenderBabylon_state.pShadowMap->texture();
        shadowMap.compareSampler = stdRenderBabylon_state.pShadowMap->compareSampler();
        shadowMap.mapSize        = stdRenderBabylon_state.pShadowMap->size();
        const shadow::Matrix4 viewToShadow = stdRenderBabylon_state.pShadowMap->viewToShadowTexture();
        std::memcpy(shadowMap.matrix, viewToShadow.m, sizeof(shadowMap.matrix));
        shadowMap.towardLight[0] = stdRenderBabylon_state.aShadowLightDirection[0];
        shadowMap.towardLight[1] = stdRenderBabylon_state.aShadowLightDirection[1];
        shadowMap.towardLight[2] = stdRenderBabylon_state.aShadowLightDirection[2];
        // Added: M11.2g. The caster mask keeps a character's own surface out of the shadow; a frame
        // whose mask stage did not run passes none.
        if ( stdRenderBabylon_state.bShadowMaskRan )
        {
            shadowMap.excludeMask = stdRenderBabylon_state.shadowMaskTarget;
        }
        effect.setShadowMap(shadowMap);
    }
}

bool stdRenderBabylon_SetShadows(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetShadows: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bShadows                 = bEnabled;
    stdRenderBabylon_state.bShadowsSetupFailed      = false;
    // Added: M11.3. The level stage follows the same option and starts clean when it changes.
    stdRenderBabylon_state.bLevelShadowsSetupFailed = false;
    stdRenderBabylon_state.bLevelMapRecorded        = false;
    if ( bEnabled )
    {
        // Make the map now, so std3D_DrawsThingShadows answers at once.
        static_cast<void>(stdRenderBabylon_EnsureShadowMap());
    }
    return true;
}

bool stdRenderBabylon_GetShadows()
{
    return stdRenderBabylon_state.bShadows;
}

bool stdRenderBabylon_SetLightShadows(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetLightShadows: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bLightShadows = bEnabled;
    // Added: M11.4. A change starts clean: the maps are freed, the slot choice resets and a failed
    // open gets another try.
    stdRenderBabylon_CloseLightShadows();
    return true;
}

bool stdRenderBabylon_GetLightShadows()
{
    return stdRenderBabylon_state.bLightShadows;
}

bool stdRenderBabylon_SetTorchShadows(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetTorchShadows: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bTorchShadows = bEnabled;
    // A change starts clean, like the light-shadow option: the maps are freed, the
    // slot choice resets and a failed open gets another try.
    stdRenderBabylon_CloseLightShadows();
    return true;
}

bool stdRenderBabylon_GetTorchShadows()
{
    return stdRenderBabylon_state.bTorchShadows;
}

#ifdef J3D_TEST
bool stdRenderBabylon_GetShadowMapViewToShadowForTest(shadow::Matrix4* pViewToShadowTexture)
{
    if ( !stdRenderBabylon_state.pShadowMap || !stdRenderBabylon_state.pShadowMap->isValid() )
    {
        return false;
    }
    if ( pViewToShadowTexture )
    {
        *pViewToShadowTexture = stdRenderBabylon_state.pShadowMap->viewToShadowTexture();
    }
    return true;
}

bool stdRenderBabylon_GetShadowReceiveSettingsForTest(postfx::ShadowReceiveSettings* pSettings)
{
    if ( !stdRenderBabylon_state.pOutput )
    {
        return false;
    }
    if ( pSettings )
    {
        *pSettings = stdRenderBabylon_state.pOutput->characterShadows.settings();
    }
    return true;
}
#endif
