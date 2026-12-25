#ifndef SITH_SITHSTARRYSKY_H
#define SITH_SITHSTARRYSKY_H

#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Added: stars and now and then a shooting star on the horizon sky of night levels (ADR-0049).
// Presentation only: drawn from an own hash and the render game time (sithTime_GetRenderGameTime);
// the world, the simulation, SITH_RAND and savegames are never written.
//
// Calls: Open and Close with the level; in a frame GetSkyMaterial and AddSkyFace for every horizon sky
// face that is drawn, then Draw once after the level's opaque surfaces were flushed.

// Default off. Off, AddSkyFace and Draw are no-ops. Can be switched at any time, also in a level.
void J3DAPI sithStarrySky_SetEnabled(bool bEnabled);
bool J3DAPI sithStarrySky_IsEnabled(void);

// True for a material name in the table of night skies, ignoring case. NULL is false.
bool J3DAPI sithStarrySky_IsNightSky(const char* pMaterialName);

// Looks for a horizon sky with a night sky material in pWorld (NULL allowed: none) and drops what an
// earlier level left. With the option on it also makes what the drawing needs: the star texture, a copy
// of the sky picture without its painted stars, and where its clouds are. Switched on later in the level,
// that happens at the next call that needs it. The material must live until Close and is only read.
void J3DAPI sithStarrySky_Open(const SithWorld* pWorld);

// Frees what was made for the level. A safe no-op when nothing is open.
void sithStarrySky_Close(void);

// True while the option is on, a level with a night sky is open and the star texture could be made: its
// sky shows stars.
bool sithStarrySky_IsShown(void);

// The material to draw a horizon sky face with instead of its own: the clean copy for the level's night
// sky while it shows stars, else pMaterial itself (NULL included). Valid until Close.
rdMaterial* J3DAPI sithStarrySky_GetSkyMaterial(rdMaterial* pMaterial);

// Tells where a horizon sky face is drawn this frame: aVertices are its numVertices clipped screen
// vertices from sithRenderSky_HorizonFaceToPlane, copied here. pFace must live until Draw. Ignored
// when the option is off or the face doesn't show the level's night sky.
void J3DAPI sithStarrySky_AddSkyFace(const rdFace* pFace, const StdVertexTL* aVertices, size_t numVertices);

// Draws the stars on the faces added since the last Draw and forgets the faces. Without any it does
// nothing. Flushes rdCache's opaque list; the caller must have flushed its own faces before.
void sithStarrySky_Draw(void);

J3D_EXTERN_C_END
#endif // SITH_SITHSTARRYSKY_H
