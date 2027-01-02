// Added: the Modern target lock's per-frame update (ADR-0029). Private to the Modern movement files;
// the lock's public functions are declared in sithModernControls.h.
#ifndef SITH_SITHMODERNLOCK_H
#define SITH_SITHMODERNLOCK_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <sith/Gameplay/sithModernControls.h>

J3D_EXTERN_C_START

// Added: one frame of the target lock key: pick a target on the press, then keep or drop it.
// cameraYaw is in degrees. The camera snaps behind Indy when a press finds no target.
void sithModernLock_Update(SithThing* pPlayer, SithModernControlMode mode, float cameraYaw, float secDeltaTime);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNLOCK_H
