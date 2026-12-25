// Added: presentation-only flame motion and glow pulse for the lighter; see sithFirelightFlame.h.
//
// The lighter's hand models have two crossed flame quads with the material ziflame4_01.mat. Their
// draw-only pose stretches and leans the quads, and the glow sprite's draw-only scale pulses, both
// from the same signature and render game time as the light flicker. Nothing in the thing, mesh,
// sprite or simulation is changed.
#include "sithFirelightFlame.h"

#include <rdroid/Primitives/rdModel3Flame.h>
#include <rdroid/Primitives/rdSprite.h>
#include <sith/Engine/sithFirelight.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWorld.h>

#include <math.h>
#include <string.h>

#define SITHFIRELIGHTFLAME_MATERIAL "ziflame4_01.mat"

static double sithFirelightFlame_Clamp(double value, double minValue, double maxValue)
{
    if ( value < minValue )
    {
        return minValue;
    }
    if ( value > maxValue )
    {
        return maxValue;
    }
    return value;
}

void J3DAPI sithFirelightFlame_Evaluate(uint32_t seed, float secTime, SithFirelightFlame* pOut)
{
    if ( !pOut )
    {
        return;
    }

    const double t = (double)secTime;
    SithFirelightFlicker light;
    sithFirelight_Evaluate(seed, secTime, &light);
    const double brightness = (double)light.brightness;

    const double height = sithFirelightFlame_Clamp(
        1.0 + 2.2 * (brightness - 1.0)
            + 0.24 * sithFirelight_ValueNoise(seed, 30u, t, 9.0),
        0.45, 1.3);
    const double width = 1.0 + 0.3 * (1.0 - height);
    const double leanX = 0.0022 * (0.7 * sithFirelight_ValueNoise(seed, 31u, t, 2.3)
        + 0.5 * sithFirelight_ValueNoise(seed, 33u, t, 7.0));
    const double leanZ = 0.0022 * (0.7 * sithFirelight_ValueNoise(seed, 32u, t, 2.3)
        + 0.5 * sithFirelight_ValueNoise(seed, 34u, t, 7.0));
    const double glowScale = 1.0 + 1.2 * (brightness - 1.0);

    memset(pOut, 0, sizeof(*pOut));
    pOut->height    = (float)height;
    pOut->width     = (float)width;
    pOut->leanX     = (float)leanX;
    pOut->leanZ     = (float)leanZ;
    pOut->glowScale = (float)glowScale;
}

void J3DAPI sithFirelightFlame_BeginDraw(const SithThing* pThing)
{
    if ( !sithFirelight_IsEnabled() || !pThing )
    {
        return;
    }

    rdModel3Flame_SetPose(NULL);
    rdSprite_SetDrawScale(1.0f);

    if ( pThing->type == SITH_THING_SPRITE )
    {
        if ( sithFirelight_IsFlame(pThing) )
        {
            SithFirelightFlame flame;
            sithFirelightFlame_Evaluate(pThing->signature, sithTime_GetRenderGameTime(),
                &flame);
            rdSprite_SetDrawScale(flame.glowScale);
        }
        return;
    }

    if ( pThing->type != SITH_THING_PLAYER )
    {
        return;
    }

    const SithWorld* pWorld = sithWorld_g_pCurrentWorld;
    if ( !pWorld || !pWorld->aThings )
    {
        return;
    }

    for ( size_t i = 0; i < pWorld->numThings; ++i )
    {
        const SithThing* pOther = &pWorld->aThings[i];
        if ( pOther->type != SITH_THING_SPRITE
            || pOther->thingInfo.spriteInfo.pThingMeshAttached != pThing
            || !sithFirelight_IsFlame(pOther) )
        {
            continue;
        }

        SithFirelightFlame flame;
        sithFirelightFlame_Evaluate(pOther->signature, sithTime_GetRenderGameTime(), &flame);

        rdModel3FlamePose pose;
        pose.pMaterialName = SITHFIRELIGHTFLAME_MATERIAL;
        pose.height        = flame.height;
        pose.width         = flame.width;
        pose.leanX         = flame.leanX;
        pose.leanZ         = flame.leanZ;
        rdModel3Flame_SetPose(&pose);
        return;
    }
}

void sithFirelightFlame_EndDraw(void)
{
    rdModel3Flame_SetPose(NULL);
    rdSprite_SetDrawScale(1.0f);
}
