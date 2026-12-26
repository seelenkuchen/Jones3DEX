// Added: extra save game data after the last original block (ADR-0050). It stores the weapon
// wheel's two slots and healing item choice in a tagged trailer after sithWeapon_Save. A
// missing or damaged trailer leaves the slots free and the choice automatic and never fails
// the load.
#ifndef SITH_SITHGAMESAVEEXTRA_H
#define SITH_SITHGAMESAVEEXTRA_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: writes the trailer after the original save blocks. Writes nothing when both slots are
// free and the healing item choice is automatic, or in a non-QOL (Retail) build. Returns 0 on
// success or when nothing was written, 1 when a write fails.
int J3DAPI sithGamesaveExtra_Save(tFileHandle fh);

// Added: reads the trailer after sithWeapon_Restore. No bytes or another magic leaves the slots
// free and the choice automatic without error; a damaged trailer leaves them so and logs one
// warning. Never fails the load. In a non-QOL (Retail) build it does nothing.
void J3DAPI sithGamesaveExtra_Restore(tFileHandle fh);

J3D_EXTERN_C_END
#endif // SITH_SITHGAMESAVEEXTRA_H
