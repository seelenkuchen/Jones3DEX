#include "sithParticleStyle.h"

#include <std/General/stdUtil.h>

typedef struct sSithParticleStyleEntry
{
    const char* pName;
    const rdParticleStyle* pStyle;
} SithParticleStyleEntry;

static const rdParticleStyle sithParticleStyle_Snow = {
    .motion     = RDPARTICLE_MOTION_DRIFT,
    .countScale = 16.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.0f,
    .maxSpeed   = 0.0f,
    .drag       = 0.0f,
    .gravity    = 0.0f,
    .swayRadius = 0.03f,
    .swayRate   = 0.2f,
    .minLife    = 0.7f,
    .maxLife    = 1.0f,
    .minSize    = 1.2f,
    .maxSize    = 3.0f,
    .maxSpin    = 0.0f,
    .nearBox    = 2.0f, // Added: near-field wrap box for the river snow
    .aSizeCurve = { 1.0f, 1.0f, 1.0f, 1.0f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 0.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_SparkHot = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.5f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.25f,
    .maxSpeed   = 1.2f,
    .drag       = 2.0f,
    .gravity    = 1.5f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.4f,
    .maxLife    = 1.0f,
    .minSize    = 0.5f,
    .maxSize    = 1.2f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 0.9f, 0.6f, 0.2f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 0.85f, 0.5f, 1.0f },
        { 1.0f, 0.5f, 0.2f, 0.9f },
        { 0.7f, 0.15f, 0.05f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_SparkCold = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.5f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.25f,
    .maxSpeed   = 1.2f,
    .drag       = 2.0f,
    .gravity    = 1.5f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.4f,
    .maxLife    = 1.0f,
    .minSize    = 0.5f,
    .maxSize    = 1.2f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 0.9f, 0.6f, 0.2f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 0.8f, 0.9f, 1.0f, 1.0f },
        { 0.5f, 0.65f, 1.0f, 0.9f },
        { 0.25f, 0.3f, 0.8f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Ember = {
    .motion     = RDPARTICLE_MOTION_DRIFT,
    .countScale = 1.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.0f,
    .maxSpeed   = 0.0f,
    .drag       = 0.0f,
    .gravity    = 0.0f,
    .swayRadius = 0.012f,
    .swayRate   = 0.8f,
    .minLife    = 1.0f,
    .maxLife    = 1.0f,
    .minSize    = 0.8f,
    .maxSize    = 1.2f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 1.0f, 0.8f, 0.4f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 0.85f, 0.5f, 1.0f },
        { 1.0f, 0.5f, 0.2f, 0.9f },
        { 0.7f, 0.15f, 0.05f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Plume = {
    .motion     = RDPARTICLE_MOTION_DRIFT,
    .countScale = 1.5f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.0f,
    .maxSpeed   = 0.0f,
    .drag       = 0.0f,
    .gravity    = -0.03f,
    .swayRadius = 0.02f,
    .swayRate   = 0.5f,
    .minLife    = 0.5f,
    .maxLife    = 1.0f,
    .minSize    = 0.6f,
    .maxSize    = 1.4f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 1.0f, 0.8f, 0.4f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 0.0f },
        { 1.0f, 0.85f, 0.5f, 1.0f },
        { 1.0f, 0.5f, 0.2f, 0.8f },
        { 0.7f, 0.15f, 0.05f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Spray = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 2.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.3f,
    .maxSpeed   = 1.15f,
    .drag       = 0.8f,
    .gravity    = 2.5f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.5f,
    .maxLife    = 1.0f,
    .minSize    = 0.6f,
    .maxSize    = 1.5f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 0.7f, 1.0f, 1.2f, 1.3f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 0.8f },
        { 1.0f, 1.0f, 1.0f, 0.8f },
        { 1.0f, 1.0f, 1.0f, 0.5f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_SprayFine = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.3f,
    .maxSpeed   = 1.15f,
    .drag       = 0.8f,
    .gravity    = 2.5f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.5f,
    .maxLife    = 1.0f,
    .minSize    = 0.6f,
    .maxSize    = 1.5f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 0.7f, 1.0f, 1.2f, 1.3f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 0.8f },
        { 1.0f, 1.0f, 1.0f, 0.8f },
        { 1.0f, 1.0f, 1.0f, 0.5f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Mist = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.3f,
    .maxSpeed   = 1.2f,
    .drag       = 3.0f,
    .gravity    = 0.3f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.6f,
    .maxLife    = 1.0f,
    .minSize    = 2.0f,
    .maxSize    = 4.5f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 0.6f, 1.0f, 1.5f, 2.0f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 0.4f },
        { 1.0f, 1.0f, 1.0f, 0.4f },
        { 1.0f, 1.0f, 1.0f, 0.25f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Bubble = {
    .motion     = RDPARTICLE_MOTION_DRIFT,
    .countScale = 1.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.0f,
    .maxSpeed   = 0.0f,
    .drag       = 0.0f,
    .gravity    = 0.0f,
    .swayRadius = 0.008f,
    .swayRate   = 1.0f,
    .minLife    = 0.6f,
    .maxLife    = 1.0f,
    .minSize    = 0.6f,
    .maxSize    = 1.3f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 0.6f, 1.0f, 1.0f, 1.0f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 0.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Dust = {
    .motion     = RDPARTICLE_MOTION_DRIFT,
    .countScale = 2.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.15f,
    .minSpeed   = 0.0f,
    .maxSpeed   = 0.0f,
    .drag       = 0.0f,
    .gravity    = 0.02f,
    .swayRadius = 0.03f,
    .swayRate   = 0.3f,
    .minLife    = 0.5f,
    .maxLife    = 1.0f,
    .minSize    = 2.0f,
    .maxSize    = 5.0f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 0.6f, 1.0f, 1.5f, 2.0f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 0.5f },
        { 1.0f, 1.0f, 1.0f, 0.45f },
        { 1.0f, 1.0f, 1.0f, 0.25f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Shards = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.3f,
    .maxSpeed   = 1.0f,
    .drag       = 1.0f,
    .gravity    = 3.0f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.7f,
    .maxLife    = 1.0f,
    .minSize    = 0.7f,
    .maxSize    = 1.2f,
    .maxSpin    = 2.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 1.0f, 1.0f, 1.0f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Leaves = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.3f,
    .maxSpeed   = 1.0f,
    .drag       = 2.5f,
    .gravity    = 0.6f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.7f,
    .maxLife    = 1.0f,
    .minSize    = 0.7f,
    .maxSize    = 1.2f,
    .maxSpin    = 0.8f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 1.0f, 1.0f, 1.0f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Magic = {
    .motion     = RDPARTICLE_MOTION_DRIFT,
    .countScale = 2.0f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.0f,
    .maxSpeed   = 0.0f,
    .drag       = 0.0f,
    .gravity    = -0.02f,
    .swayRadius = 0.01f,
    .swayRate   = 1.2f,
    .minLife    = 0.5f,
    .maxLife    = 1.0f,
    .minSize    = 0.5f,
    .maxSize    = 1.3f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 0.5f, 1.0f, 0.7f, 0.1f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 0.7f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_MagicBurst = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.5f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.2f,
    .maxSpeed   = 1.1f,
    .drag       = 2.0f,
    .gravity    = 0.0f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.4f,
    .maxLife    = 1.0f,
    .minSize    = 0.6f,
    .maxSize    = 1.2f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 0.8f, 0.5f, 0.1f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 0.7f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

static const rdParticleStyle sithParticleStyle_Fountain = {
    .motion     = RDPARTICLE_MOTION_BURST,
    .countScale = 1.5f,
    .minRadius  = 0.0f,
    .maxRadius  = 1.0f,
    .minSpeed   = 0.4f,
    .maxSpeed   = 1.2f,
    .drag       = 1.0f,
    .gravity    = 1.2f,
    .swayRadius = 0.0f,
    .swayRate   = 0.0f,
    .minLife    = 0.5f,
    .maxLife    = 1.0f,
    .minSize    = 0.6f,
    .maxSize    = 1.2f,
    .maxSpin    = 0.0f,
    .nearBox    = 0.0f, // Added: near-field wrap off
    .aSizeCurve = { 1.0f, 1.0f, 0.7f, 0.3f },
    .aColorCurve = {
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 0.7f },
        { 1.0f, 1.0f, 1.0f, 0.0f },
    },
};

// Intentionally without a style: energyWhirlpool (one cloud that grows for 30 s), skitoDevil and
// lilskitoDevil (size 0), and _particle (base class).
static const SithParticleStyleEntry sithParticleStyle_aEntries[] = {
    { "snow",             &sithParticleStyle_Snow },
    { "skitoSnow",        &sithParticleStyle_Snow },
    { "timSnow",          &sithParticleStyle_Snow },

    { "redSparks",        &sithParticleStyle_SparkHot },
    { "+imp4_sparks1",    &sithParticleStyle_SparkHot },
    { "minecarSparks",    &sithParticleStyle_SparkHot },
    { "lavaSparks",       &sithParticleStyle_SparkHot },
    { "lavaDeathSparks",  &sithParticleStyle_SparkHot },
    { "bugSparks",        &sithParticleStyle_SparkHot },
    { "blueSparks",       &sithParticleStyle_SparkCold },
    { "+imp4_sparks2",    &sithParticleStyle_SparkCold },
    { "flameSparks1",     &sithParticleStyle_Ember },
    { "lavaPlume",        &sithParticleStyle_Plume },

    { "h2oFX",            &sithParticleStyle_Spray },
    { "h2oFlueFX",        &sithParticleStyle_Spray },
    { "h2oMiniFX",        &sithParticleStyle_Spray },
    { "titanicH2oFX",     &sithParticleStyle_Spray },
    { "paddleSplash",     &sithParticleStyle_Spray },
    { "+spray",           &sithParticleStyle_SprayFine },
    { "spritleMist",      &sithParticleStyle_Mist },

    { "bullBubbles",      &sithParticleStyle_Bubble },
    { "whirlpoolA",       &sithParticleStyle_Bubble },
    { "whirlpoolB",       &sithParticleStyle_Bubble },

    { "explosionDust",    &sithParticleStyle_Dust },
    { "chopperDustFX",    &sithParticleStyle_Dust },
    { "+iceChickenExplA", &sithParticleStyle_Dust },
    { "+iceChickenExplB", &sithParticleStyle_Dust },
    { "+iceChickenExplC", &sithParticleStyle_Dust },
    { "+iceChickenExplD", &sithParticleStyle_Dust },

    { "stained_class",    &sithParticleStyle_Shards },
    { "slashLeaves",      &sithParticleStyle_Leaves },
    { "vineDebris",       &sithParticleStyle_Leaves },

    { "+imp2_dust",       &sithParticleStyle_Magic },
    { "+imp2_trail",      &sithParticleStyle_Magic },
    { "imp_idlemagic",    &sithParticleStyle_Magic },
    { "shs_flowerdust",   &sithParticleStyle_Magic },

    { "eyeCandy",         &sithParticleStyle_MagicBurst },
    { "lbossSparksLg",    &sithParticleStyle_MagicBurst },
    { "lbossSparksMd",    &sithParticleStyle_MagicBurst },
    { "quetzSparksLg",    &sithParticleStyle_MagicBurst },
    { "rbossSparks",      &sithParticleStyle_MagicBurst },
    { "ibossClawhit",     &sithParticleStyle_MagicBurst },
    { "ibossDeath",       &sithParticleStyle_MagicBurst },
    { "ibossDebris",      &sithParticleStyle_MagicBurst },
    { "ibossImpact",      &sithParticleStyle_MagicBurst },
    { "ibossSparks",      &sithParticleStyle_MagicBurst },
    { "mardukCharge",     &sithParticleStyle_MagicBurst },
    { "mardukHitSparks",  &sithParticleStyle_MagicBurst },
    { "mardukHitTrail",   &sithParticleStyle_MagicBurst },
    { "mardukTrail",      &sithParticleStyle_MagicBurst },
    { "mophiaHurtExp",    &sithParticleStyle_MagicBurst },
    { "mophiaHurting",    &sithParticleStyle_MagicBurst },
    { "mophiaSparks",     &sithParticleStyle_MagicBurst },
    { "mophiaSparksLg",   &sithParticleStyle_MagicBurst },
    { "mophiaSparksSm",   &sithParticleStyle_MagicBurst },

    { "lbossFntn",        &sithParticleStyle_Fountain },
    { "quetzFntn",        &sithParticleStyle_Fountain },
    { "rbossFntnLg",      &sithParticleStyle_Fountain },
    { "rbossFntnMd",      &sithParticleStyle_Fountain },
};

// Added: test surface for checking the static name table for duplicates.
size_t sithParticleStyle_GetEntryCountForTest(void)
{
    return STD_ARRAYLEN(sithParticleStyle_aEntries);
}

const char* sithParticleStyle_GetEntryNameForTest(size_t index)
{
    return index < STD_ARRAYLEN(sithParticleStyle_aEntries)
        ? sithParticleStyle_aEntries[index].pName
        : NULL;
}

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

        rdParticleStyle style = *pEntry->pStyle;
        style.minRadius *= pInfo->maxRadius;
        style.maxRadius *= pInfo->maxRadius;
        const float speedScale = pInfo->maxRadius * pInfo->growthSpeed;
        style.minSpeed *= speedScale;
        style.maxSpeed *= speedScale;
        // Added: only the snow family with a large cloud radius uses the near-field wrap.
        if ( pEntry->pStyle == &sithParticleStyle_Snow )
        {
            style.nearBox = pInfo->maxRadius > 1.0f ? 2.0f : 0.0f;
        }
        *pOut = style;
        return true;
    }

    return false;
}
