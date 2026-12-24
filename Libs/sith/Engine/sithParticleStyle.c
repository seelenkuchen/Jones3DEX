#include "sithParticleStyle.h"

#include <std/General/stdUtil.h>

typedef struct sSithParticleStyleEntry
{
    const char* pName;
    rdParticleStyle style;
} SithParticleStyleEntry;

#define SITH_PARTICLE_STYLE_SNOW { \
    .motion     = RDPARTICLE_MOTION_DRIFT, \
    .countScale = 4.0f, \
    .minRadius  = 0.0f, \
    .maxRadius  = 1.0f, \
    .minSpeed   = 0.0f, \
    .maxSpeed   = 0.0f, \
    .drag       = 0.0f, \
    .gravity    = 0.0f, \
    .swayRadius = 0.03f, \
    .swayRate   = 0.2f, \
    .minLife    = 0.7f, \
    .maxLife    = 1.0f, \
    .minSize    = 0.6f, \
    .maxSize    = 1.6f, \
    .aSizeCurve = { 1.0f, 1.0f, 1.0f, 1.0f }, \
    .aColorCurve = { \
        { 1.0f, 1.0f, 1.0f, 0.0f }, \
        { 1.0f, 1.0f, 1.0f, 1.0f }, \
        { 1.0f, 1.0f, 1.0f, 1.0f }, \
        { 1.0f, 1.0f, 1.0f, 0.0f }, \
    } \
}

static const SithParticleStyleEntry sithParticleStyle_aEntries[] = {
    { "snow",      SITH_PARTICLE_STYLE_SNOW },
    { "skitoSnow", SITH_PARTICLE_STYLE_SNOW },
    { "timSnow",   SITH_PARTICLE_STYLE_SNOW },
};

bool J3DAPI sithParticleStyle_Build(const char* pTemplateName, const SithParticleInfo* pInfo, rdParticleStyle* pOut)
{
    if ( !pTemplateName || !pInfo || !pOut )
    {
        return false;
    }

    for ( size_t i = 0; i < STD_ARRAYLEN(sithParticleStyle_aEntries); ++i )
    {
        const SithParticleStyleEntry* pEntry = &sithParticleStyle_aEntries[i];
        if ( !streqi(pTemplateName, pEntry->pName) )
        {
            continue;
        }

        rdParticleStyle style = pEntry->style;
        style.minRadius *= pInfo->maxRadius;
        style.maxRadius *= pInfo->maxRadius;
        *pOut = style;
        return true;
    }

    return false;
}
