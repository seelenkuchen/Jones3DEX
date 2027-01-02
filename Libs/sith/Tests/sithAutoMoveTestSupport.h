// Added: shared fixture for the Auto-grab ladders and Keep pushing blocks tests. A small world with a
// floor, one wall and one block, a player with the animations both options need, real key and stick
// input, and a tick in the game's own order: block animation, player controls, puppet, scripts.
#ifndef SITH_TESTS_SITHAUTOMOVETESTSUPPORT_H
#define SITH_TESTS_SITHAUTOMOVETESTSUPPORT_H

#include <sith/types.h>

#define SITHAUTOMOVETEST_TICK       0.02f
#define SITHAUTOMOVETEST_PUSHFRAMES 170
#define SITHAUTOMOVETEST_FPS        100.0f // a push takes 1.7 s here
#define SITHAUTOMOVETEST_BLOCKFRAME 150    // the game's push has moved the block its whole way here
#define SITHAUTOMOVETEST_KEY_ACTIVATE STDKEY_X
#define SITHAUTOMOVETEST_KEY_ROLL     STDKEY_R

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
#define SITHAUTOMOVETEST_SUPPORTED 1
#else
#define SITHAUTOMOVETEST_SUPPORTED 0
#endif

typedef void (*SithAutoMoveTestScripts)(void);

void sithAutoMoveTest_Startup(void);
void sithAutoMoveTest_Shutdown(void);

// The player stands on the floor at the origin and faces +Y.
SithThing* sithAutoMoveTest_GetPlayer(void);
SithSurface* sithAutoMoveTest_GetFloor(void);
SithSector* sithAutoMoveTest_GetSector(void);

// A wall across the way at y, facing the player. Climbable with SITH_SURFACE_CLIMBABLE.
SithSurface* sithAutoMoveTest_AddWall(float y, SithSurfaceFlag flags);

// Another wall beside or above the first one. Call after AddWall.
SithSurface* sithAutoMoveTest_AddSecondWall(float y, float zMin, float zMax, SithSurfaceFlag flags);

// Puts the block in front of the player, touching him.
SithThing* sithAutoMoveTest_AddBlock(void);

// Holds the stick there until the next call; 1 is right and down, as the device reports it.
void sithAutoMoveTest_SetStick(float x, float y);

void sithAutoMoveTest_FaceYaw(float yawDeg);
void sithAutoMoveTest_SetCameraYaw(float yawDeg);
void sithAutoMoveTest_SetWeapon(int weaponId);

// Called at the end of every tick, where the level scripts run. NULL for none.
void sithAutoMoveTest_SetScripts(SithAutoMoveTestScripts pfScripts);

// One tick with the keys as they are.
void sithAutoMoveTest_Tick(void);
void sithAutoMoveTest_Ticks(int numTicks);

// Gives the next pushes an animation of this length over the same way.
void sithAutoMoveTest_SetPushFrames(size_t numFrames);

// True while the push or pull animation moves the block and the player.
bool sithAutoMoveTest_IsPushing(void);

// Runs until the current push has ended and returns the number of ticks, or -1 after maxTicks.
int sithAutoMoveTest_FinishPush(int maxTicks);

// How often the "I can't" voice was asked for.
int sithAutoMoveTest_GetCommentCount(void);

#endif // SITH_TESTS_SITHAUTOMOVETESTSUPPORT_H
