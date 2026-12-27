// Added: shared fixture for the Modern held quick-step and slow-walk tap tests. It adds a flat
// floor, an optional wall and an optional target to the keyboard fixture's player.
#ifndef SITH_TESTS_SITHMODERNSTEPTESTSUPPORT_H
#define SITH_TESTS_SITHMODERNSTEPTESTSUPPORT_H

#include <sith/types.h>

void sithModernStepTest_Startup(void);
void sithModernStepTest_Shutdown(void);

// Resets the keyboard fixture and a flat floor whose +Y edge is at floorEdgeY.
void sithModernStepTest_ResetWorld(float floorEdgeY);
// Adds a collision wall at wallY across the floor.
void sithModernStepTest_AddWall(float wallY, float floorEdgeY);
// Sets the camera and a locked target at +Y, or removes the target.
void sithModernStepTest_SetTarget(bool bPresent);
// Faces the player at yawDeg and resets the camera to the same yaw.
void sithModernStepTest_FaceYaw(float yawDeg);
// Tilts the floor by angleDeg along the horizontal direction dirX, dirY.
void sithModernStepTest_SetSlope(float angleDeg, float dirX, float dirY);
// Moves the player dist3D along a horizontal direction on the current slope.
void sithModernStepTest_MoveOnSlope(float dirX, float dirY, float dist3D);
// Sets the sidestep, walk and walk-back animation length in seconds.
void sithModernStepTest_SetStepTime(float seconds);

// Advances an active timed step one frame and applies its movement through the collision.
void sithModernStepTest_AdvanceTimedStep(float secDeltaTime);
// Runs the Modern update and then advances a timed step, like one player frame.
void sithModernStepTest_Frame(float secDeltaTime);

#endif // SITH_TESTS_SITHMODERNSTEPTESTSUPPORT_H
