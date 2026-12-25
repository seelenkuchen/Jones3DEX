#ifndef SITH_SITHEXPLOSIONRING_H
#define SITH_SITHEXPLOSIONRING_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Adds a presentation-only ember ring for a big explosion at its position. Does nothing when the
// enhanced particle option is off, the explosion is invalid/small/underwater or the dust material
// is unavailable. The explosion thing is only read.
void J3DAPI sithExplosionRing_Add(const SithThing* pExplosion);

// Forgets every recorded ring.
void sithExplosionRing_Clear(void);

// Draws the live rings and removes the finished ones. Clears all rings when the effect option is off.
void sithExplosionRing_Draw(void);

// Returns the number of rings currently recorded.
size_t sithExplosionRing_GetCount(void);

// Builds the ember ring particle style for a range in world units. Returns false and leaves *pOut
// untouched when pOut is NULL.
bool J3DAPI sithExplosionRing_BuildStyle(float range, rdParticleStyle* pOut);

J3D_EXTERN_C_END
#endif // SITH_SITHEXPLOSIONRING_H
