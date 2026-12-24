#ifndef RDROID_RDPARTICLENEARFIELD_H
#define RDROID_RDPARTICLENEARFIELD_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>

J3D_EXTERN_C_START

// Added: wraps one flake's world position into a box of edge size boxSize centred on the camera,
// returning the alpha factor and writing the drawn world position to *pOutPos. The box wrap is
// r = flake - camera; r -= boxSize * floorf(r / boxSize + 0.5f); drawn = camera + r. The alpha is
// 0 when the drawn position is farther from pCloudCentre than cloudRadius; otherwise it is
// min(1, (1 - edge) * 4), where edge is the largest |r| / (boxSize / 2) across all three axes.
// A boxSize <= 0, a non-finite input or a NULL input pointer leaves the position unchanged and
// returns 1. pOutPos == NULL is a safe no-op returning 1.
float J3DAPI rdParticleNearField_Wrap(const rdVector3* pFlake, const rdVector3* pCloudCentre,
    float cloudRadius, const rdVector3* pCameraPos, float boxSize, rdVector3* pOutPos);

J3D_EXTERN_C_END
#endif // RDROID_RDPARTICLENEARFIELD_H
