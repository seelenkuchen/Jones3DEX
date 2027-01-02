// Added: Faster moves on a ledge. While running, moving sideways and pulling up play faster; the
// run/walk decision is the one climbing a wall uses. A sideways step also stops as soon as its
// direction is released or the other one is pressed, where Indy is then.
//
// A stop is only taken where Indy can hang: a ledge in front of his hands, found as the original step
// finds its target. He is then put on it as if he had just grabbed it, so the attachment, height and
// wall distance are right. Where there is no such ledge the step goes on until there is one or until it
// ends. The stop blends the arms into the hanging pose for 0.1 s before the next move can start.
#ifndef SITH_SITHLEDGESTEP_H
#define SITH_SITHLEDGESTEP_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: one tick. Call once per tick from sithPlayerControls_Process after the move code. Does
// nothing while the option is off.
void J3DAPI sithLedgeStep_Update(SithThing* pThing, bool bFast);

// Added: keeps Indy in place while a stop blends. Call in the force-move update after the joints were
// built and before the position is taken from them.
void J3DAPI sithLedgeStep_HoldStop(SithThing* pThing);

// Added: ends a stop that is still blending, so a save never holds that state.
void J3DAPI sithLedgeStep_PrepareSave(SithThing* pThing);

J3D_EXTERN_C_END
#endif // SITH_SITHLEDGESTEP_H
