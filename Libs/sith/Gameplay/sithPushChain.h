// Added: the Keep pushing blocks option (`gameplay.keepPushing`). While Activate and the direction
// stay held, the next push or pull starts right after the current one, without the "get into
// position" animation in between. This file watches the held input and decides when the next push
// may be tried; the press's own checks stay in sithPlayerControls. The option is on by default in
// Enhanced builds, and locked off in the Retail profile, QOL-off builds and speedrun builds.
#ifndef SITH_SITHPUSHCHAIN_H
#define SITH_SITHPUSHCHAIN_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

#define SITHPUSHCHAIN_CFG_GAMEPLAY_KEEPPUSHING "gameplay.keepPushing"

// Added: reads gameplay.keepPushing once at startup. A missing key keeps the build default and is
// not written; Retail, QOL-off and speedrun builds stay off.
void sithPushChain_LoadConfig(void);

// Added: the running switch. The setter changes the value and, once the config has started, writes
// its key only when the value actually changes. A QOL-off or speedrun build ignores the setter and
// always reports off. Turning it off during a push lets that push finish.
int sithPushChain_IsEnabled(void);
void J3DAPI sithPushChain_SetEnabled(int bEnabled);

// Added: forgets the chain without touching a thing. For a level or save load.
void sithPushChain_Reset(void);

// Added: ends the chain. A push that is still playing finishes as it always did; between two pushes
// pThing goes back to standing. Does nothing without a chain.
void J3DAPI sithPushChain_Stop(SithThing* pThing);

// Added: ends a chain that waits between two pushes, so a save never holds that state. A push that
// is still playing keeps its chain: the save then holds the same state as without the option.
void J3DAPI sithPushChain_PrepareSave(SithThing* pThing);

// Added: starts watching one push or pull. Call right before sithPlayerActions_PushItem/PullItem.
// pMoveNorm is the press's cardinal direction, from Indy to the block, also for a pull. Does nothing
// while the option is off.
void J3DAPI sithPushChain_Begin(const SithThing* pThing, SithThing* pBlock, const rdVector3* pMoveNorm, bool bPull);

// Added: one tick of a running chain. Call once per tick from sithPlayerControls_Process with the
// virtual keys cleared, also in cutscene mode, which a push itself sets. When the push is over and
// everything is still held, Indy stays in the push/pull state instead of standing.
void J3DAPI sithPushChain_Update(SithThing* pThing, float secDeltaTime);

// Added: true between two pushes, while sithPlayerControls_ProcessPushPullMove has to ask for the
// next one.
bool sithPushChain_IsWaiting(void);

// Added: true once the next push may be tried: the block and its scripts are done with the last one.
bool J3DAPI sithPushChain_IsNextDue(const SithThing* pThing);

// Added: true when a found block and direction are the ones of this chain.
bool J3DAPI sithPushChain_Matches(const SithThing* pBlock, const rdVector3* pMoveNorm);

// Added: whether the chain pulls. Only meaningful while a chain runs.
bool sithPushChain_IsPull(void);

J3D_EXTERN_C_END
#endif // SITH_SITHPUSHCHAIN_H
