#ifndef RDROID_RDPARTICLEEFFECTDRAW_H
#define RDROID_RDPARTICLEEFFECTDRAW_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>

J3D_EXTERN_C_START

// Returns whether particle clouds with bEffect set are drawn as enhanced per-particle effects.
// Off by default.
bool J3DAPI rdParticle_IsEffectEnabled(void);

// Enables or disables enhanced particle drawing. Presentation only; does not change simulation
// state, particle data buffers or savegames.
void J3DAPI rdParticle_SetEffectEnabled(bool bEnable);

// Returns true when pParticle uses the enhanced effect: the option is on, the cloud has bEffect
// set and its effect life is positive. Returns false for NULL.
bool J3DAPI rdParticleEffect_IsActive(const rdParticle* pParticle);

// Returns the cull radius in world units for pParticle: the larger of the cloud's radius and
// rdParticleEffect_GetReach(...) plus the biggest flake half diagonal (cloud size times the biggest
// min/max size factor and size-curve value, times sqrt(2)/2). Returns just the cloud radius when
// the cloud is not active, and 0 for NULL.
float J3DAPI rdParticleEffect_GetDrawRadius(const rdParticle* pParticle);

// Draws a particle cloud as enhanced per-particle alpha quads. pParticle is the rdThing holding
// the cloud and pOrient its placement; only pOrient's translation is used, and particle positions
// are offsets in world axes. Returns 1 when the cloud was processed (including when every particle
// is dead) and 0 when the cache runs out of room, like rdParticle_Draw.
int J3DAPI rdParticleEffect_Draw(const rdThing* pParticle, const rdMatrix34* pOrient);

J3D_EXTERN_C_END
#endif // RDROID_RDPARTICLEEFFECTDRAW_H
