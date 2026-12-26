#ifndef JONES3D_JONESGAMESAVESTEP_H
#define JONES3D_JONESGAMESAVESTEP_H

#include <j3dcore/j3d.h>

J3D_EXTERN_C_START

// Added: handles a pending save or restore in one fixed-tick step. It ends the drawn pose, calls
// sithGamesave_Process, then re-captures the fixed-tick snapshots with
// JonesFixedTick_SyncToSimulation. The order matters because sithGamesave_Process sends user0 to
// the level's master cog, which starts the intro and changes simulation state outside any tick
// (it clears SITH_TF_DISABLED on Indy's stand-in); ending the draw first makes the change apply to
// the exact post-tick values, and syncing afterwards keeps the next BeginDraw/EndDraw from
// restoring the pre-process snapshot. The sync runs whether or not the process succeeded, because
// user0 is sent either way. Returns the sithGamesave_Process result unchanged (0 on success,
// non-zero on error); the caller reports the error.
int JonesGamesaveStep_ProcessSave(void);

J3D_EXTERN_C_END
#endif // JONES3D_JONESGAMESAVESTEP_H
