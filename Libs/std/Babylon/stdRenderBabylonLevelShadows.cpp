// The level shadows of the Babylon render adapter (M11.3): the level's static geometry casts onto the characters
// through a second shadow map, applied only where the caster mask marks a character. Babylon's receive effect,
// a second instance beside the character shadows', applies it in the output chain.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <babylon/postfx/ShadowReceiveEffect.h>
#include <babylon/render/CommandList.h>
#include <babylon/shadow/DirectionalShadowMap.h>
#include <babylon/shadow/StaticCasterSet.h>

#include <cstddef>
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
    // Added: M11.3. The level map's depth range reaches this far toward the light beyond the character
    // fit, in view units. The game's scale is about 0.2 units per character height, so 1.5 units lets a
    // ledge several character heights above the floor stay inside the map.
    constexpr float stdRenderBabylon_kLevelShadowStaticReach = 1.5f;

    // Added: M11.6f. The level-shadow receive look, named in the same way as the character one but
    // gentler. The receivers are the characters themselves, possibly far below a ledge, so there is no
    // distance-behind fade: its start and end stay at their 0 defaults, which disables it. The scale
    // matches M11.6b, where Indy is about 0.2 view units tall.
    constexpr float stdRenderBabylon_kLevelShadowStrength            = 0.3f;   // 1 - strength is a fully shadowed pixel's brightness
    constexpr float stdRenderBabylon_kLevelShadowPenumbra            = 0.002f; // view units: minimum soft edge
    constexpr float stdRenderBabylon_kLevelShadowPenumbraPerDistance = 0.03f;  // extra view units per view unit behind the map
    constexpr float stdRenderBabylon_kLevelShadowFadeStart           = 3.0f;   // view distance where the shadow starts to fade
    constexpr float stdRenderBabylon_kLevelShadowFadeEnd             = 6.0f;   // view distance where it is gone
    constexpr float stdRenderBabylon_kLevelShadowMinLight            = 0.03f;  // luminance below which no shadow applies
    constexpr float stdRenderBabylon_kLevelShadowFullLight           = 0.25f;  // luminance at which the full shadow applies

#ifdef J3D_TEST
    // Added: M11.3. How many times the static set has been uploaded from the CPU copy, so a test can
    // prove it uploads once and only again after new casters arrive.
    std::size_t stdRenderBabylon_numLevelStaticCasterUploads = 0;
#endif

    // Added: opens the level-shadow map on first use. A build or test with the stage off never allocates
    // it. False, having logged once, when it can't be made.
    bool stdRenderBabylon_EnsureLevelShadowMap()
    {
        if ( stdRenderBabylon_state.bLevelShadowsSetupFailed )
        {
            return false;
        }

        if ( stdRenderBabylon_state.pLevelShadowMap )
        {
            return stdRenderBabylon_state.pLevelShadowMap->isOpen();
        }

        if ( !stdRenderBabylon_state.pDevice )
        {
            return false;
        }

        std::unique_ptr<shadow::DirectionalShadowMap> pShadowMap =
            std::make_unique<shadow::DirectionalShadowMap>(*stdRenderBabylon_state.pDevice);
        shadow::ShadowMapDesc desc;
        desc.size         = stdRenderBabylon_kShadowMapSize;
        desc.staticReach  = stdRenderBabylon_kLevelShadowStaticReach;
        // Added: M11.6f. staticReach is a hard limit for the whole level set: a caster beyond it is
        // clipped rather than clamped to depth 0, so only geometry close above the characters counts.
        desc.clampCastersToNearPlane = false;
        if ( !pShadowMap->open(desc) )
        {
            STDLOG_WARNING("stdRenderBabylon: could not open the level-shadow map; level geometry does not cast.\n");
            stdRenderBabylon_state.bLevelShadowsSetupFailed = true;
            return false;
        }

        stdRenderBabylon_state.pLevelShadowMap = std::move(pShadowMap);
        return true;
    }

    // Added: makes the GPU set on first use and uploads the CPU copy when it was just created or
    // while it is dirty. False when the device or an upload fails; a failed first upload drops the
    // new set so the next frame tries again, and the dirty flag stays set.
    bool stdRenderBabylon_EnsureLevelStaticCasters()
    {
        if ( !stdRenderBabylon_state.pDevice )
        {
            return false;
        }

        bool bCreated = false;
        if ( !stdRenderBabylon_state.pLevelStaticCasters )
        {
            stdRenderBabylon_state.pLevelStaticCasters =
                std::make_unique<shadow::StaticCasterSet>(*stdRenderBabylon_state.pDevice);
            bCreated = true;
        }

        if ( bCreated
            || std3DBabylonInternal::std3DBabylon_AreStaticShadowCastersDirty() )
        {
            const std::vector<float>& aPositions =
                std3DBabylonInternal::std3DBabylon_GetStaticShadowCasterPositions();
            if ( !stdRenderBabylon_state.pLevelStaticCasters->upload(
                    std::span<const float>(aPositions)) )
            {
                if ( bCreated )
                {
                    stdRenderBabylon_state.pLevelStaticCasters.reset();
                }
                return false;
            }

#ifdef J3D_TEST
            ++stdRenderBabylon_numLevelStaticCasterUploads;
#endif
            std3DBabylonInternal::std3DBabylon_MarkStaticShadowCastersClean();
        }

        return true;
    }
}

namespace stdRenderBabylonInternal
{
    // Added: M11.3. The frame's world-to-view matrix from the shader camera transform. aCamera is the
    // layout stdRenderBabylon_ToShaderCamera writes: right, up and forward in world coordinates with the
    // camera's world position in the fourth column (elements 3, 7 and 11). A world point maps to
    // (dot(right, p - eye), dot(up, p - eye), dot(forward, p - eye)), the same x-right, y-up, z-forward
    // space the character casters and the depth reconstruction use.
    void stdRenderBabylon_WorldToView(const float aCamera[12], shadow::Matrix4* pOut)
    {
        if ( !aCamera || !pOut )
        {
            return;
        }

        const float* pRight   = &aCamera[0];
        const float* pUp      = &aCamera[4];
        const float* pForward = &aCamera[8];
        const float eyeX = aCamera[3];
        const float eyeY = aCamera[7];
        const float eyeZ = aCamera[11];

        pOut->m[0]  = pRight[0];
        pOut->m[1]  = pRight[1];
        pOut->m[2]  = pRight[2];
        pOut->m[3]  = -(pRight[0] * eyeX + pRight[1] * eyeY + pRight[2] * eyeZ);
        pOut->m[4]  = pUp[0];
        pOut->m[5]  = pUp[1];
        pOut->m[6]  = pUp[2];
        pOut->m[7]  = -(pUp[0] * eyeX + pUp[1] * eyeY + pUp[2] * eyeZ);
        pOut->m[8]  = pForward[0];
        pOut->m[9]  = pForward[1];
        pOut->m[10] = pForward[2];
        pOut->m[11] = -(pForward[0] * eyeX + pForward[1] * eyeY + pForward[2] * eyeZ);
        pOut->m[12] = 0.0f;
        pOut->m[13] = 0.0f;
        pOut->m[14] = 0.0f;
        pOut->m[15] = 1.0f;
    }

    // Added: records the level-shadow map. It draws only the static level set, transformed from world
    // space, and fits the light around the same character casters the character map used through a
    // fit-only batch, so both maps share one light and one footprint. False, logging nothing, when the
    // stage is off, this frame has no character map or caster mask, there are no static casters, or the
    // map refuses the batches; bLevelMapRecorded stays false then.
    bool stdRenderBabylon_RecordLevelShadowMap(render::CommandList& list)
    {
        if ( !stdRenderBabylon_state.bShadows
            || !stdRenderBabylon_state.bHasCameraTransform
            || !stdRenderBabylon_state.bShadowMapRecorded
            || !stdRenderBabylon_state.bShadowMaskRan
            || stdRenderBabylon_state.bLevelShadowsSetupFailed )
        {
            return false;
        }

        if ( !stdRenderBabylon_EnsureLevelShadowMap()
            || !stdRenderBabylon_EnsureLevelStaticCasters()
            || !stdRenderBabylon_state.pLevelStaticCasters
            || stdRenderBabylon_state.pLevelStaticCasters->numVertices() == 0 )
        {
            return false;
        }

        const std::vector<float>& aPositions =
            std3DBabylonInternal::std3DBabylon_GetShadowCasterPositions();
        if ( aPositions.empty() )
        {
            return false;
        }

        // Both matrices come from the frame's one camera matrix.
        const float* pCamera = stdRenderBabylon_state.aLastCameraMatrix;

        shadow::CasterBatch aBatches[2];
        aBatches[0].pStatic = stdRenderBabylon_state.pLevelStaticCasters.get();
        stdRenderBabylon_WorldToView(pCamera, &aBatches[0].toView);
        aBatches[1].pPositions  = aPositions.data();
        aBatches[1].numVertices = aPositions.size() / 3u;
        aBatches[1].fitOnly     = true;

        // Added: M11.6f. Anchor the level fit in the world like the character map, so a camera
        // rotation about its own position leaves a fixed caster's light fit unchanged.
        shadow::Matrix4 viewToWorld;
        stdRenderBabylon_ViewToWorld(pCamera, &viewToWorld);
        stdRenderBabylon_state.pLevelShadowMap->setViewToWorld(viewToWorld);

        float aLight[3];
        stdRenderBabylon_ContactLightDirection(pCamera, aLight);
        if ( !stdRenderBabylon_state.pLevelShadowMap->record(list, aLight,
                std::span<const shadow::CasterBatch>(aBatches, 2)) )
        {
            return false;
        }

        stdRenderBabylon_state.bLevelMapRecorded = true;
        return true;
    }

    // The effect applies the level map only to the caster mask's pixels (include mode), so level geometry
    // shadows the characters and nothing else.
    void stdRenderBabylon_SetLevelShadowReceiveSettings(postfx::ShadowReceiveEffect& effect, bool bEnabled)
    {
        if ( !bEnabled )
        {
            effect.clearShadowMap();
            return;
        }

        postfx::ShadowReceiveSettings settings;
        settings.strength            = stdRenderBabylon_kLevelShadowStrength;
        settings.penumbra            = stdRenderBabylon_kLevelShadowPenumbra;
        settings.penumbraPerDistance = stdRenderBabylon_kLevelShadowPenumbraPerDistance;
        settings.fadeStart           = stdRenderBabylon_kLevelShadowFadeStart;
        settings.fadeEnd             = stdRenderBabylon_kLevelShadowFadeEnd;
        settings.minLight            = stdRenderBabylon_kLevelShadowMinLight;
        settings.fullLight           = stdRenderBabylon_kLevelShadowFullLight;
        settings.receiverClasses     = 0x8; // only ordinary surfaces, class 3 of the surface tags
        effect.setSettings(settings);

        postfx::ShadowMapInput shadowMap;
        shadowMap.texture        = stdRenderBabylon_state.pLevelShadowMap->texture();
        shadowMap.compareSampler = stdRenderBabylon_state.pLevelShadowMap->compareSampler();
        shadowMap.mapSize        = stdRenderBabylon_state.pLevelShadowMap->size();
        const shadow::Matrix4 viewToShadow =
            stdRenderBabylon_state.pLevelShadowMap->viewToShadowTexture();
        std::memcpy(shadowMap.matrix, viewToShadow.m, sizeof(shadowMap.matrix));
        shadowMap.towardLight[0] = stdRenderBabylon_state.aShadowLightDirection[0];
        shadowMap.towardLight[1] = stdRenderBabylon_state.aShadowLightDirection[1];
        shadowMap.towardLight[2] = stdRenderBabylon_state.aShadowLightDirection[2];
        shadowMap.excludeMask    = stdRenderBabylon_state.shadowMaskTarget;
        shadowMap.maskMode       = postfx::MaskMode::Include;
        effect.setShadowMap(shadowMap);
    }
}

#ifdef J3D_TEST
namespace stdRenderBabylonInternal
{
    std::size_t stdRenderBabylon_GetLevelStaticCasterUploadCountForTest()
    {
        return stdRenderBabylon_numLevelStaticCasterUploads;
    }

    render::BufferHandle stdRenderBabylon_GetLevelStaticCasterBufferForTest()
    {
        if ( !stdRenderBabylon_state.pLevelStaticCasters )
        {
            return render::BufferHandle{};
        }
        return stdRenderBabylon_state.pLevelStaticCasters->buffer();
    }

    bool stdRenderBabylon_GetLevelShadowReceiveSettingsForTest(
        postfx::ShadowReceiveSettings* pSettings)
    {
        if ( !stdRenderBabylon_state.pOutput )
        {
            return false;
        }
        if ( pSettings )
        {
            *pSettings = stdRenderBabylon_state.pOutput->levelShadows.settings();
        }
        return true;
    }
}
#endif
