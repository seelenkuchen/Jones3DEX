// Added: minecar lamps that react to speed; see sithMineCarLamps.h.
//
// Presentation only. The factors are a pure function of the car's signature, its speed and the
// render game time: a straight ramp from rest to top speed, plus smooth value noise that fades in
// near top speed.
#include "sithMineCarLamps.h"

#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdVector.h>
#include <sith/Engine/sithFirelight.h>
#include <sith/Gameplay/sithTime.h>
#include <std/General/stdMath.h>
#include <std/General/stdUtil.h>

#include <math.h>

// level = speed * SPEEDSCALE, clamped to 0..1; full level is reached at about 0.89 units per second.
#define SITHMINECARLAMPS_SPEEDSCALE 1.12f

// Factors at rest and at full level.
#define SITHMINECARLAMPS_HEADBRIGHTNESS_REST 0.7f
#define SITHMINECARLAMPS_HEADBRIGHTNESS_TOP  1.7f
#define SITHMINECARLAMPS_HEADRADIUS_REST     0.85f
#define SITHMINECARLAMPS_HEADRADIUS_TOP      1.5f
#define SITHMINECARLAMPS_REARBRIGHTNESS_REST 0.7f
#define SITHMINECARLAMPS_REARBRIGHTNESS_TOP  1.0f
#define SITHMINECARLAMPS_REARRADIUS_REST     1.0f
#define SITHMINECARLAMPS_REARRADIUS_TOP      3.0f
#define SITHMINECARLAMPS_REARHEAT_TOP        0.15f // the rear light has no heat at rest

// Flicker: starts at this level and grows to these shares of the brightness at full level.
// The shares stay below 1, so the flicker never turns a factor negative.
#define SITHMINECARLAMPS_FLICKERLEVEL 0.82f
#define SITHMINECARLAMPS_HEADFLICKER  0.08f
#define SITHMINECARLAMPS_REARFLICKER  0.25f

// Flicker noise: two rates in Hz, whose weights add up to 1. The layers are not used by
// sithFirelight or sithFirelightFlame.
#define SITHMINECARLAMPS_SLOWRATE   5.3
#define SITHMINECARLAMPS_SLOWWEIGHT 0.6
#define SITHMINECARLAMPS_FASTRATE   12.1
#define SITHMINECARLAMPS_FASTWEIGHT 0.4
#define SITHMINECARLAMPS_HEADLAYER  40u // and the next one
#define SITHMINECARLAMPS_REARLAYER  42u // and the next one

static bool sithMineCarLamps_bEnabled = false;

static float sithMineCarLamps_Lerp(float rest, float top, float level)
{
    return rest + (top - rest) * level;
}

// Smooth noise in -1..1.
static float sithMineCarLamps_Noise(uint32_t seed, uint32_t layer, float secTime)
{
    return (float)(SITHMINECARLAMPS_SLOWWEIGHT
            * sithFirelight_ValueNoise(seed, layer, secTime, SITHMINECARLAMPS_SLOWRATE)
        + SITHMINECARLAMPS_FASTWEIGHT
            * sithFirelight_ValueNoise(seed, layer + 1u, secTime, SITHMINECARLAMPS_FASTRATE));
}

static void sithMineCarLamps_EvaluateCar(const SithThing* pCar, SithMineCarLampFactors* pOut)
{
    sithMineCarLamps_Evaluate(pCar->signature, rdVector_Len3(&pCar->moveInfo.physics.velocity),
        sithTime_GetRenderGameTime(), pOut);
}

static void sithMineCarLamps_ScaleLight(rdLight* pLight, float brightness, float radius)
{
    pLight->color.red   *= brightness;
    pLight->color.green *= brightness;
    pLight->color.blue  *= brightness;
    pLight->minRadius   *= radius;
    pLight->maxRadius   *= radius;
}

void J3DAPI sithMineCarLamps_SetEnabled(bool bEnabled)
{
    sithMineCarLamps_bEnabled = bEnabled;
}

bool J3DAPI sithMineCarLamps_IsEnabled(void)
{
    return sithMineCarLamps_bEnabled;
}

void J3DAPI sithMineCarLamps_Evaluate(uint32_t seed, float speed, float secTime, SithMineCarLampFactors* pOut)
{
    if ( !pOut )
    {
        return;
    }

    pOut->headBrightness = 1.0f;
    pOut->headRadius     = 1.0f;
    pOut->rearBrightness = 1.0f;
    pOut->rearRadius     = 1.0f;
    pOut->rearHeat       = 0.0f;

    if ( !isfinite(speed) || !isfinite(secTime) )
    {
        return;
    }

    float level = fabsf(speed) * SITHMINECARLAMPS_SPEEDSCALE;
    level       = STDMATH_CLAMP(level, 0.0f, 1.0f);

    pOut->headBrightness = sithMineCarLamps_Lerp(SITHMINECARLAMPS_HEADBRIGHTNESS_REST,
        SITHMINECARLAMPS_HEADBRIGHTNESS_TOP, level);
    pOut->headRadius = sithMineCarLamps_Lerp(SITHMINECARLAMPS_HEADRADIUS_REST,
        SITHMINECARLAMPS_HEADRADIUS_TOP, level);
    pOut->rearBrightness = sithMineCarLamps_Lerp(SITHMINECARLAMPS_REARBRIGHTNESS_REST,
        SITHMINECARLAMPS_REARBRIGHTNESS_TOP, level);
    pOut->rearRadius = sithMineCarLamps_Lerp(SITHMINECARLAMPS_REARRADIUS_REST,
        SITHMINECARLAMPS_REARRADIUS_TOP, level);
    pOut->rearHeat = SITHMINECARLAMPS_REARHEAT_TOP * level;

    if ( level > SITHMINECARLAMPS_FLICKERLEVEL )
    {
        // Fades in from nothing, so crossing the level never shows as a jump.
        const float ramp = (level - SITHMINECARLAMPS_FLICKERLEVEL) / (1.0f - SITHMINECARLAMPS_FLICKERLEVEL);
        pOut->headBrightness *= 1.0f + SITHMINECARLAMPS_HEADFLICKER * ramp
            * sithMineCarLamps_Noise(seed, SITHMINECARLAMPS_HEADLAYER, secTime);
        pOut->rearBrightness *= 1.0f + SITHMINECARLAMPS_REARFLICKER * ramp
            * sithMineCarLamps_Noise(seed, SITHMINECARLAMPS_REARLAYER, secTime);
    }
}

bool J3DAPI sithMineCarLamps_IsMineCar(const SithThing* pThing)
{
    // The physics info shares its memory with the path info, so the move type comes first; the
    // user block is a union as well and holds a minecar only with the minecar physics.
    if ( !pThing
        || pThing->type == SITH_THING_FREE
        || pThing->moveType != SITH_MT_PHYSICS
        || (pThing->moveInfo.physics.flags & SITH_PF_MINECAR) == 0
        || !pThing->userblock.pMinecar )
    {
        return false;
    }

    return pThing->userblock.pMinecar->type == SITHMINECAR_PLAYER
        || pThing->userblock.pMinecar->type == SITHMINECAR_MINECAR_AI;
}

const SithThing* J3DAPI sithMineCarLamps_GetRearLightCar(const SithThing* pThing)
{
    // Attached to a surface, the same pointer is not a thing.
    if ( !pThing || (pThing->attach.flags & SITH_ATTACH_THING) == 0 )
    {
        return NULL;
    }

    const SithThing* pCar = pThing->attach.attachedToStructure.pThingAttached;
    if ( !sithMineCarLamps_IsMineCar(pCar) )
    {
        return NULL;
    }

    const SithVehicleLights* pLights = &pCar->userblock.pMinecar->state.lights;
    for ( size_t i = 0; i < pLights->numRearLights && i < STD_ARRAYLEN(pLights->aRearLights); ++i )
    {
        if ( pLights->aRearLights[i].pLightThing == pThing )
        {
            return pCar;
        }
    }

    return NULL;
}

void J3DAPI sithMineCarLamps_ApplyHeadLight(const SithThing* pThing, rdLight* pLight)
{
    if ( !sithMineCarLamps_bEnabled || !pLight || !sithMineCarLamps_IsMineCar(pThing) )
    {
        return;
    }

    SithMineCarLampFactors factors;
    sithMineCarLamps_EvaluateCar(pThing, &factors);
    sithMineCarLamps_ScaleLight(pLight, factors.headBrightness, factors.headRadius);
}

void J3DAPI sithMineCarLamps_ApplyRearLight(const SithThing* pThing, rdLight* pLight)
{
    if ( !sithMineCarLamps_bEnabled || !pLight )
    {
        return;
    }

    const SithThing* pCar = sithMineCarLamps_GetRearLightCar(pThing);
    if ( !pCar )
    {
        return;
    }

    SithMineCarLampFactors factors;
    sithMineCarLamps_EvaluateCar(pCar, &factors);
    sithMineCarLamps_ScaleLight(pLight, factors.rearBrightness,
        rdGetPerPixelLighting() ? factors.rearRadius : 1.0f);

    // A hotter lamp is less purely red; a light that already has more green or blue keeps it.
    const float heat    = pLight->color.red * factors.rearHeat;
    pLight->color.green = J3DMAX(pLight->color.green, heat);
    pLight->color.blue  = J3DMAX(pLight->color.blue, heat);
}
