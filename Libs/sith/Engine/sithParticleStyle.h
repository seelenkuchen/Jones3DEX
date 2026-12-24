#ifndef SITH_SITHPARTICLESTYLE_H
#define SITH_SITHPARTICLESTYLE_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Builds the enhanced particle style for a thing template from its base style and particle
// parameters. pTemplateName is matched case-insensitively; the base style radii are multiplied by
// pInfo->maxRadius and its speeds by pInfo->maxRadius * pInfo->growthSpeed. Returns true and writes
// *pOut for a known template name. Returns false and leaves *pOut untouched when any argument is
// NULL or the name is unknown.
bool J3DAPI sithParticleStyle_Build(const char* pTemplateName, const SithParticleInfo* pInfo, rdParticleStyle* pOut);

J3D_EXTERN_C_END
#endif // SITH_SITHPARTICLESTYLE_H
