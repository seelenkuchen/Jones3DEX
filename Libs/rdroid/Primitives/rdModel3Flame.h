#ifndef RDROID_RDMODEL3FLAME_H
#define RDROID_RDMODEL3FLAME_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>

J3D_EXTERN_C_START

// Added: one draw-only pose for a model's flame quads (the lighter's open flame), set before a
// model draw and cleared after it. Presentation only; the mesh itself is never changed.

typedef struct sRdModel3FlamePose
{
    const char* pMaterialName;
    float height;
    float width;
    float leanX;
    float leanZ;
} rdModel3FlamePose;

// Copies the pose values; NULL clears the pose (the default). pPose->pMaterialName must stay valid
// until the next call.
void J3DAPI rdModel3Flame_SetPose(const rdModel3FlamePose* pPose);

// Rewrites the view-space vertices of every face whose material name matches pPose->pMaterialName,
// ignoring case: the base stays at the face's lowest y, the tip extends by height, the width scales
// around the face's mean x/z and the tip leans by leanX/leanZ. Faces with no vertices, a flat y
// range or an out-of-range vertex index are skipped. Reads pMesh, writes only aView. No-op without
// a pose.
void J3DAPI rdModel3Flame_Apply(const rdModel3Mesh* pMesh, const rdMatrix34* pModelView, rdVector3* aView);

J3D_EXTERN_C_END
#endif // RDROID_RDMODEL3FLAME_H
