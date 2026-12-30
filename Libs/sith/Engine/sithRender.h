#ifndef SITH_SITHRENDER_H
#define SITH_SITHRENDER_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>
#include <sith/Main/sithMain.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Traversal algorithm types
typedef enum eSithRenderThingTraversal
{
    // DFS: original legacy custom Depth-First Search traversal (order-dependent, single-path per sector).
    // DFS-like traversal that marks sectors as visited on first encounter.
    // Traversal order depends on adjoin order and accumulated path distance.
    // May miss sectors reachable via alternative or shorter paths.
    SITHRENDER_THING_TRAVERSAL_LDFS = 0,

    // BFS: breadth-first traversal allowing multi-path coverage.
    // Traverses sectors level-by-level, allowing multiple paths to reach
    // the same sector. Ensures full sector coverage within collection
    // distance limits and avoids path-order dependency.
    SITHRENDER_THING_TRAVERSAL_BFS = 1
} SithRenderThingTraversal;

#define SITHRENDER_MAX_VISIBLE_SECTORS       J3D_QOL_VALUE(4096, 128) // Altered: Was 128
#define SITHRENDER_MAX_VISIBLE_THING_SECTORS SITHRENDER_MAX_VISIBLE_SECTORS * 2 // Altered: Was 256

#define SITHRENDER_CULLEDSECTOR_TRAVERSALMODE_DEFAULT J3D_QOL_VALUE(SITHRENDER_THING_TRAVERSAL_BFS, SITHRENDER_THING_TRAVERSAL_LDFS)
#define SITHRENDER_MAXTHINGCOLLECTDISTANCE_DEFAULT    J3D_QOL_VALUE(18.0f, 8.0f)  // Max distance from each visible sector to collect things to be rendered. Altered: Changed to 18 (180m) form 8 (80m) as the BFS algo requires longer distance to collect sectors infront
#define SITHRENDER_MAXLIGHTCOLLECTDISTANCE_DEFAULT    J3D_QOL_VALUE(18.0f, 8.0f)  // Max distance from each visible sector to collect emitting lights.
                                                                                  // This is the new configurable variable. Originally, light collecting distance was limited to things collecting distance (8.0f) and
                                                                                  // max number of collected things - SITHRENDER_MAX_VISIBLE_THING_SECTORS
                                                                                  // The new default distance - 60m was determined based on the light flickering issue in Babylon level (court yard)

// Added: M11.4b. The flat/dynamic light split, shared with the shadow-emitter collection so both
// classify a thing's light the same way.
#define SITHRENDER_FLATLIGHRANGE          0.01f
#define SITHRENDER_ISDYNAMICLIGHT(range) (range > SITHRENDER_FLATLIGHRANGE)
#define SITHRENDER_ISFLATLIGHT(range )   (range <= SITHRENDER_FLATLIGHRANGE)

extern float sithRender_g_fogDensity;
// extern float sithRender_g_fogDensity ;

extern size_t sithRender_g_numDrawnThings;
// extern int sithRender_g_numDrawnThings;

extern size_t sithRender_g_numArchPolys;
// extern int sithRender_g_numArchPolys;

extern size_t sithRender_g_numAlphaArchPolys;
// extern int sithRender_g_numAlphaArchPolys;

extern size_t sithRender_g_numThingPolys;
// extern int sithRender_g_numThingPolys;

extern size_t sithRender_g_numAlphaThingPoly;
// extern int sithRender_g_numAlphaThingPoly;

extern size_t sithRender_g_numVisibleAdjoins;
// extern int sithRender_g_numVisibleAdjoins;

extern size_t sithRender_g_numVisibleSectors;
// extern int sithRender_g_numVisibleSectors;

// Set when the camera aspect ratio/FOV was altered by the render and needs to be reset, serialized by DSS
extern bool sithRender_bResetCameraAspect;

int sithRender_Startup(void);
void sithRender_Shutdown(void);

int sithRender_Open(void);
void sithRender_Close(void);

void J3DAPI sithRender_SetRenderFlags(int flags);
int sithRender_GetRenderFlags(void);

void J3DAPI sithRender_SetLightingMode(rdLightMode mode);
rdLightMode sithRender_GetLightingMode(void); // Added

/**
 * Sets the visible thing sector collection traversal algorithm.
 * @param mode - Traversal algorithm to use (LEGACY DFS or BFS).
 */
void J3DAPI sithRender_SetCulledSectorTraversalMode(SithRenderThingTraversal mode); // New

/**
 * Gets the current visible thing sector collection traversal algorithm.
 * @return Current traversal mode.
 */
SithRenderThingTraversal sithRender_GetCulledSectorTraversalMode(void); // New

/**
 * Retrieves the maximum path distance to travel from each visible sector into culled sectors for collecting visible things sectors.
 * @return Maximum thing collection distance.
 */
float sithRender_GetMaxThingCollectDistance(void); // New

/**
 * Sets the maximum path distance to travel from each visible sector into culled sectors for collecting visible things sectors.
 * @param distance - Maximum thing collection distance.
 */
void J3DAPI sithRender_SetMaxThingCollectDistance(float distance); // New

/**
 * Retrieves the maximum path distance to travel from each visible sector into culled sectors for collecting dynamic lights.
 * @return Maximum light collection distance.
 */
float sithRender_GetMaxLightCollectDistance(void); // New

/**
 * Sets the maximum path distance to travel from each visible sector into culled sectors for collecting dynamic lights.
 * @param distance - Maximum light collection distance.
 */
void J3DAPI sithRender_SetMaxLightCollectDistance(float distance); // New

//!< Renders sithWorld_g_pCurrentWorld from position of sithCamera_g_pCurCamera
void sithRender_RenderScene(void); // Added from debug

// Added: returns true when pSector is in this frame's visible-thing sector list.
bool J3DAPI sithRender_IsThingSectorVisible(const SithSector* pSector);

// Added: M9.20 fixed simulation tick (ADR-0039). Runs the draw work that mutates simulation-visible
// state once per tick instead of once per drawn frame: the default-FOV visibility marks (SEEN,
// SIGHTED, AI wake, renderFrame), the AI waypoint lasers and the polyline updates that consume
// SITH_RAND and can destroy things. The draw pass then leaves all of them alone. Only called while
// sithTime_g_bFixedStep is set; with the option off the draw does this work exactly as before.
void sithRender_UpdateSimulationTick(void);

void J3DAPI sithRender_EnablePVSCull(bool bEnable); // New
void sithRender_TogglePVSCull(void); // Added from debug
// Added: switches the paused-game half fade off while the new inventory row draws its own tint.
// Default true, the original behaviour. Presentation only.
void J3DAPI sithRender_SetPauseFadeEnabled(bool bEnabled);
bool sithRender_IsPauseFadeEnabled(void);

int sithRender_MakeScreenShot(void);

void sithRender_ResetGlobals(void);

#ifdef J3D_TEST
// Added: M10.4 seams. Build and free the renderer-side smoothed surface normals of
// sithWorld_g_pCurrentWorld, and apply the per-pixel corner normals to a clipped surface entry.
// Classic (rdGetPerPixelLighting() false) applies nothing, so the entry keeps its face normals.
void sithRender_BuildSmoothNormalsForTest(void);
void sithRender_FreeSmoothNormalsForTest(void);
void sithRender_ApplySmoothNormalsForTest(rdCacheProcEntry* pPoly, const SithWorld* pWorld, const SithSurface* pSurf, const rdMatrix34* pView);
// Added: runs the pause-fade decision of sithRender_RenderScene with the real renderer state.
void sithRender_ApplyPauseFadeForTest(void);
#endif

J3D_EXTERN_C_END
#endif // SITH_SITHRENDER_H
