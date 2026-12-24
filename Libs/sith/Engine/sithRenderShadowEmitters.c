// Added: M11.4b. Collects the frame's torch shadow emitters: flames that add no light but whose shadow
// darkens the baked light where a character blocks it. Presentation only: the list is handed to the
// renderer once per frame and nothing here is read by the camera light list, the CPU lighting, the
// simulation or a savegame.
#include "sithRenderShadowEmitters.h"

#include <rdroid/Math/rdVector.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithFirelight.h>
#include <sith/Engine/sithRender.h>
#include <sith/World/sithThing.h>
#include <std/General/std3D.h>
#include <std/General/stdUtil.h>

typedef struct sSithRenderShadowEmitterModel
{
    const char* pName;
    float zOffset; // world units along the thing's up vector from its position to the flame
    float scale;   // multiplies the base strength
    bool bOpenFlame; // true for an open flame, false for a lantern or lamp behind glass or electric
} SithRenderShadowEmitterModel;

// Provenance: measured 2026-11-29 with a headless survey of every level (flame position = model centre
// for flames and lamps, near the top for the two tall torch models).
static const SithRenderShadowEmitterModel sithRenderShadowEmitters_aModels[] = {
    { "gen_torch_flame.3do",   0.0f,   1.0f,  true  },
    { "teo_bowl_flame.3do",    0.0f,   1.0f,  true  },
    { "pru_torch_fire.3do",    0.035f, 1.0f,  true  },
    { "pyr_torch.3do",         0.035f, 1.0f,  true  },
    { "vol_statue_fire.3do",   0.0f,   1.0f,  true  },
    { "pyr_kndlng_fire.3do",   0.0f,   1.0f,  true  },
    { "pyr_firebx_wall.3do",   0.0f,   0.6f,  true  },
    { "gen_lantern_lit.3do",   0.0f,   1.0f,  false },
    { "gen_sfx_lilflame.3do",  0.0f,   0.5f,  true  },
    { "shs_lamp_chain_lit.3do", 0.0f,  1.0f,  false },
    { "shs_lamp_hang_lit.3do", 0.0f,   1.0f,  false },
    { "shs_crnr_lamp.3do",     0.0f,   1.0f,  false },
    { "sol_lamp_hang.3do",     0.0f,   1.0f,  false },
    { "bab_lamp_hang.3do",     0.0f,   1.0f,  false },
    { "sea_lamp_desk.3do",     0.0f,   1.0f,  false },
};

static StdShadowEmitter sithRenderShadowEmitters_aEmitters[STD3D_MAXSHADOWEMITTERS];
// Added: M11.4b. The squared distance from the camera eye to each stored emitter, so a full list keeps
// the nearest flames and a new flame can replace the farthest one.
static float sithRenderShadowEmitters_aDistanceSq[STD3D_MAXSHADOWEMITTERS];
static size_t sithRenderShadowEmitters_numEmitters;

bool sithRenderShadowEmitters_FindModel(const char* pModelName, float* pZOffset, float* pScale)
{
    if ( !pModelName )
    {
        return false;
    }

    for ( size_t i = 0; i < STD_ARRAYLEN(sithRenderShadowEmitters_aModels); ++i )
    {
        const SithRenderShadowEmitterModel* pModel = &sithRenderShadowEmitters_aModels[i];
        if ( stdUtil_StrCmp(pModel->pName, pModelName) == 0 )
        {
            if ( pZOffset )
            {
                *pZOffset = pModel->zOffset;
            }
            if ( pScale )
            {
                *pScale = pModel->scale;
            }
            return true;
        }
    }

    return false;
}

bool sithRenderShadowEmitters_IsOpenFlame(const char* pModelName)
{
    if ( !pModelName )
    {
        return false;
    }

    for ( size_t i = 0; i < STD_ARRAYLEN(sithRenderShadowEmitters_aModels); ++i )
    {
        const SithRenderShadowEmitterModel* pModel = &sithRenderShadowEmitters_aModels[i];
        if ( stdUtil_StrCmp(pModel->pName, pModelName) == 0 )
        {
            return pModel->bOpenFlame;
        }
    }

    return false;
}

void sithRenderShadowEmitters_Begin(void)
{
    sithRenderShadowEmitters_numEmitters = 0;
}

void sithRenderShadowEmitters_AddThing(const SithThing* pThing)
{
    if ( !pThing
        || (pThing->flags & (SITH_TF_DISABLED | SITH_TF_INVISIBLE | SITH_TF_DESTROYED)) != 0
        || pThing->renderData.type != RD_THING_MODEL3
        || !pThing->renderData.data.pModel3 )
    {
        return;
    }

    // A thing that already emits a dynamic light is lit by the light path; skip it here so a flame
    // never both lights and darkens. This is the same test sithRender_CollectThingLights uses.
    if ( (pThing->flags & SITH_TF_EMITLIGHT) != 0
        && !rdVector_IsZero3((const rdVector3*)&pThing->light.color)
        && SITHRENDER_ISDYNAMICLIGHT(pThing->light.color.alpha) )
    {
        return;
    }

    float zOffset;
    float scale;
    if ( !sithRenderShadowEmitters_FindModel(pThing->renderData.data.pModel3->aName, &zOffset, &scale) )
    {
        return;
    }

    rdVector3 offset;
    rdVector_Scale3(&offset, &pThing->orient.uvec, zOffset);

    StdShadowEmitter emitter;
    emitter.x        = pThing->pos.x + offset.x;
    emitter.y        = pThing->pos.y + offset.y;
    emitter.z        = pThing->pos.z + offset.z;
    emitter.reach    = SITHRENDERSHADOWEMITTERS_REACH;
    emitter.strength = SITHRENDERSHADOWEMITTERS_STRENGTH * scale;

    // Added: open flames without a dynamic light flicker their emitter position and strength.
    sithFirelight_ApplyEmitter(pThing, &emitter);

    // Added: M11.4b. The renderer only shadows flames near the focus, so a flame farther from the eye
    // than the shadow distance plus its reach is never chosen; drop it here. With no camera there is
    // no eye to measure from, so the distance test is skipped.
    float distanceSq = 0.0f;
    const SithCamera* pCamera = sithCamera_g_pCurCamera;
    if ( pCamera )
    {
        const float dx = emitter.x - pCamera->lookPos.x;
        const float dy = emitter.y - pCamera->lookPos.y;
        const float dz = emitter.z - pCamera->lookPos.z;
        distanceSq = dx * dx + dy * dy + dz * dz;

        const float maxDistance = SITHRENDERSHADOWEMITTERS_MAXDISTANCE + emitter.reach;
        if ( distanceSq > maxDistance * maxDistance )
        {
            return;
        }
    }

    if ( sithRenderShadowEmitters_numEmitters < STD3D_MAXSHADOWEMITTERS )
    {
        sithRenderShadowEmitters_aEmitters[sithRenderShadowEmitters_numEmitters]   = emitter;
        sithRenderShadowEmitters_aDistanceSq[sithRenderShadowEmitters_numEmitters] = distanceSq;
        ++sithRenderShadowEmitters_numEmitters;
        return;
    }

    // The list is full: keep the nearer flame by replacing the farthest stored one. Without an eye
    // there is no ranking, so the new flame is dropped.
    if ( !pCamera )
    {
        return;
    }

    size_t farthest = 0;
    for ( size_t i = 1; i < sithRenderShadowEmitters_numEmitters; ++i )
    {
        if ( sithRenderShadowEmitters_aDistanceSq[i] > sithRenderShadowEmitters_aDistanceSq[farthest] )
        {
            farthest = i;
        }
    }

    if ( distanceSq < sithRenderShadowEmitters_aDistanceSq[farthest] )
    {
        sithRenderShadowEmitters_aEmitters[farthest]   = emitter;
        sithRenderShadowEmitters_aDistanceSq[farthest] = distanceSq;
    }
}

void sithRenderShadowEmitters_AddWorldThings(const SithWorld* pWorld)
{
    // Added: M11.4b. A flame just outside the view still shadows into it, so emitters come from every
    // thing near the camera, not only the drawn ones. AddThing filters models, flags, lights, the model
    // table and the distance to the camera.
    if ( !pWorld )
    {
        return;
    }

    for ( size_t i = 0; i < pWorld->numThings; ++i )
    {
        const SithThing* pThing = &pWorld->aThings[i];
        if ( pThing->type != SITH_THING_FREE )
        {
            sithRenderShadowEmitters_AddThing(pThing);
        }
    }
}

void sithRenderShadowEmitters_End(void)
{
    std3D_SetShadowEmitters(sithRenderShadowEmitters_aEmitters, sithRenderShadowEmitters_numEmitters);
}
