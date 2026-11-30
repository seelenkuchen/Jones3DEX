#ifndef SITH_SITHRENDERFADEPLATE_H
#define SITH_SITHRENDERFADEPLATE_H

#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: widescreen fade plates. A cutscene fades to and from black with a thing using the flat
// gen_fadeplate.3do quad (black on one side, white on the other, alpha animated by a COG). The plates
// were placed to cover the original 4:3 view; on a wider canvas they leave the sides uncovered and a
// closer object between the camera and the plate still draws in front of them. This module refits
// such a plate for one draw, without changing the thing's state, the simulation or a savegame.

// True when pModelName is the fade plate model, ignoring case. NULL is false.
bool sithRenderFadePlate_IsFadePlateModel(const char* pModelName);

// Fits a plate to the real view when it should be refitted. All vectors follow the engine convention:
// x right, y look, z up.
//   pPlateOrient  - the plate's world matrix: dvec is its position, rvec its quad's x axis, lvec its
//                   thickness/normal, uvec its quad's z axis. Its dvec is read, never changed.
//   pMeshMin/Max  - the plate mesh's model-space bounds: x is the quad's width, y its thickness and
//                   z its height.
//   pCameraOrient - the camera's world matrix: rvec right, lvec look, uvec up, dvec eye.
//   fovDeg        - the camera's horizontal FOV at the 4:3 reference aspect, in degrees.
//   canvasAspect  - the canvas width divided by its height.
//   nearPlane     - the camera's near plane distance in world units.
// Returns true and writes pOutPlacement, a placement for the same model with rvec/uvec scaled to
// cover the real view at 1.5 times the near plane with a 25 % margin and lvec keeping the side the
// script turned toward the camera. It returns false and leaves pOutPlacement untouched when the
// canvas is 4:3 or narrower, when the plate does not cover the whole 4:3 view, or when the inputs
// are unusable (no mesh extent, a corner behind the camera, a non-positive FOV or near plane).
bool sithRenderFadePlate_FitToView(
    const rdMatrix34* pPlateOrient,
    const rdVector3* pMeshMin,
    const rdVector3* pMeshMax,
    const rdMatrix34* pCameraOrient,
    float fovDeg,
    float canvasAspect,
    float nearPlane,
    rdMatrix34* pOutPlacement);

// Refits pThing for one draw when it renders as the fade plate model. pCamera is the current Sith
// camera; NULL falls back to rdCamera_g_pCurCamera. Only a model3 thing is considered. On success it
// copies pThing->orient into pSavedOrient, writes the fitted placement into pThing->orient and
// returns true; the caller must restore pSavedOrient right after the draw. On failure both are left
// untouched and it returns false. Reads and writes render state only; the thing's pos, flags,
// alpha and every other field are untouched.
bool sithRenderFadePlate_FitThingToView(
    SithThing* pThing,
    const SithCamera* pCamera,
    rdMatrix34* pSavedOrient);

J3D_EXTERN_C_END

#endif // SITH_SITHRENDERFADEPLATE_H
