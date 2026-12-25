// Added: the Easier climbing help that turns Indy square to the climbed block and moves his
// start position during the first 0.15 s of a ground climb-on. It only changes the climb when
// gameplay.easierMoves is on; with it off nothing changes.
#ifndef SITH_SITHCLIMBALIGN_H
#define SITH_SITHCLIMBALIGN_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

typedef enum eSithClimbAlignKind
{
    SITHCLIMBALIGN_KIND_1M = 0,
    SITHCLIMBALIGN_KIND_2M,
} SithClimbAlignKind;
// Added: drops any pending target and running alignment. Called with the player-action globals
// reset and when a level or savegame is loaded, so no alignment survives into another level.
void sithClimbAlign_Reset(void);

// Added: finds the aligned start position and square facing for a successful climb-on using the
// pre-climb state (collide.movesize). Call before ClimbOn1m/2m; it changes no thing state.
void sithClimbAlign_Prepare(SithThing* pThing, SithClimbAlignKind kind);

// Added: starts the turn from the target found by Prepare. Call after the successful
// ClimbOn1m/2m. Start without a matching pending target does nothing; it also does nothing when
// the option is off or the thing is not in the matching force move and move status.
void J3DAPI sithClimbAlign_Start(SithThing* pThing, SithClimbAlignKind kind);

// Added: advances a running alignment by secDeltaTime, adding the start-position delta to
// forceMoveStartPos and turning the yaw. Call at the start of the force-move update. Calls for
// another thing change nothing. Ends at 0.15 s, or when this thing's signature, force move or
// move status no longer matches.
void J3DAPI sithClimbAlign_Update(SithThing* pThing, float secDeltaTime);

J3D_EXTERN_C_END
#endif // SITH_SITHCLIMBALIGN_H
