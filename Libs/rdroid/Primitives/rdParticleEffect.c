#include "rdParticleEffect.h"

#include <math.h>

#define RDPARTICLEEFFECT_TWOPI 6.28318530717958647692f

enum
{
    RDPARTICLEEFFECT_CHANNEL_DEPTH = 0,
    RDPARTICLEEFFECT_CHANNEL_PHI,
    RDPARTICLEEFFECT_CHANNEL_RADIUS,
    RDPARTICLEEFFECT_CHANNEL_LIFE,
    RDPARTICLEEFFECT_CHANNEL_SPEED,
    RDPARTICLEEFFECT_CHANNEL_SIZE,
    RDPARTICLEEFFECT_CHANNEL_SWAY_PHASE,
    RDPARTICLEEFFECT_CHANNEL_SWAY_RATE,
    RDPARTICLEEFFECT_CHANNEL_SPIN_START,
    RDPARTICLEEFFECT_CHANNEL_SPIN_RATE,
};

static uint32_t rdParticleEffect_Mix(uint32_t value)
{
    uint32_t h = value;
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    h *= 0x846CA68Bu;
    h ^= h >> 16;
    return h;
}

static uint32_t rdParticleEffect_Hash(uint32_t seed, size_t index, uint32_t channel)
{
    uint64_t wideIndex = (uint64_t)index;
    uint32_t h = rdParticleEffect_Mix(seed);
    h = rdParticleEffect_Mix(h ^ (uint32_t)wideIndex);
    h = rdParticleEffect_Mix(h ^ (uint32_t)(wideIndex >> 32));
    h = rdParticleEffect_Mix(h ^ channel);
    return h;
}

static float rdParticleEffect_Random(uint32_t seed, size_t index, uint32_t channel)
{
    uint32_t h = rdParticleEffect_Hash(seed, index, channel);
    return (float)(h >> 8) * (1.0f / 16777216.0f);
}

static bool rdParticleEffect_FliesOutward(rdParticleMotion motion)
{
    return motion == RDPARTICLE_MOTION_BURST || motion == RDPARTICLE_MOTION_RING;
}

static float rdParticleEffect_MaxOf(float minVal, float maxVal)
{
    return maxVal < minVal ? minVal : maxVal;
}

static float rdParticleEffect_Lerp(float minVal, float maxVal, float weight)
{
    return minVal + (maxVal - minVal) * weight;
}

static float rdParticleEffect_Clamp01(float value)
{
    if ( value < 0.0f )
    {
        return 0.0f;
    }
    if ( value > 1.0f )
    {
        return 1.0f;
    }
    return value;
}

static float rdParticleEffect_EvaluateCurve(const float aCurve[4], float t)
{
    float scaled = t * 3.0f;
    if ( scaled <= 0.0f )
    {
        return aCurve[0];
    }
    if ( scaled >= 3.0f )
    {
        return aCurve[3];
    }

    int segment = (int)scaled;
    float frac = scaled - (float)segment;
    return rdParticleEffect_Lerp(aCurve[segment], aCurve[segment + 1], frac);
}

static rdVector4 rdParticleEffect_EvaluateColorCurve(const rdVector4 aCurve[4], float t)
{
    float scaled = t * 3.0f;
    rdVector4 color;
    if ( scaled <= 0.0f )
    {
        color = aCurve[0];
    }
    else if ( scaled >= 3.0f )
    {
        color = aCurve[3];
    }
    else
    {
        int segment = (int)scaled;
        float frac = scaled - (float)segment;
        color.red   = rdParticleEffect_Lerp(aCurve[segment].red, aCurve[segment + 1].red, frac);
        color.green = rdParticleEffect_Lerp(aCurve[segment].green, aCurve[segment + 1].green, frac);
        color.blue  = rdParticleEffect_Lerp(aCurve[segment].blue, aCurve[segment + 1].blue, frac);
        color.alpha = rdParticleEffect_Lerp(aCurve[segment].alpha, aCurve[segment + 1].alpha, frac);
    }

    color.red   = rdParticleEffect_Clamp01(color.red);
    color.green = rdParticleEffect_Clamp01(color.green);
    color.blue  = rdParticleEffect_Clamp01(color.blue);
    color.alpha = rdParticleEffect_Clamp01(color.alpha);
    return color;
}

size_t J3DAPI rdParticleEffect_GetCount(const rdParticleStyle* pStyle, size_t numCloudParticles)
{
    if ( !pStyle )
    {
        return 0;
    }

    float count = pStyle->countScale * (float)numCloudParticles;
    if ( !(count > 0.0f) )
    {
        return 0;
    }

    count = floorf(count + 0.5f);
    if ( count >= (float)RDPARTICLEEFFECT_MAXPARTICLES )
    {
        return RDPARTICLEEFFECT_MAXPARTICLES;
    }

    return (size_t)count;
}

float J3DAPI rdParticleEffect_GetReach(const rdParticleStyle* pStyle, float secAge)
{
    if ( !pStyle || secAge < 0.0f || !isfinite(secAge) )
    {
        return 0.0f;
    }

    float minRadius = pStyle->minRadius;
    float maxRadius = rdParticleEffect_MaxOf(minRadius, pStyle->maxRadius);
    float radiusMax = fmaxf(fabsf(minRadius), fabsf(maxRadius));

    float minSpeed = pStyle->minSpeed;
    float maxSpeed = rdParticleEffect_MaxOf(minSpeed, pStyle->maxSpeed);
    float speedMax = fmaxf(fabsf(minSpeed), fabsf(maxSpeed));

    float travel;
    if ( pStyle->drag > 0.0f )
    {
        travel = (1.0f - expf(-pStyle->drag * secAge)) / pStyle->drag;
    }
    else
    {
        travel = secAge;
    }

    float reach;
    if ( rdParticleEffect_FliesOutward(pStyle->motion) )
    {
        reach = radiusMax + speedMax * travel;
    }
    else
    {
        reach = radiusMax + 2.0f * fabsf(pStyle->swayRadius);
    }

    reach += fabsf(pStyle->gravity) * secAge * secAge * 0.5f;
    return reach * (1.0f + 1.0e-5f);
}

bool J3DAPI rdParticleEffect_Evaluate(const rdParticleStyle* pStyle, uint32_t seed, size_t index, float cloudSize, float secAge, float secLife, rdParticleState* pOut)
{
    if ( !pStyle || !pOut )
    {
        return false;
    }
    if ( !(secLife > 0.0f) || !isfinite(secLife) )
    {
        return false;
    }
    if ( secAge < 0.0f || !isfinite(secAge) )
    {
        return false;
    }

    float minLife = pStyle->minLife;
    float maxLife = rdParticleEffect_MaxOf(minLife, pStyle->maxLife);
    float lifeWeight = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_LIFE);
    float life = secLife * rdParticleEffect_Lerp(minLife, maxLife, lifeWeight);
    if ( life > secLife )
    {
        life = secLife;
    }
    if ( !(secAge < life) )
    {
        return false;
    }

    float u = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_DEPTH);
    float v = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_PHI);
    float dirZ = 2.0f * u - 1.0f;
    float phi = RDPARTICLEEFFECT_TWOPI * v;
    float sinTheta = sqrtf(fmaxf(0.0f, 1.0f - dirZ * dirZ));
    float dirX = sinTheta * cosf(phi);
    float dirY = sinTheta * sinf(phi);
    if ( pStyle->motion == RDPARTICLE_MOTION_RING )
    {
        float tilt = 0.08f * dirZ;
        dirX = cosf(phi);
        dirY = sinf(phi);
        dirZ = tilt;
        float invLen = 1.0f / sqrtf(dirX * dirX + dirY * dirY + dirZ * dirZ);
        dirX *= invLen;
        dirY *= invLen;
        dirZ *= invLen;
    }

    float minRadius = pStyle->minRadius;
    float maxRadius = rdParticleEffect_MaxOf(minRadius, pStyle->maxRadius);
    float radiusWeight = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_RADIUS);

    const bool bFliesOutward = rdParticleEffect_FliesOutward(pStyle->motion);
    float radius;
    if ( bFliesOutward )
    {
        radius = rdParticleEffect_Lerp(minRadius, maxRadius, radiusWeight);
    }
    else
    {
        float minCube = minRadius * minRadius * minRadius;
        float maxCube = maxRadius * maxRadius * maxRadius;
        radius = cbrtf(minCube + radiusWeight * (maxCube - minCube));
    }

    float distance = radius;
    if ( bFliesOutward )
    {
        float minSpeed = pStyle->minSpeed;
        float maxSpeed = rdParticleEffect_MaxOf(minSpeed, pStyle->maxSpeed);
        float speedWeight = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_SPEED);
        float speed = rdParticleEffect_Lerp(minSpeed, maxSpeed, speedWeight);

        float travel;
        if ( pStyle->drag > 0.0f )
        {
            travel = (1.0f - expf(-pStyle->drag * secAge)) / pStyle->drag;
        }
        else
        {
            travel = secAge;
        }
        distance += speed * travel;
    }

    float posX = dirX * distance;
    float posY = dirY * distance;
    float posZ = dirZ * distance;

    if ( !bFliesOutward )
    {
        float phase = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_SWAY_PHASE);
        float rateWeight = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_SWAY_RATE);
        float rate = rdParticleEffect_Lerp(0.5f, 1.5f, rateWeight);
        float startAngle = RDPARTICLEEFFECT_TWOPI * phase;
        float angle = RDPARTICLEEFFECT_TWOPI * (pStyle->swayRate * rate * secAge + phase);
        posX += pStyle->swayRadius * (cosf(angle) - cosf(startAngle));
        posY += pStyle->swayRadius * (sinf(angle) - sinf(startAngle));
    }

    posZ -= pStyle->gravity * secAge * secAge * 0.5f;

    float lifeFraction = secAge / life;
    float sizeWeight = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_SIZE);
    float minSize = pStyle->minSize;
    float maxSize = rdParticleEffect_MaxOf(minSize, pStyle->maxSize);
    float size = cloudSize * rdParticleEffect_Lerp(minSize, maxSize, sizeWeight);
    size *= rdParticleEffect_EvaluateCurve(pStyle->aSizeCurve, lifeFraction);
    rdVector4 color = rdParticleEffect_EvaluateColorCurve(pStyle->aColorCurve, lifeFraction);

    float spinAngle = 0.0f;
    if ( pStyle->maxSpin > 0.0f )
    {
        float startWeight = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_SPIN_START);
        float rateWeight  = rdParticleEffect_Random(seed, index, RDPARTICLEEFFECT_CHANNEL_SPIN_RATE);
        float startAngle  = RDPARTICLEEFFECT_TWOPI * startWeight;
        float spinRate    = rdParticleEffect_Lerp(-pStyle->maxSpin, pStyle->maxSpin, rateWeight);
        spinAngle = fmodf(startAngle + spinRate * RDPARTICLEEFFECT_TWOPI * secAge,
            RDPARTICLEEFFECT_TWOPI);
    }

    pOut->pos.x = posX;
    pOut->pos.y = posY;
    pOut->pos.z = posZ;
    pOut->size  = size;
    pOut->color = color;
    pOut->angle = spinAngle;
    return true;
}
