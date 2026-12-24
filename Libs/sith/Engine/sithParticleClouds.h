#ifndef SITH_SITHPARTICLECLOUDS_H
#define SITH_SITHPARTICLECLOUDS_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: draws the live enhanced particle clouds that use a near-field box and whose sector was
// not in this frame's visible-thing sector list but whose centre is within their draw radius of
// the camera. Presentation only; restores the thing's orient.dvec and frustumCull and the
// camera's ambient light.
void sithParticleClouds_DrawUnseen(void);

J3D_EXTERN_C_END
#endif // SITH_SITHPARTICLECLOUDS_H
