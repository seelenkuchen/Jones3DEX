// Added: climbing down an edge with the Modern movement (ADR-0029). Private to the Modern movement
// files; the pure decisions are declared in sithModernControls.h.
#ifndef SITH_SITHMODERNCLIMBDOWN_H
#define SITH_SITHMODERNCLIMBDOWN_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <sith/Gameplay/sithModernControls.h>

J3D_EXTERN_C_START

// Added: forget the held push into the drop and the running edge's last stretch.
void sithModernClimbDown_Reset(void);

// Added: one frame of the climb-down with this frame's input and its computed output. inMagnitude is
// the length of the input's move vector. Returns true when a climb-down started and owns the frame;
// the caller then sets no movement keys.
bool sithModernClimbDown_Update(SithThing* pPlayer, const SithModernInput* pIn, float inMagnitude,
    const SithModernOutput* pOut, float secDeltaTime);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNCLIMBDOWN_H
