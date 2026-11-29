// The point-light shadow stage of the Babylon render adapter (M11.4): the dynamic lights near the
// focus cast shadows from characters and the level's static geometry into per-pixel lit draws.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/shadow/PointShadowMaps.h>
#include <babylon/shadow/ShadowMath.h>
#include <babylon/shadow/StaticCasterGrid.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include <std/General/std.h>
#include <std/General/std3D.h>

#include "std3DBabylonInternal.h"
#include "std3DBabylonLightShadows.h"
#include "std3DBabylonLightShadowSlots.h"
#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"
#include "stdRenderBabylonTorchShadows.h"

namespace render = babylon::render;
namespace shadow = babylon::shadow;

using namespace std3DBabylonInternal;
using namespace stdRenderBabylonInternal;

namespace
{
    using namespace std3DLightShadowSlots;

    // Added: M11.4. The focus distance the slot choice uses before the game has set one.
    constexpr float stdRenderBabylon_kDefaultLightShadowFocus = 1.0f;

    // The stage's resources, opened lazily on the first lit scene pass with the option on.
    std::unique_ptr<shadow::PointShadowMaps> stdRenderBabylon_pPointShadowMaps;
    std::unique_ptr<shadow::StaticCasterGrid> stdRenderBabylon_pStaticCasterGrid;

    // The selection state that carries from one frame to the next; bSlotsReady is false when it must
    // be Reset, which happens when the option turns on and when a new static caster set arrives.
    std3DLightShadowSlots::State stdRenderBabylon_lightShadowSlots;
    bool stdRenderBabylon_bLightShadowSlotsReady = false;

    // One warning and no further attempts for the session, until the option is toggled.
    bool stdRenderBabylon_bLightShadowsSetupFailed = false;

    // The frame whose maps were last recorded and whether that record succeeded. All scene passes of
    // one frame share one record; only the binding is set again for each of them.
    std::size_t stdRenderBabylon_lightShadowRecordFrame = (std::size_t)-1;
    bool stdRenderBabylon_bLightShadowsRecorded = false;

    // The static set generation the grid was built from, so a new level rebuilds it once.
    std::uint64_t stdRenderBabylon_lightShadowGridGeneration = 0;

    // The grid query results of this frame's lights; the record call reads them through the batch
    // spans below, so they must outlive it.
    std::vector<float> stdRenderBabylon_aLightShadowExtraCasters[kNumSlots];

    // The R = rdroid camera space (x right, y forward, z up) to P = postfx view space (x right, y up,
    // z forward) map: (x, y, z) -> (x, z, y).
    shadow::Matrix4 stdRenderBabylon_RdroidToPostfx()
    {
        shadow::Matrix4 m{};
        m.m[0] = 1.0f;
        m.m[6] = 1.0f;
        m.m[9] = 1.0f;
        m.m[15] = 1.0f;
        return m;
    }

    // The P <-> T flip: T = the lit shader's view space (x right, y up, z toward the viewer), so
    // F = diag(1, 1, -1) and is its own inverse.
    shadow::Matrix4 stdRenderBabylon_PostfxToShader()
    {
        shadow::Matrix4 m = shadow::identity();
        m.m[10] = -1.0f;
        return m;
    }

    void stdRenderBabylon_TransformPoint(const shadow::Matrix4& m, const float aIn[3], float aOut[3])
    {
        float aResult[4];
        shadow::transformPoint(m, aIn, aResult);
        aOut[0] = aResult[0];
        aOut[1] = aResult[1];
        aOut[2] = aResult[2];
    }

    // The inverse of an affine matrix (m[row * 4 + column], column vectors). The transforms used
    // here are rotations with a translation; a singular matrix leaves the identity.
    shadow::Matrix4 stdRenderBabylon_InvertAffine(const shadow::Matrix4& m)
    {
        shadow::Matrix4 out = shadow::identity();

        const float a00 = m.m[0], a01 = m.m[1], a02 = m.m[2];
        const float a10 = m.m[4], a11 = m.m[5], a12 = m.m[6];
        const float a20 = m.m[8], a21 = m.m[9], a22 = m.m[10];

        const float c00 = a11 * a22 - a12 * a21;
        const float c01 = a12 * a20 - a10 * a22;
        const float c02 = a10 * a21 - a11 * a20;
        const float det = a00 * c00 + a01 * c01 + a02 * c02;
        if ( det == 0.0f )
        {
            return out;
        }

        const float inv = 1.0f / det;
        out.m[0]  = c00 * inv;
        out.m[1]  = (a02 * a21 - a01 * a22) * inv;
        out.m[2]  = (a01 * a12 - a02 * a11) * inv;
        out.m[4]  = c01 * inv;
        out.m[5]  = (a00 * a22 - a02 * a20) * inv;
        out.m[6]  = (a02 * a10 - a00 * a12) * inv;
        out.m[8]  = c02 * inv;
        out.m[9]  = (a01 * a20 - a00 * a21) * inv;
        out.m[10] = (a00 * a11 - a01 * a10) * inv;

        const float tx = m.m[3], ty = m.m[7], tz = m.m[11];
        out.m[3]  = -(out.m[0] * tx + out.m[1] * ty + out.m[2] * tz);
        out.m[7]  = -(out.m[4] * tx + out.m[5] * ty + out.m[6] * tz);
        out.m[11] = -(out.m[8] * tx + out.m[9] * ty + out.m[10] * tz);
        return out;
    }

    // Opens the maps on first use. A build or test with the option off never allocates them. False,
    // having logged once, when they can't be made; the flag keeps later frames quiet.
    bool stdRenderBabylon_EnsurePointShadowMaps()
    {
        if ( stdRenderBabylon_bLightShadowsSetupFailed )
        {
            return false;
        }

        if ( stdRenderBabylon_pPointShadowMaps )
        {
            return stdRenderBabylon_pPointShadowMaps->isOpen();
        }

        if ( !stdRenderBabylon_state.pDevice )
        {
            return false;
        }

        std::unique_ptr<shadow::PointShadowMaps> pMaps =
            std::make_unique<shadow::PointShadowMaps>(*stdRenderBabylon_state.pDevice);
        shadow::PointShadowMapsDesc desc; // the defaults: 512 faces, near plane 0.005
        if ( !pMaps->open(desc) )
        {
            STDLOG_WARNING("stdRenderBabylon: could not open the point-shadow maps; light shadows are off until the option is toggled.\n");
            stdRenderBabylon_bLightShadowsSetupFailed = true;
            return false;
        }

        stdRenderBabylon_pPointShadowMaps = std::move(pMaps);
        return true;
    }

    // Rebuilds the static caster grid when std3D_SetStaticPointShadowCasters gave the point lights a new set,
    // which holds every solid level surface whatever way it faces. A new set is also a level change, so the
    // slot choice starts over.
    bool stdRenderBabylon_EnsureStaticCasterGrid()
    {
        if ( !stdRenderBabylon_pStaticCasterGrid )
        {
            stdRenderBabylon_pStaticCasterGrid = std::make_unique<shadow::StaticCasterGrid>();
        }

        const std::uint64_t generation =
            std3DBabylonInternal::std3DBabylon_GetStaticPointShadowCasterGeneration();
        if ( generation == stdRenderBabylon_lightShadowGridGeneration )
        {
            return true;
        }

        const std::vector<float>& aPositions =
            std3DBabylonInternal::std3DBabylon_GetStaticPointShadowCasterPositions();
        if ( !stdRenderBabylon_pStaticCasterGrid->build(std::span<const float>(aPositions)) )
        {
            return false;
        }

        stdRenderBabylon_lightShadowGridGeneration = generation;
        std3DLightShadowSlots::Reset(&stdRenderBabylon_lightShadowSlots);
        stdRenderBabylon_bLightShadowSlotsReady = true;
        return true;
    }
}

namespace stdRenderBabylonInternal
{
    void stdRenderBabylon_PrepareLightShadows(render::CommandList& frame, const StdLight* aLights,
        std::size_t numLights)
    {
        const StdShadowEmitter* aEmitters = nullptr;
        const std::size_t numEmitters =
            std3DBabylonInternal::std3D_GetShadowEmitters(&aEmitters);
        const bool bLightCandidates = stdRenderBabylon_state.bLightShadows && numLights > 0u;
        const bool bTorchCandidates = stdRenderBabylon_state.bTorchShadows && numEmitters > 0u;

        if ( (!bLightCandidates && !bTorchCandidates)
            || !stdRenderBabylon_state.pDevice
            || !stdRenderBabylon_state.bHasCameraTransform
            || stdRenderBabylon_bLightShadowsSetupFailed )
        {
            return;
        }

        if ( !stdRenderBabylon_EnsureStaticCasterGrid() )
        {
            return;
        }

        const shadow::Matrix4 rdroidToPostfx = stdRenderBabylon_RdroidToPostfx();
        const shadow::Matrix4 postfxToShader = stdRenderBabylon_PostfxToShader();

        shadow::Matrix4 viewToWorld;
        stdRenderBabylon_ViewToWorld(stdRenderBabylon_state.aLastCameraMatrix, &viewToWorld);
        shadow::Matrix4 worldToView;
        stdRenderBabylon_WorldToView(stdRenderBabylon_state.aLastCameraMatrix, &worldToView);
        const shadow::Matrix4 rdroidToWorld = shadow::multiply(viewToWorld, rdroidToPostfx);
        const shadow::Matrix4 worldToRdroid = stdRenderBabylon_InvertAffine(rdroidToWorld);

        // The frame's real lights first, then one synthetic light per emitter, so a slot's index
        // below numReal names a StdLight of the frame and the rest are emitters.
        std::array<StdLight, STD3D_MAXLIGHTS + STD3D_MAXSHADOWEMITTERS> aCandidates{};
        std::size_t numCandidates = 0;
        if ( bLightCandidates )
        {
            const std::size_t numRealLights =
                numLights < STD3D_MAXLIGHTS ? numLights : STD3D_MAXLIGHTS;
            for ( std::size_t i = 0; i < numRealLights; ++i )
            {
                aCandidates[numCandidates++] = aLights[i];
            }
        }
        const std::size_t numReal = numCandidates;
        if ( bTorchCandidates )
        {
            numCandidates = stdRenderBabylonInternal::stdRenderBabylon_AppendEmitterLights(
                aEmitters, numEmitters, worldToRdroid.m, aCandidates.data(), numCandidates,
                aCandidates.size());
        }

        // The maps are recorded once for all scene passes of a frame; every pass after that only
        // gets the binding again.
        const std::size_t frameNumber = std3DBabylonInternal::std3D_frameCount;
        if ( frameNumber != stdRenderBabylon_lightShadowRecordFrame )
        {
            stdRenderBabylon_lightShadowRecordFrame = frameNumber;
            stdRenderBabylon_bLightShadowsRecorded  = false;

            if ( !stdRenderBabylon_bLightShadowSlotsReady )
            {
                std3DLightShadowSlots::Reset(&stdRenderBabylon_lightShadowSlots);
                stdRenderBabylon_bLightShadowSlotsReady = true;
            }

            // The slot choice works in R: the focus is straight ahead by the focus distance.
            float aFocus[3] = { 0.0f, stdRenderBabylon_kDefaultLightShadowFocus, 0.0f };
            if ( stdRenderBabylon_state.bHasFocus )
            {
                aFocus[1] = stdRenderBabylon_state.focusTarget;
            }
            std3DLightShadowSlots::Update(&stdRenderBabylon_lightShadowSlots, aCandidates.data(),
                numCandidates, aFocus, rdroidToWorld.m, stdRenderBabylon_state.shaftDeltaTime);

            // The characters are already in P; the shared batch flips them into T.
            const std::vector<float>& aSharedPositions =
                std3DBabylonInternal::std3DBabylon_GetShadowCasterPositions();
            shadow::CasterBatch sharedCaster;
            if ( !aSharedPositions.empty() )
            {
                sharedCaster.pPositions  = aSharedPositions.data();
                sharedCaster.numVertices = aSharedPositions.size() / 3u;
                sharedCaster.toView      = postfxToShader;
            }
            const std::span<const shadow::CasterBatch> aShared = aSharedPositions.empty()
                ? std::span<const shadow::CasterBatch>()
                : std::span<const shadow::CasterBatch>(&sharedCaster, 1);

            std::array<shadow::PointLightShadowDesc, kNumSlots> aLightDescs;
            std::array<shadow::CasterBatch, kNumSlots> aExtraBatches;
            std::size_t numRecorded = 0;
            for ( std::size_t slot = 0; slot < kNumSlots; ++slot )
            {
                const std3DLightShadowSlots::Slot& chosen =
                    stdRenderBabylon_lightShadowSlots.slots[slot];
                if ( chosen.lightIndex < 0 || !(chosen.strength > 0.0f)
                    || (std::size_t)chosen.lightIndex >= numCandidates )
                {
                    continue;
                }

                const StdLight& light = aCandidates[chosen.lightIndex];
                const float aRdroid[3] = { light.vx, light.vy, light.vz };

                // The light's position in T and, for a real light, its world position.
                float aPostfx[3];
                stdRenderBabylon_TransformPoint(rdroidToPostfx, aRdroid, aPostfx);
                float aShader[3];
                stdRenderBabylon_TransformPoint(postfxToShader, aPostfx, aShader);

                shadow::PointLightShadowDesc& desc = aLightDescs[numRecorded];
                desc.position[0]    = aShader[0];
                desc.position[1]    = aShader[1];
                desc.position[2]    = aShader[2];
                desc.farRadius      = light.minRadius;
                desc.ignoreRadius   = kIgnoreRadius;

                // An emitter casts from the frame's characters only, the shared batch below; the
                // level's static set would wall the flame off for no light to be blocked.
                if ( (std::size_t)chosen.lightIndex < numReal )
                {
                    float aWorld[3];
                    stdRenderBabylon_TransformPoint(rdroidToWorld, aRdroid, aWorld);

                    // The level triangles near this light, transformed from world space into T.
                    std::vector<float>& aExtra =
                        stdRenderBabylon_aLightShadowExtraCasters[numRecorded];
                    aExtra.clear();
                    stdRenderBabylon_pStaticCasterGrid->query(aWorld, light.minRadius, &aExtra);
                    shadow::CasterBatch& extra = aExtraBatches[numRecorded];
                    extra.pStatic     = nullptr;
                    extra.pPositions  = aExtra.empty() ? nullptr : aExtra.data();
                    extra.numVertices = aExtra.size() / 3u;
                    extra.toView      = shadow::multiply(postfxToShader, worldToView);
                    desc.extraCasters = std::span<const shadow::CasterBatch>(&extra, 1);
                }

                ++numRecorded;
            }

            if ( numRecorded == 0u )
            {
                return;
            }

            // The maps are only made once a light actually gets a slot, so a frame with none
            // records exactly the stream without the option.
            if ( !stdRenderBabylon_EnsurePointShadowMaps() )
            {
                return;
            }

            stdRenderBabylon_pPointShadowMaps->setViewToWorld(
                shadow::multiply(viewToWorld, postfxToShader));
            if ( !stdRenderBabylon_pPointShadowMaps->record(frame,
                    std::span<const shadow::PointLightShadowDesc>(aLightDescs.data(), numRecorded),
                    aShared) )
            {
                return;
            }

            stdRenderBabylon_bLightShadowsRecorded = true;
        }

        if ( !stdRenderBabylon_bLightShadowsRecorded )
        {
            return;
        }

        Std3DLightShadowBinding binding{};
        binding.faces   = stdRenderBabylon_pPointShadowMaps->texture();
        binding.compare = stdRenderBabylon_pPointShadowMaps->compareSampler();
        if ( !stdRenderBabylon_pPointShadowMaps->uniforms(&binding.uniforms) )
        {
            return;
        }

        // The recorded slots are packed in slot order, so the record index is the shader slot.
        std::size_t recordIndex = 0;
        for ( std::size_t slot = 0; slot < kNumSlots; ++slot )
        {
            const std3DLightShadowSlots::Slot& chosen =
                stdRenderBabylon_lightShadowSlots.slots[slot];
            if ( chosen.lightIndex < 0 || !(chosen.strength > 0.0f)
                || (std::size_t)chosen.lightIndex >= numCandidates )
            {
                continue;
            }

            binding.strength[recordIndex] = chosen.strength;
            if ( (std::size_t)chosen.lightIndex < numReal
                && (std::size_t)chosen.lightIndex < STD3D_MAXLIGHTS )
            {
                binding.aLightSlot[chosen.lightIndex] = (std::uint8_t)(recordIndex + 1u);
            }
            else
            {
                binding.emitterStrength[recordIndex] = aCandidates[chosen.lightIndex].red;
            }
            ++recordIndex;
        }

        std3D_SetLightShadowBinding(&binding);
    }

    void stdRenderBabylon_CloseLightShadows()
    {
        stdRenderBabylon_pPointShadowMaps.reset();
        stdRenderBabylon_pStaticCasterGrid.reset();
        std3DLightShadowSlots::Reset(&stdRenderBabylon_lightShadowSlots);
        stdRenderBabylon_bLightShadowSlotsReady    = false;
        stdRenderBabylon_bLightShadowsSetupFailed  = false;
        stdRenderBabylon_bLightShadowsRecorded      = false;
        stdRenderBabylon_lightShadowRecordFrame     = (std::size_t)-1;
        stdRenderBabylon_lightShadowGridGeneration  = 0;
        for ( std::vector<float>& aExtra : stdRenderBabylon_aLightShadowExtraCasters )
        {
            aExtra.clear();
        }
    }
}
