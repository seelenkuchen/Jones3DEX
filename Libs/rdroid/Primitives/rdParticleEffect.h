#ifndef RDROID_RDPARTICLEEFFECT_H
#define RDROID_RDPARTICLEEFFECT_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>

#define RDPARTICLEEFFECT_MAXPARTICLES 1024u

J3D_EXTERN_C_START

typedef enum eRdParticleMotion
{
    RDPARTICLE_MOTION_DRIFT = 0, // spread around the cloud centre, slow fall and sideways sway (snow, dust)
    RDPARTICLE_MOTION_BURST = 1  // flies out from the centre, slowed by drag, pulled by gravity (sparks)
} rdParticleMotion;

typedef struct sRdParticleStyle
{
    rdParticleMotion motion;
    float countScale;          // drawn particles per cloud particle, >= 0
    float minRadius;           // start distance from the centre, units
    float maxRadius;
    float minSpeed;            // units/s, outward (BURST only)
    float maxSpeed;
    float drag;                // 1/s, 0 = none (BURST only)
    float gravity;             // units/s^2, positive pulls down (-z)
    float swayRadius;          // units, sideways wander (DRIFT only)
    float swayRate;            // turns per second
    float minLife;             // share of the cloud's life, 0..1
    float maxLife;
    float minSize;             // factor on the cloud's particle size
    float maxSize;
    float aSizeCurve[4];       // factor at 0, 1/3, 2/3 and 1 of the particle's life, linear between
    rdVector4 aColorCurve[4];  // same, red green blue alpha, 0..1
} rdParticleStyle;

typedef struct sRdParticleState
{
    rdVector3 pos;    // offset from the cloud's centre, world axes
    float size;       // edge length, units
    rdVector4 color;  // 0..1
} rdParticleState;

// Returns the number of particles to draw for a cloud of numCloudParticles particles:
// countScale * numCloudParticles rounded to the nearest whole number, clamped to
// [0, RDPARTICLEEFFECT_MAXPARTICLES]. Returns 0 when pStyle is NULL or countScale is not positive.
size_t J3DAPI rdParticleEffect_GetCount(const rdParticleStyle* pStyle, size_t numCloudParticles);

// Returns an upper bound, in world units, on the distance from the cloud centre of any particle
// at secAge seconds of cloud age. Particle size is not included. Returns 0 when pStyle is NULL
// or secAge is negative or non-finite.
float J3DAPI rdParticleEffect_GetReach(const rdParticleStyle* pStyle, float secAge);

// Evaluates particle number index (0..RDPARTICLEEFFECT_MAXPARTICLES-1) of seed's cloud at
// secAge seconds. cloudSize is the cloud particle's size in units and secLife its life in
// seconds. Returns true and fills *pOut when the particle is alive at secAge, with pos in world
// units, size in units and color components in 0..1. Returns false, leaving *pOut untouched,
// when pStyle or pOut is NULL, secLife is not positive or finite, secAge is negative or
// non-finite, or the particle's own life has ended (secAge >= life).
bool J3DAPI rdParticleEffect_Evaluate(const rdParticleStyle* pStyle, uint32_t seed, size_t index, float cloudSize, float secAge, float secLife, rdParticleState* pOut);

J3D_EXTERN_C_END
#endif // RDROID_RDPARTICLEEFFECT_H
