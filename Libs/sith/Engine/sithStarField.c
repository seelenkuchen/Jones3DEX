// Added: the stars and shooting stars of the starry night sky as data; see sithStarField.h.
#include "sithStarField.h"

#include <math.h>
#include <stdint.h>

#define SITHSTARFIELD_PI     3.14159265358979323846
#define SITHSTARFIELD_DEG    (SITHSTARFIELD_PI / 180.0)
#define SITHSTARFIELD_SEED   0x5EA57A25u
#define SITHSTARFIELD_STREAK 0x57A2FA11u

// A shooting star starts in the first SLACK seconds of every window, so two starts in a row are
// WINDOW - SLACK to WINDOW + SLACK apart.
#define SITHSTARFIELD_STREAKWINDOW 13.0
#define SITHSTARFIELD_STREAKSLACK  5.0

typedef struct sSithStarFieldClass
{
    double share;      // the part of all stars up to and including this size
    float size;        // width at half brightness
    float brightness;  // the middle of its brightness range
} SithStarFieldClass;

// Few bright and many faint stars.
static const SithStarFieldClass sithStarField_aClasses[SITHSTARFIELD_NUMSIZES] = {
    { 0.62, 1.5f, 0.34f },
    { 0.88, 1.9f, 0.52f },
    { 0.97, 2.5f, 0.72f },
    { 1.00, 3.3f, 0.90f },
};

static SithStar sithStarField_aStars[SITHSTARFIELD_NUMSTARS];
static bool sithStarField_bMade = false;

// Uniform in [0, 1) for one property (layer) of one item, with the SplitMix64 finalizer as the mixer.
static double sithStarField_Hash(uint32_t seed, uint64_t item, uint32_t layer)
{
    uint64_t x = ((uint64_t)seed << 32 | layer) ^ (item * 0x8EBC6AF09C88C6E3ULL);
    for ( int round = 0; round < 2; ++round )
    {
        x += 0x9E3779B97F4A7C15ULL;
        x  = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x  = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        x ^= x >> 31;
    }
    return (double)(x >> 11) * (1.0 / 9007199254740992.0);
}

static double sithStarField_SmoothStep(double edge0, double edge1, double x)
{
    double t = (x - edge0) / (edge1 - edge0);
    t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    return t * t * (3.0 - 2.0 * t);
}

static void sithStarField_MakeStar(uint32_t num, SithStar* pStar)
{
    // The height is even over a sphere; the power pulls the stars down, denser towards the horizon.
    const double minHeight = sin(SITHSTARFIELD_MINELEVATION * SITHSTARFIELD_DEG);
    const double height    = minHeight
        + (1.0 - minHeight) * pow(sithStarField_Hash(SITHSTARFIELD_SEED, num, 0u), 1.35);
    const double azimuth   = 2.0 * SITHSTARFIELD_PI * sithStarField_Hash(SITHSTARFIELD_SEED, num, 1u);
    const double radius    = sqrt(1.0 - height * height);
    const double elevation = asin(height) / SITHSTARFIELD_DEG;

    pStar->dir.x = (float)(radius * cos(azimuth));
    pStar->dir.y = (float)(radius * sin(azimuth));
    pStar->dir.z = (float)height;

    const double pick = sithStarField_Hash(SITHSTARFIELD_SEED, num, 2u);
    size_t classNum   = 0;
    while ( classNum + 1u < SITHSTARFIELD_NUMSIZES && pick >= sithStarField_aClasses[classNum].share )
    {
        ++classNum;
    }

    pStar->size = sithStarField_aClasses[classNum].size;
    const double spread     = 0.8 + 0.3 * sithStarField_Hash(SITHSTARFIELD_SEED, num, 3u);
    const double horizon    = sithStarField_SmoothStep(SITHSTARFIELD_MINELEVATION, 12.0, elevation);
    pStar->brightness       = (float)(sithStarField_aClasses[classNum].brightness * spread * horizon);

    // Mostly white, about a quarter bluish and a tenth warm.
    const double tint     = sithStarField_Hash(SITHSTARFIELD_SEED, num, 4u);
    const double strength = 0.5 + 0.5 * sithStarField_Hash(SITHSTARFIELD_SEED, num, 5u);
    pStar->color.x = 1.0f;
    pStar->color.y = 1.0f;
    pStar->color.z = 1.0f;
    if ( tint < 0.25 )
    {
        pStar->color.x = (float)(1.0 - 0.30 * strength);
        pStar->color.y = (float)(1.0 - 0.14 * strength);
    }
    else if ( tint < 0.35 )
    {
        pStar->color.y = (float)(1.0 - 0.16 * strength);
        pStar->color.z = (float)(1.0 - 0.38 * strength);
    }

    // The longer way through the air near the horizon makes the stars there twinkle more.
    pStar->twinkleDepth = (float)(0.08 + 0.27 * (1.0 - sithStarField_SmoothStep(0.0, 40.0, elevation)));
    pStar->twinkleRate  = (float)(2.0 * SITHSTARFIELD_PI
        * (0.15 + 0.35 * sithStarField_Hash(SITHSTARFIELD_SEED, num, 6u)));
    pStar->twinklePhase = (float)(2.0 * SITHSTARFIELD_PI * sithStarField_Hash(SITHSTARFIELD_SEED, num, 7u));
}

const SithStar* J3DAPI sithStarField_GetStars(void)
{
    if ( !sithStarField_bMade )
    {
        for ( uint32_t i = 0; i < SITHSTARFIELD_NUMSTARS; ++i )
        {
            sithStarField_MakeStar(i, &sithStarField_aStars[i]);
        }
        sithStarField_bMade = true;
    }

    return sithStarField_aStars;
}

float J3DAPI sithStarField_GetTwinkle(const SithStar* pStar, double secTime)
{
    // Two rates that share no short period, so the twinkle doesn't look like a pulse.
    const double angle = secTime * (double)pStar->twinkleRate + (double)pStar->twinklePhase;
    const double wave  = 0.6 * sin(angle) + 0.4 * sin(angle * 2.317 + 1.3);
    return (float)(1.0 - (double)pStar->twinkleDepth * (0.5 + 0.5 * wave));
}

float J3DAPI sithStarField_FitSize(float size, float renderHeight, float* pScale)
{
    const float pixels = size * renderHeight / SITHSTARFIELD_REFHEIGHT;
    if ( pixels >= SITHSTARFIELD_MINPIXELSIZE )
    {
        *pScale = 1.0f;
        return pixels;
    }

    const float ratio = pixels > 0.0f ? pixels / SITHSTARFIELD_MINPIXELSIZE : 0.0f;
    *pScale = ratio * ratio;
    return SITHSTARFIELD_MINPIXELSIZE;
}

bool J3DAPI sithStarField_GetShootingStar(double secTime, SithShootingStar* pOut)
{
    if ( !(secTime >= 0.0) )
    {
        return false;
    }

    const double windowNum = floor(secTime / SITHSTARFIELD_STREAKWINDOW);
    const uint64_t item    = (uint64_t)windowNum;
    const double start     = windowNum * SITHSTARFIELD_STREAKWINDOW
        + SITHSTARFIELD_STREAKSLACK * sithStarField_Hash(SITHSTARFIELD_STREAK, item, 0u);
    const double life      = 0.8 + 0.5 * sithStarField_Hash(SITHSTARFIELD_STREAK, item, 1u);
    const double age       = secTime - start;
    if ( age < 0.0 || age >= life )
    {
        return false;
    }

    const double azimuth   = 2.0 * SITHSTARFIELD_PI * sithStarField_Hash(SITHSTARFIELD_STREAK, item, 2u);
    const double elevation = SITHSTARFIELD_DEG * (28.0 + 30.0 * sithStarField_Hash(SITHSTARFIELD_STREAK, item, 3u));
    const double fall      = SITHSTARFIELD_DEG * (12.0 + 20.0 * sithStarField_Hash(SITHSTARFIELD_STREAK, item, 4u));
    const double side      = sithStarField_Hash(SITHSTARFIELD_STREAK, item, 5u) < 0.5 ? -1.0 : 1.0;
    const double arc       = SITHSTARFIELD_DEG * (14.0 + 12.0 * sithStarField_Hash(SITHSTARFIELD_STREAK, item, 6u));
    const double tail      = SITHSTARFIELD_DEG * (5.0 + 4.0 * sithStarField_Hash(SITHSTARFIELD_STREAK, item, 7u));

    pOut->startDir.x = (float)(cos(elevation) * cos(azimuth));
    pOut->startDir.y = (float)(cos(elevation) * sin(azimuth));
    pOut->startDir.z = (float)sin(elevation);

    // Along the horizon (side) and straight down (fall), both at a right angle to startDir.
    const double along = side * cos(fall);
    const double down  = sin(fall);
    pOut->travelDir.x = (float)(-sin(azimuth) * along + sin(elevation) * cos(azimuth) * down);
    pOut->travelDir.y = (float)(cos(azimuth) * along + sin(elevation) * sin(azimuth) * down);
    pOut->travelDir.z = (float)(-cos(elevation) * down);

    const double progress = age / life;
    pOut->headAngle  = (float)(arc * progress);
    pOut->tailAngle  = (float)(arc * progress > tail ? arc * progress - tail : 0.0);
    pOut->brightness = (float)(sithStarField_SmoothStep(0.0, 0.15, progress)
        * (1.0 - sithStarField_SmoothStep(0.55, 1.0, progress)));
    pOut->size       = 3.4f;
    return true;
}

void J3DAPI sithStarField_GetPathDir(const SithShootingStar* pShootingStar, float angle, rdVector3* pOut)
{
    const float cosAngle = cosf(angle);
    const float sinAngle = sinf(angle);
    pOut->x = pShootingStar->startDir.x * cosAngle + pShootingStar->travelDir.x * sinAngle;
    pOut->y = pShootingStar->startDir.y * cosAngle + pShootingStar->travelDir.y * sinAngle;
    pOut->z = pShootingStar->startDir.z * cosAngle + pShootingStar->travelDir.z * sinAngle;
}
