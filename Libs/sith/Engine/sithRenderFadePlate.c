// Added: widescreen fade plates. Cutscene fades use a thing with the flat gen_fadeplate.3do quad,
// sized and placed to cover the original 4:3 view. On a wider canvas this refits that plate for one
// draw so it covers the whole view and hides geometry nearer than it. Presentation only: the thing's
// state, the simulation, COG and savegames never see the fitted placement.
#include "sithRenderFadePlate.h"

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <std/General/stdMath.h>

#include <float.h>

#define SITHRENDERFADEPLATE_MODEL      "gen_fadeplate.3do"
#define SITHRENDERFADEPLATE_NEARFACTOR 1.5f // distance in front of the camera, times the near plane
#define SITHRENDERFADEPLATE_MARGIN     1.25f // coverage of the real view on each axis

bool sithRenderFadePlate_IsFadePlateModel(const char* pModelName)
{
    return pModelName && streqi(pModelName, SITHRENDERFADEPLATE_MODEL);
}

// Normalized screen coordinates with y up, both axes spanning -1..1 across the canvas, at the
// canvas aspect: the convention rdCamera_PerspProject uses with fovDeg being the horizontal FOV at
// the 4:3 reference aspect. False when pPoint is behind the camera.
static bool sithRenderFadePlate_ProjectPoint(
    const rdVector3* pPoint,
    const rdMatrix34* pCameraOrient,
    float fovDeg,
    float canvasAspect,
    float* pOutX,
    float* pOutY)
{
    rdVector3 rel;
    rdVector_Sub3(&rel, pPoint, &pCameraOrient->dvec);

    float viewX = rdVector_Dot3(&rel, &pCameraOrient->rvec);
    float viewY = rdVector_Dot3(&rel, &pCameraOrient->lvec);
    float viewZ = rdVector_Dot3(&rel, &pCameraOrient->uvec);
    if ( viewY <= 0.0f )
    {
        return false;
    }

    float tanHalf = stdMath_Tan(fovDeg * 0.5f);
    float denom   = tanHalf * viewY;
    if ( denom == 0.0f )
    {
        return false;
    }

    *pOutX = (RD_REF_APECTRATIO / canvasAspect) * viewX / denom;
    *pOutY = RD_REF_APECTRATIO * viewZ / denom;
    return true;
}

// True when the plate's quad covers the whole 4:3 view and all four corners are in front of the
// camera.
static bool sithRenderFadePlate_CoversReferenceView(
    const rdMatrix34* pPlateOrient,
    const rdVector3* pMeshMin,
    const rdVector3* pMeshMax,
    const rdMatrix34* pCameraOrient,
    float fovDeg)
{
    float minX = FLT_MAX;
    float maxX = -FLT_MAX;
    float minY = FLT_MAX;
    float maxY = -FLT_MAX;

    float meshY = (pMeshMin->y + pMeshMax->y) * 0.5f;
    for ( int i = 0; i < 4; ++i )
    {
        rdVector3 local;
        local.x = ( i & 1 ) ? pMeshMax->x : pMeshMin->x;
        local.y = meshY;
        local.z = ( i & 2 ) ? pMeshMax->z : pMeshMin->z;

        rdVector3 corner;
        rdMatrix_TransformPoint34(&corner, &local, pPlateOrient);

        float x, y;
        if ( !sithRenderFadePlate_ProjectPoint(&corner, pCameraOrient, fovDeg, RD_REF_APECTRATIO, &x, &y) )
        {
            return false;
        }

        minX = J3DMIN(minX, x);
        maxX = J3DMAX(maxX, x);
        minY = J3DMIN(minY, y);
        maxY = J3DMAX(maxY, y);
    }

    return minX <= -1.0f && maxX >= 1.0f && minY <= -1.0f && maxY >= 1.0f;
}

bool sithRenderFadePlate_FitToView(
    const rdMatrix34* pPlateOrient,
    const rdVector3* pMeshMin,
    const rdVector3* pMeshMax,
    const rdMatrix34* pCameraOrient,
    float fovDeg,
    float canvasAspect,
    float nearPlane,
    rdMatrix34* pOutPlacement)
{
    if ( !pPlateOrient || !pMeshMin || !pMeshMax || !pCameraOrient || !pOutPlacement )
    {
        return false;
    }

    // Only a wider-than-4:3 canvas needs the refit; a 4:3 or narrower one is what the plate was made
    // for.
    if ( !(canvasAspect > RD_REF_APECTRATIO) || !(fovDeg > 0.0f) || !(nearPlane > 0.0f) )
    {
        return false;
    }

    if ( !sithRenderFadePlate_CoversReferenceView(pPlateOrient, pMeshMin, pMeshMax, pCameraOrient, fovDeg) )
    {
        return false;
    }

    float halfWidth  = (pMeshMax->x - pMeshMin->x) * 0.5f;
    float halfHeight = (pMeshMax->z - pMeshMin->z) * 0.5f;
    if ( !(halfWidth > 0.0f) || !(halfHeight > 0.0f) )
    {
        return false;
    }

    // World half-extents the view shows at the chosen distance: view.x = tan * y * aspect / reference
    // and view.z = tan * y / reference, so the vertical field stays the 4:3 one and only x grows.
    float distance       = SITHRENDERFADEPLATE_NEARFACTOR * nearPlane;
    float tanHalf        = stdMath_Tan(fovDeg * 0.5f);
    float viewHalfWidth  = distance * tanHalf * canvasAspect / RD_REF_APECTRATIO;
    float viewHalfHeight = distance * tanHalf / RD_REF_APECTRATIO;
    float scaleX         = SITHRENDERFADEPLATE_MARGIN * viewHalfWidth / halfWidth;
    float scaleZ         = SITHRENDERFADEPLATE_MARGIN * viewHalfHeight / halfHeight;

    rdMatrix34 placement;

    // Face the camera exactly, keeping the side the script turned toward it: a plate whose lvec points
    // at the camera keeps doing so with -look/-right.
    if ( rdVector_Dot3(&pPlateOrient->lvec, &pCameraOrient->lvec) < 0.0f )
    {
        rdVector_Scale3(&placement.lvec, &pCameraOrient->lvec, -1.0f);
        rdVector_Scale3(&placement.rvec, &pCameraOrient->rvec, -1.0f);
    }
    else
    {
        rdVector_Copy3(&placement.lvec, &pCameraOrient->lvec);
        rdVector_Copy3(&placement.rvec, &pCameraOrient->rvec);
    }

    // uvec stays the camera's up, signed so rvec x lvec = uvec keeps the plate's handedness.
    rdVector3 handedness;
    rdVector_Cross3(&handedness, &placement.rvec, &placement.lvec);
    if ( rdVector_Dot3(&handedness, &pCameraOrient->uvec) < 0.0f )
    {
        rdVector_Scale3(&placement.uvec, &pCameraOrient->uvec, -1.0f);
    }
    else
    {
        rdVector_Copy3(&placement.uvec, &pCameraOrient->uvec);
    }

    rdVector_Scale3Acc(&placement.rvec, scaleX);
    rdVector_Scale3Acc(&placement.uvec, scaleZ);

    // Put the mesh's quad centre (its x-z centre; the y thickness does not move the face) on the view
    // axis at the chosen distance.
    rdVector_Scale3(&placement.dvec, &pCameraOrient->lvec, distance);
    rdVector_Add3Acc(&placement.dvec, &pCameraOrient->dvec);

    rdVector3 center;
    center.x = (pMeshMin->x + pMeshMax->x) * 0.5f;
    center.z = (pMeshMin->z + pMeshMax->z) * 0.5f;

    rdVector3 offset;
    rdVector_Scale3(&offset, &placement.rvec, center.x);
    rdVector_Sub3Acc(&placement.dvec, &offset);
    rdVector_Scale3(&offset, &placement.uvec, center.z);
    rdVector_Sub3Acc(&placement.dvec, &offset);

    *pOutPlacement = placement;
    return true;
}

// Model-space bounds of the geoset the draw will use (geosetNum when set, otherwise the model's
// current one). False when the model has no vertices.
static bool sithRenderFadePlate_GetMeshBounds(
    const rdModel3* pModel,
    int geosetNum,
    rdVector3* pMeshMin,
    rdVector3* pMeshMax)
{
    if ( !pModel || pModel->numGeos == 0 )
    {
        return false;
    }

    size_t geoNum = geosetNum >= 0 ? (size_t)geosetNum : pModel->curGeoNum;
    if ( geoNum >= pModel->numGeos )
    {
        return false;
    }

    const rdModel3GeoSet* pGeo = &pModel->aGeos[geoNum];
    bool bHasVertex = false;
    for ( size_t i = 0; i < pGeo->numMeshes; ++i )
    {
        const rdModel3Mesh* pMesh = &pGeo->aMeshes[i];
        if ( !pMesh->apVertices )
        {
            continue;
        }

        for ( size_t j = 0; j < pMesh->numVertices; ++j )
        {
            const rdVector3* pVertex = &pMesh->apVertices[j];
            if ( !bHasVertex )
            {
                *pMeshMin   = *pVertex;
                *pMeshMax   = *pVertex;
                bHasVertex  = true;
            }
            else
            {
                pMeshMin->x = J3DMIN(pMeshMin->x, pVertex->x);
                pMeshMin->y = J3DMIN(pMeshMin->y, pVertex->y);
                pMeshMin->z = J3DMIN(pMeshMin->z, pVertex->z);
                pMeshMax->x = J3DMAX(pMeshMax->x, pVertex->x);
                pMeshMax->y = J3DMAX(pMeshMax->y, pVertex->y);
                pMeshMax->z = J3DMAX(pMeshMax->z, pVertex->z);
            }
        }
    }

    return bHasVertex;
}

bool sithRenderFadePlate_FitThingToView(
    SithThing* pThing,
    const SithCamera* pCamera,
    rdMatrix34* pSavedOrient)
{
    if ( !pThing || !pSavedOrient || pThing->renderData.type != RD_THING_MODEL3 )
    {
        return false;
    }

    const rdModel3* pModel = pThing->renderData.data.pModel3;
    if ( !pModel || !sithRenderFadePlate_IsFadePlateModel(pModel->aName) )
    {
        return false;
    }

    const rdCamera* pRdCamera = pCamera ? &pCamera->rdCamera : rdCamera_g_pCurCamera;
    if ( !pRdCamera || !pRdCamera->pCanvas || !pRdCamera->pFrustum )
    {
        return false;
    }

    const StdRect* pRect = &pRdCamera->pCanvas->rect;
    float width  = (float)(pRect->right - pRect->left);
    float height = (float)(pRect->bottom - pRect->top);
    if ( width <= 0.0f || height <= 0.0f )
    {
        return false;
    }

    rdVector3 meshMin, meshMax;
    if ( !sithRenderFadePlate_GetMeshBounds(pModel, pThing->renderData.geosetNum, &meshMin, &meshMax) )
    {
        return false;
    }

    rdMatrix34 placement;
    if ( !sithRenderFadePlate_FitToView(&pThing->orient, &meshMin, &meshMax, &rdCamera_g_camMatrix,
            pRdCamera->fov, width / height, pRdCamera->pFrustum->nearPlane, &placement) )
    {
        return false;
    }

    rdMatrix_Copy34(pSavedOrient, &pThing->orient);
    rdMatrix_Copy34(&pThing->orient, &placement);
    return true;
}
