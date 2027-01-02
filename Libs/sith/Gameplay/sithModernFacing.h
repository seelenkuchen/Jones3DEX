// Added: Indy's facing for the Modern movement (ADR-0029): yaw readout, the floor and swim turns, and
// the horizontal velocity that follows a turn. Private to the Modern movement files. Yaws are in
// degrees in the engine's convention: 0 faces +Y and positive turns left.
#ifndef SITH_SITHMODERNFACING_H
#define SITH_SITHMODERNFACING_H
#include <j3dcore/j3d.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: angles in degrees and input magnitudes at or around this size count as zero in the Modern
// movement files.
#define SITHMODERNCONTROL_ZERO_EPSILON        0.0001f

// Added: the floor-plane yaw of an orientation; 0 when it points straight up or down.
float sithModernFacing_GetYaw(const rdMatrix34* pOrient);

// Added: the floor-plane yaw from one position to another.
float sithModernFacing_GetDirectionYaw(const rdVector3* pFrom, const rdVector3* pTo);

// Added: one frame of turning the player toward targetYaw; bSnap finishes the turn at once. Does
// nothing without a player or a positive time step.
void sithModernFacing_TurnToYaw(SithThing* pPlayer, float targetYaw, float secDeltaTime, bool bSnap);

// Added: one frame of underwater steering toward a yaw and a pitch, positive up. The pitch stays in
// the original swim limit. Does nothing without a player or a positive time step.
void sithModernFacing_TurnToDirection(SithThing* pPlayer, float targetYaw, float targetPitch, float secDeltaTime);

// Added: the length of a velocity's floor-plane part, in units per second.
float sithModernFacing_GetHorizontalSpeed(const rdVector3* pVelocity);

// Added: turns the player's horizontal velocity by yawDelta degrees and keeps the vertical part.
void sithModernFacing_RotateVelocity(SithThing* pPlayer, float yawDelta);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNFACING_H
