#ifndef JONES3D_JONESQUICKSAVE_H
#define JONES3D_JONESQUICKSAVE_H
#include <j3dcore/j3d.h>

J3D_EXTERN_C_START

// True when saving is allowed right now: gamesaves are enabled and no save or restore is pending.
bool JonesQuickSave_IsAllowed(void);

// Polls the F5 quick save and F8 quick load keys once per rendered game frame and calls the
// matching handler on a new press. A key the player bound to an action, a refused state, or a
// pending save/restore leaves the key unused until it is released and pressed again.
void JonesQuickSave_ProcessFrame(void);

void JonesQuickSave_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // JONES3D_JONESQUICKSAVE_H
