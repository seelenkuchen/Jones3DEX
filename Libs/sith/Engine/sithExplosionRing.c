#include "sithExplosionRing.h"

#include <rdroid/Primitives/rdParticleEffect.h>
#include <rdroid/Primitives/rdParticleEffectDraw.h>

#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithTemplate.h>

#include <std/General/stdUtil.h>

#include <math.h>
#include <string.h>

#define SITHEXPLOSIONRING_MAXRINGS     8u
#define SITHEXPLOSIONRING_NUMPARTICLES 64u
#define SITHEXPLOSIONRING_MINRANGE     0.4f
#define SITHEXPLOSIONRING_MAXRANGE     2.0f
#define SITHEXPLOSIONRING_LIFE         0.7f

typedef struct sSithExplosionRing
{
    rdVector3 pos;
    float range;
    uint32_t seed;
    uint32_t startMsec;
    rdMaterial* pMaterial;
} SithExplosionRing;

static SithExplosionRing sithExplosionRing_aRings[SITHEXPLOSIONRING_MAXRINGS];
static size_t sithExplosionRing_numRings;
static int sithExplosionRing_aCelNums[SITHEXPLOSIONRING_NUMPARTICLES];

void J3DAPI sithExplosionRing_Add(const SithThing* pExplosion)
{
    if ( !rdParticle_IsEffectEnabled() || !pExplosion || pExplosion->type != SITH_THING_EXPLOSION )
    {
        return;
    }

    const SithExplosionInfo* pExplode = &pExplosion->thingInfo.explosionInfo;
    if ( !(pExplode->damage > 0.0f) )
    {
        return;
    }

    const float range = pExplode->range;
    if ( !isfinite(range) || range < SITHEXPLOSIONRING_MINRANGE )
    {
        return;
    }

    if ( !pExplosion->pInSector
        || (pExplosion->pInSector->flags & SITH_SECTOR_UNDERWATER) != 0 )
    {
        return;
    }

    const SithThing* pTemplate = sithTemplate_CacheFind("+imp2_dust");
    if ( !pTemplate || pTemplate->renderData.type != RD_THING_PARTICLE )
    {
        return;
    }

    const rdParticle* pParticle = pTemplate->renderData.data.pParticle;
    if ( !pParticle || !pParticle->pMaterial )
    {
        return;
    }

    size_t ringNum;
    if ( sithExplosionRing_numRings >= SITHEXPLOSIONRING_MAXRINGS )
    {
        for ( size_t i = 1; i < SITHEXPLOSIONRING_MAXRINGS; ++i )
        {
            sithExplosionRing_aRings[i - 1] = sithExplosionRing_aRings[i];
        }
        ringNum = SITHEXPLOSIONRING_MAXRINGS - 1;
    }
    else
    {
        ringNum = sithExplosionRing_numRings++;
    }

    SithExplosionRing* pRing = &sithExplosionRing_aRings[ringNum];
    pRing->pos       = pExplosion->pos;
    pRing->range     = range > SITHEXPLOSIONRING_MAXRANGE ? SITHEXPLOSIONRING_MAXRANGE : range;
    pRing->seed      = pExplosion->signature;
    pRing->startMsec = sithTime_g_msecGameTime;
    pRing->pMaterial = pParticle->pMaterial;
}

void sithExplosionRing_Clear(void)
{
    sithExplosionRing_numRings = 0;
}

void sithExplosionRing_Draw(void)
{
    if ( !rdParticle_IsEffectEnabled() )
    {
        sithExplosionRing_Clear();
        return;
    }

    const float secRenderTime = sithTime_GetRenderGameTime();
    size_t numKept = 0;
    for ( size_t i = 0; i < sithExplosionRing_numRings; ++i )
    {
        SithExplosionRing ring = sithExplosionRing_aRings[i];
        const float secAge = secRenderTime - (float)ring.startMsec * 0.001f;
        if ( !(secAge >= -0.1f && secAge < SITHEXPLOSIONRING_LIFE) )
        {
            continue;
        }

        if ( numKept != i )
        {
            sithExplosionRing_aRings[numKept] = ring;
        }
        ++numKept;

        if ( secAge < 0.0f )
        {
            continue;
        }

        const size_t numCels = ring.pMaterial ? ring.pMaterial->numCels : 0u;
        for ( size_t iCel = 0; iCel < SITHEXPLOSIONRING_NUMPARTICLES; ++iCel )
        {
            sithExplosionRing_aCelNums[iCel] = numCels != 0u
                ? (int)((iCel % 4u) % numCels)
                : 0;
        }

        rdParticle particle;
        memset(&particle, 0, sizeof(particle));
        particle.bEffect          = true;
        particle.lightningMode    = RD_LIGHTING_NONE;
        particle.numVertices      = SITHEXPLOSIONRING_NUMPARTICLES;
        particle.aVertMatCelNums  = sithExplosionRing_aCelNums;
        particle.pMaterial        = ring.pMaterial;
        particle.size             = 0.05f * ring.range;
        particle.effectSeed       = ring.seed;
        particle.secEffectAge     = secAge;
        particle.secEffectLife    = SITHEXPLOSIONRING_LIFE;
        if ( !sithExplosionRing_BuildStyle(ring.range, &particle.effectStyle) )
        {
            continue;
        }

        rdThing thing;
        memset(&thing, 0, sizeof(thing));
        thing.type           = RD_THING_PARTICLE;
        thing.data.pParticle = &particle;

        rdMatrix34 orient = {
            { 1.0f, 0.0f, 0.0f },
            { 0.0f, 1.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f },
            { 0.0f, 0.0f, 0.0f },
        };
        orient.dvec = ring.pos;
        rdParticleEffect_Draw(&thing, &orient);
    }

    sithExplosionRing_numRings = numKept;
}

size_t sithExplosionRing_GetCount(void)
{
    return sithExplosionRing_numRings;
}

bool J3DAPI sithExplosionRing_BuildStyle(float range, rdParticleStyle* pOut)
{
    if ( !pOut )
    {
        return false;
    }

    rdParticleStyle style = { 0 };
    style.motion     = RDPARTICLE_MOTION_RING;
    style.countScale = 3.0f;
    style.minRadius  = 0.0f;
    style.maxRadius  = 0.05f * range;
    style.minSpeed   = 5.0f * range;
    style.maxSpeed   = 6.5f * range;
    style.drag       = 4.0f;
    style.gravity    = 0.0f;
    style.swayRadius = 0.0f;
    style.swayRate   = 0.0f;
    style.minLife    = 0.5f;
    style.maxLife    = 1.0f;
    style.minSize    = 0.6f;
    style.maxSize    = 1.4f;
    style.maxSpin    = 0.0f;
    style.aSizeCurve[0] = 1.0f;
    style.aSizeCurve[1] = 1.0f;
    style.aSizeCurve[2] = 0.7f;
    style.aSizeCurve[3] = 0.3f;
    style.aColorCurve[0] = (rdVector4){ 1.0f, 0.95f, 0.8f, 1.0f };
    style.aColorCurve[1] = (rdVector4){ 1.0f, 0.7f, 0.35f, 0.9f };
    style.aColorCurve[2] = (rdVector4){ 1.0f, 0.4f, 0.15f, 0.5f };
    style.aColorCurve[3] = (rdVector4){ 0.6f, 0.15f, 0.05f, 0.0f };
    *pOut = style;
    return true;
}
