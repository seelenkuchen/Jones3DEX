// Added: realistic flicker for the lighter and open flames; see sithFirelight.h.
//
// Presentation only. The flicker is a pure function of the thing's signature and the render game
// time: smooth value noise at three rates for brightness, a raised-cosine gutter now and then in
// 2.5 s windows, a redder tint when dimmer, a slightly changing reach and a tiny position offset so
// the point-shadow maps move and the shadows breathe.
#include "sithFirelight.h"

#include <rdroid/Math/rdVector.h>
#include <sith/Engine/sithRenderShadowEmitters.h>
#include <sith/Gameplay/sithTime.h>

#include <math.h>
#include <stdint.h>
#include <string.h>

#define SITHFIRELIGHT_FLAME_TEMPLATE "zippo_glow"

#define SITHFIRELIGHT_PI 3.14159265358979323846

static bool sithFirelight_bEnabled = false;

// Full 64-bit avalanche mixer (SplitMix64 finalizer).
static uint64_t sithFirelight_Mix64(uint64_t x)
{
    x += 0x9E3779B97F4A7C15ULL;
    x  = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x  = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

// Hashes (seed, layer, lattice index) to 64 bits. The seed is fully mixed first, then combined
// with the layer and the lattice point, so nearby seeds are independent rather than shifted copies.
static uint64_t sithFirelight_Hash(uint32_t seed, uint32_t layer, int64_t index)
{
    uint64_t h = sithFirelight_Mix64((uint64_t)seed ^ 0xA0761D6478BD642FULL);
    h = sithFirelight_Mix64(h ^ ((uint64_t)layer * 0xE7037ED1A0B428DBULL));
    h = sithFirelight_Mix64(h ^ ((uint64_t)index * 0x8EBC6AF09C88C6E3ULL));
    return h;
}

// Uniform in [0, 1) from the top 53 bits.
static double sithFirelight_HashUnit(uint64_t h)
{
    return (double)(h >> 11) * (1.0 / 9007199254740992.0);
}

static double sithFirelight_HashSigned(uint64_t h)
{
    return sithFirelight_HashUnit(h) * 2.0 - 1.0;
}

// Smooth value noise in -1..1. The lattice is done in double and a 64-bit signed index so it stays
// exact well past ten hours of game time.
static double sithFirelight_ValueNoise(uint32_t seed, uint32_t layer, double secTime, double rate)
{
    const double pos = secTime * rate;
    const double floored = floor(pos);
    const int64_t index = (int64_t)floored;
    const double frac = pos - floored;
    const double s = frac * frac * (3.0 - 2.0 * frac);

    const double v0 = sithFirelight_HashSigned(sithFirelight_Hash(seed, layer, index));
    const double v1 = sithFirelight_HashSigned(sithFirelight_Hash(seed, layer, index + 1));
    return v0 + (v1 - v0) * s;
}

// A gutter now and then: time is cut in 2.5 s windows, about a third of them sink by 0.15..0.3 for
// 0.25..0.5 s with a smooth start and end, wholly inside the window.
static double sithFirelight_Dip(uint32_t seed, double secTime)
{
    const double windowLength = 2.5;
    const double windowPos = floor(secTime / windowLength);
    const int64_t window = (int64_t)windowPos;

    if ( sithFirelight_HashUnit(sithFirelight_Hash(seed, 20u, window)) >= 1.0 / 3.0 )
    {
        return 0.0;
    }

    const double depth = 0.15
        + 0.15 * sithFirelight_HashUnit(sithFirelight_Hash(seed, 21u, window));
    const double duration = 0.25
        + 0.25 * sithFirelight_HashUnit(sithFirelight_Hash(seed, 22u, window));
    const double maxStart = windowLength - duration;
    const double start = windowPos * windowLength
        + maxStart * sithFirelight_HashUnit(sithFirelight_Hash(seed, 23u, window));

    if ( secTime < start || secTime > start + duration )
    {
        return 0.0;
    }

    const double u = (secTime - start) / duration;
    const double s = sin(SITHFIRELIGHT_PI * u);
    return depth * s * s;
}

void J3DAPI sithFirelight_SetEnabled(bool bEnabled)
{
    sithFirelight_bEnabled = bEnabled;
}

bool J3DAPI sithFirelight_IsEnabled(void)
{
    return sithFirelight_bEnabled;
}

void J3DAPI sithFirelight_Evaluate(uint32_t seed, float secTime, SithFirelightFlicker* pOut)
{
    if ( !pOut )
    {
        return;
    }

    const double t = (double)secTime;
    memset(pOut, 0, sizeof(*pOut));

    double brightness = 1.0
        + 0.07 * sithFirelight_ValueNoise(seed, 1u, t, 1.3)
        + 0.05 * sithFirelight_ValueNoise(seed, 2u, t, 4.1)
        + 0.03 * sithFirelight_ValueNoise(seed, 3u, t, 9.7)
        - sithFirelight_Dip(seed, t);
    if ( brightness < 0.6 )
    {
        brightness = 0.6;
    }
    else if ( brightness > 1.12 )
    {
        brightness = 1.12;
    }

    const double dim = brightness < 1.0 ? 1.0 - brightness : 0.0;
    const double red = 1.0;
    const double green = 1.0 - 0.35 * dim;
    const double blue = 1.0 - 0.8 * dim;

    const double radius = 1.0 + 0.35 * (brightness - 1.0);

    double offsetX = 0.002 * sithFirelight_ValueNoise(seed, 10u, t, 3.1);
    double offsetY = 0.002 * sithFirelight_ValueNoise(seed, 11u, t, 3.1);
    double offsetZ = 0.002 * sithFirelight_ValueNoise(seed, 12u, t, 3.1);
    const double lengthSq = offsetX * offsetX + offsetY * offsetY + offsetZ * offsetZ;
    const double maxLength = 0.003;
    if ( lengthSq > maxLength * maxLength )
    {
        const double scale = maxLength / sqrt(lengthSq);
        offsetX *= scale;
        offsetY *= scale;
        offsetZ *= scale;
    }

    pOut->brightness = (float)brightness;
    pOut->tint.x     = (float)red;
    pOut->tint.y     = (float)green;
    pOut->tint.z     = (float)blue;
    pOut->radius     = (float)radius;
    pOut->offset.x   = (float)offsetX;
    pOut->offset.y   = (float)offsetY;
    pOut->offset.z   = (float)offsetZ;
}

bool J3DAPI sithFirelight_IsFlame(const SithThing* pThing)
{
    if ( !pThing )
    {
        return false;
    }

    const char* pName = pThing->pTemplate ? pThing->pTemplate->aName : pThing->aName;
    if ( pName && streqi(pName, SITHFIRELIGHT_FLAME_TEMPLATE) )
    {
        return true;
    }

    if ( pThing->renderData.type == RD_THING_MODEL3 && pThing->renderData.data.pModel3 )
    {
        return sithRenderShadowEmitters_IsOpenFlame(pThing->renderData.data.pModel3->aName);
    }

    return false;
}

void J3DAPI sithFirelight_Apply(const SithThing* pThing, rdLight* pLight, rdVector3* pPos)
{
    if ( !sithFirelight_bEnabled || !pLight || !pPos || !sithFirelight_IsFlame(pThing) )
    {
        return;
    }

    SithFirelightFlicker flicker;
    sithFirelight_Evaluate(pThing->signature, sithTime_GetRenderGameTime(), &flicker);

    pLight->color.red   *= flicker.brightness * flicker.tint.x;
    pLight->color.green *= flicker.brightness * flicker.tint.y;
    pLight->color.blue  *= flicker.brightness * flicker.tint.z;
    pLight->minRadius   *= flicker.radius;
    pLight->maxRadius   *= flicker.radius;

    pPos->x += flicker.offset.x;
    pPos->y += flicker.offset.y;
    pPos->z += flicker.offset.z;
}

void J3DAPI sithFirelight_ApplyEmitter(const SithThing* pThing, StdShadowEmitter* pEmitter)
{
    if ( !sithFirelight_bEnabled || !pEmitter || !sithFirelight_IsFlame(pThing) )
    {
        return;
    }

    SithFirelightFlicker flicker;
    sithFirelight_Evaluate(pThing->signature, sithTime_GetRenderGameTime(), &flicker);

    pEmitter->x += flicker.offset.x * 2.0f;
    pEmitter->y += flicker.offset.y * 2.0f;
    pEmitter->z += flicker.offset.z * 2.0f;

    float maxStrength = pEmitter->strength * 1.12f;
    if ( maxStrength < 0.0f )
    {
        maxStrength = 0.0f;
    }
    else if ( maxStrength > 1.0f )
    {
        maxStrength = 1.0f;
    }

    float strength = pEmitter->strength * flicker.brightness;
    if ( strength < 0.0f )
    {
        strength = 0.0f;
    }
    else if ( strength > maxStrength )
    {
        strength = maxStrength;
    }
    pEmitter->strength = strength;
}
