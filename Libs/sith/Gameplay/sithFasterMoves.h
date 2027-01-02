// Added: the Faster moves option (`gameplay.fasterMoves`): drawing and putting away weapons
// (sithFastMount), moving along a ledge and pulling up (sithLedgeStep), and crouching
// (sithCrouchTurn). This file holds the switch and the speed they share. The option is on by default
// in Enhanced builds, and locked off in the Retail profile, QOL-off builds and speedrun builds.
#ifndef SITH_SITHFASTERMOVES_H
#define SITH_SITHFASTERMOVES_H
#include <j3dcore/j3d.h>

J3D_EXTERN_C_START

#define SITHFASTERMOVES_CFG_GAMEPLAY_FASTERMOVES "gameplay.fasterMoves"

// Added: how much faster the moves play than the original, the speed of climbing up while running.
#define SITHFASTERMOVES_SPEED 1.6f

// Added: reads gameplay.fasterMoves once at startup. A missing key keeps the build default and is
// not written; Retail, QOL-off and speedrun builds stay off.
void sithFasterMoves_LoadConfig(void);

// Added: the running switch. The setter changes the value and, once the config has started, writes
// its key only when the value actually changes. A QOL-off or speedrun build ignores the setter and
// always reports off. A move that is playing when it is turned off finishes as it started.
int sithFasterMoves_IsEnabled(void);
void J3DAPI sithFasterMoves_SetEnabled(int bEnabled);

J3D_EXTERN_C_END
#endif // SITH_SITHFASTERMOVES_H
