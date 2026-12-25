// Added: draw-only flame pose for the lighter's flame quads; see rdModel3Flame.h.
#include "rdModel3Flame.h"

#include <rdroid/Math/rdMatrix.h>

#include <string.h>

static bool rdModel3Flame_bHasPose = false;
static rdModel3FlamePose rdModel3Flame_pose;

void J3DAPI rdModel3Flame_SetPose(const rdModel3FlamePose* pPose)
{
    if ( !pPose || !pPose->pMaterialName )
    {
        rdModel3Flame_bHasPose = false;
        memset(&rdModel3Flame_pose, 0, sizeof(rdModel3Flame_pose));
        return;
    }

    rdModel3Flame_bHasPose = true;
    rdModel3Flame_pose = *pPose;
}

void J3DAPI rdModel3Flame_Apply(const rdModel3Mesh* pMesh, const rdMatrix34* pModelView, rdVector3* aView)
{
    if ( !rdModel3Flame_bHasPose )
    {
        return;
    }

    if ( !pMesh || !pMesh->apVertices || !pMesh->aFaces || !pModelView || !aView )
    {
        return;
    }

    for ( size_t faceNum = 0; faceNum < pMesh->numFaces; ++faceNum )
    {
        const rdFace* pFace = &pMesh->aFaces[faceNum];
        if ( !pFace->pMaterial
            || !streqi(pFace->pMaterial->aName, rdModel3Flame_pose.pMaterialName)
            || !pFace->aVertices
            || pFace->numVertices == 0 )
        {
            continue;
        }

        bool bValid = true;
        for ( size_t i = 0; i < pFace->numVertices; ++i )
        {
            const int vertexIndex = pFace->aVertices[i];
            if ( vertexIndex < 0 || (size_t)vertexIndex >= pMesh->numVertices )
            {
                bValid = false;
                break;
            }
        }

        if ( !bValid )
        {
            continue;
        }

        float y0 = pMesh->apVertices[pFace->aVertices[0]].y;
        float y1 = y0;
        float cx = 0.0f;
        float cz = 0.0f;
        for ( size_t i = 0; i < pFace->numVertices; ++i )
        {
            const rdVector3* pVertex = &pMesh->apVertices[pFace->aVertices[i]];
            if ( pVertex->y < y0 )
            {
                y0 = pVertex->y;
            }
            if ( pVertex->y > y1 )
            {
                y1 = pVertex->y;
            }
            cx += pVertex->x;
            cz += pVertex->z;
        }

        if ( y1 <= y0 )
        {
            continue;
        }

        const float invNum = 1.0f / (float)pFace->numVertices;
        cx *= invNum;
        cz *= invNum;

        const float height = rdModel3Flame_pose.height;
        const float width = rdModel3Flame_pose.width;
        const float leanX = rdModel3Flame_pose.leanX;
        const float leanZ = rdModel3Flame_pose.leanZ;

        for ( size_t i = 0; i < pFace->numVertices; ++i )
        {
            const int vertexIndex = pFace->aVertices[i];
            const rdVector3* pVertex = &pMesh->apVertices[vertexIndex];
            const float u = (pVertex->y - y0) / (y1 - y0);
            const float scale = 1.0f + (width - 1.0f) * u;

            rdVector3 local;
            local.x = cx + (pVertex->x - cx) * scale + leanX * u;
            local.y = y0 + (pVertex->y - y0) * height;
            local.z = cz + (pVertex->z - cz) * scale + leanZ * u;

            rdMatrix_TransformPoint34(&aView[vertexIndex], &local, pModelView);
        }
    }
}
