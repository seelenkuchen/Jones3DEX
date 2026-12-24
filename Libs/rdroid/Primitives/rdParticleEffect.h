#ifndef RDROID_RDPARTICLEEFFECT_H
#define RDROID_RDPARTICLEEFFECT_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>

#define RDPARTICLEEFFECT_MAXPARTICLES 1024u

J3D_EXTERN_C_START

typedef struct sRdParticleState
{
    rdVector3 pos;    // offset from the cloud's centre, world axes
    float size;       // edge length, units
    rdVector4 color;  // 0..1
    float angle;      // Added: rotation in radians, counter-clockwise on screen; 0 when maxSpin <= 0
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
// units, size in units, color components in 0..1 and angle in radians (counter-clockwise on
// screen; 0 when pStyle->maxSpin <= 0). Returns false, leaving *pOut untouched,
// when pStyle or pOut is NULL, secLife is not positive or finite, secAge is negative or
// non-finite, or the particle's own life has ended (secAge >= life).
bool J3DAPI rdParticleEffect_Evaluate(const rdParticleStyle* pStyle, uint32_t seed, size_t index, float cloudSize, float secAge, float secLife, rdParticleState* pOut);

J3D_EXTERN_C_END
#endif // RDROID_RDPARTICLEEFFECT_H
