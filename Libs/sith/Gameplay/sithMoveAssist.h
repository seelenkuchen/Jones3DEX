// Added: the Easier climbing option (`gameplay.easierMoves`), its tolerances and the air
// ledge-grab help. The option is on by default in Enhanced builds, and locked off in the Retail
// profile, QOL-off builds and speedrun builds. A missing config key is not written until the
// option changes.
#ifndef SITH_SITHMOVEASSIST_H
#define SITH_SITHMOVEASSIST_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

#define SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES "gameplay.easierMoves"

// Added: the tolerances the help uses. The original tests keep their own 15 degrees and 0.949
// facing dot in the shared finders; the help uses the wider values below.
#define SITHMOVEASSIST_PUSHPULL_ANGLE_ORIGINAL 15.0f
#define SITHMOVEASSIST_PUSHPULL_ANGLE          38.0f
#define SITHMOVEASSIST_LEDGE_ORIGINAL_DOT      0.949f
#define SITHMOVEASSIST_LEDGE_FACING_DOT        0.85f
#define SITHMOVEASSIST_LEDGE_SIDE_OFFSET       0.02f
#define SITHMOVEASSIST_LEDGE_SQUARE_REACH      0.090000004f

// Added: reads gameplay.easierMoves once at startup. A missing key keeps the build default and
// is not written; Retail, QOL-off and speedrun builds stay off.
void sithMoveAssist_LoadConfig(void);

// Added: the running switch. The setter changes the value and, once the config has started,
// writes its key only when the value actually changes. A QOL-off or speedrun build ignores the
// setter and always reports off.
int sithMoveAssist_IsEnabled(void);
void J3DAPI sithMoveAssist_SetEnabled(int bEnabled);

// Added: the ProcessFallingMove ledge call. It first runs the original finder unchanged; when
// that fails and the option is on with empty hands, it retries the middle, left and right probes
// with the wider facing dot, checks the ground, square reach and side path, and moves Indy to a
// side probe before returning the original hit distance. Refusals leave position, velocity and
// the three ledge memory globals as they were, except a ground-too-close refusal which remembers
// the ledge like the original. Returns the ledge distance or -1 like sithPlayerActions_FindLedge.
float J3DAPI sithMoveAssist_FindLedge(SithThing* pThing, const rdVector3* pPYR,
    SithSurface** ppLedgeSurf, rdFace** ppLedgeThingFace, rdModel3Mesh** ppLedgeThingMesh,
    SithThing** ppLedgeThing);

J3D_EXTERN_C_END
#endif // SITH_SITHMOVEASSIST_H
