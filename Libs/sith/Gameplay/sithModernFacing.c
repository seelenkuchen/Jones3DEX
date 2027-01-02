// Added: Indy's facing for the Modern movement (ADR-0029): yaw readout, the floor and swim turns, and
// the horizontal velocity that follows a turn.
#include "sithModernFacing.h"

#include <sith/Gameplay/sithPlayerControls.h>

#include <rdroid/Math/rdMatrix.h>

#include <std/General/stdMath.h>

#include <math.h>

#define SITHMODERNCONTROL_TURN_SPEED          1080.0f // degrees per second toward the target facing
#define SITHMODERNCONTROL_TURN_EASE_ANGLE     10.0f   // scale the step down below this angle
#define SITHMODERNCONTROL_SWIM_YAW_SPEED      360.0f // degrees per second toward the camera direction
#define SITHMODERNCONTROL_SWIM_PITCH_SPEED    180.0f // degrees per second toward the camera direction
#define SITHMODERNCONTROL_SWIM_EASE_ANGLE     10.0f  // ease the last degrees of a swim turn
#define SITHMODERNCONTROL_SWIM_SNAP_ANGLE     1.0f   // finish the last degree instead of a blind spot

// Added: a floor-plane yaw in the engine's convention: 0 faces +Y and positive turns left.
float sithModernFacing_GetYaw(const rdMatrix34* pOrient)
{
    float length = sqrtf(pOrient->lvec.x * pOrient->lvec.x + pOrient->lvec.y * pOrient->lvec.y);
    if ( length < 0.001f )
    {
        return 0.0f;
    }

    return STDMATH_TODEGREESF(atan2f(-pOrient->lvec.x, pOrient->lvec.y));
}

// Added: the yaw from one floor position to another in the engine's convention.
float sithModernFacing_GetDirectionYaw(const rdVector3* pFrom, const rdVector3* pTo)
{
    return STDMATH_TODEGREESF(atan2f(-(pTo->x - pFrom->x), pTo->y - pFrom->y));
}

// Added: rotate Indy's facing toward a target heading the way the original turn does, about the
// world up axis. A large change or a move from standing snaps the facing in one update; short
// angles ease down so the facing settles without overshoot or jitter.
void sithModernFacing_TurnToYaw(SithThing* pPlayer, float targetYaw, float secDeltaTime, bool bSnap)
{
    if ( !pPlayer || secDeltaTime <= 0.0f )
    {
        return;
    }

    float currentYaw = sithModernFacing_GetYaw(&pPlayer->orient);
    float delta      = stdMath_NormalizeAngleAcute(targetYaw - currentYaw);
    float angle      = fabsf(delta);
    if ( angle <= SITHMODERNCONTROL_ZERO_EPSILON )
    {
        return;
    }

    float step = SITHMODERNCONTROL_TURN_SPEED * secDeltaTime;
    if ( bSnap || step > angle )
    {
        step = angle;
    }

    // Added: ease the last few degrees so a changing target does not make the facing snap.
    if ( !bSnap && angle < SITHMODERNCONTROL_TURN_EASE_ANGLE )
    {
        step *= angle / SITHMODERNCONTROL_TURN_EASE_ANGLE;
    }

    rdVector3 turn = { 0.0f, delta > 0.0f ? step : -step, 0.0f };
    rdMatrix_PreRotate34(&pPlayer->orient, &turn);
    rdMatrix_Normalize34(&pPlayer->orient);
}

// Added: underwater swim steering. The target is a 3D direction, so the call rotates yaw about
// the world up and pitch about the local right axis the way the original swim code does. The
// pitch limit is the original swim code's, and short angles ease so the facing settles.
void sithModernFacing_TurnToDirection(SithThing* pPlayer, float targetYaw, float targetPitch, float secDeltaTime)
{
    if ( !pPlayer || secDeltaTime <= 0.0f )
    {
        return;
    }

    rdVector3 pyr;
    rdMatrix_ExtractAngles34(&pPlayer->orient, &pyr);

    float maxPitch = sithPlayerControls_GetSwimMaxPitchAngle();
    targetPitch    = STDMATH_CLAMP(targetPitch, -maxPitch, maxPitch);

    float yawDelta = stdMath_NormalizeAngleAcute(targetYaw - pyr.yaw);
    float yawAngle = fabsf(yawDelta);
    if ( yawAngle > SITHMODERNCONTROL_ZERO_EPSILON )
    {
        float step = SITHMODERNCONTROL_SWIM_YAW_SPEED * secDeltaTime;
        if ( step > yawAngle )
        {
            step = yawAngle;
        }

        if ( yawAngle < SITHMODERNCONTROL_SWIM_EASE_ANGLE )
        {
            step *= yawAngle / SITHMODERNCONTROL_SWIM_EASE_ANGLE;
        }

        // Added: the sine table cannot represent a step this close to 360 degrees, so the last
        // degree finishes instead of leaving a sub-degree residual.
        if ( yawAngle < SITHMODERNCONTROL_SWIM_SNAP_ANGLE )
        {
            step = yawAngle;
        }

        rdVector3 turn = { 0.0f, yawDelta > 0.0f ? step : -step, 0.0f };
        rdMatrix_PostRotate34(&pPlayer->orient, &turn);
    }

    float pitchDelta = targetPitch - pyr.pitch;
    float pitchAngle = fabsf(pitchDelta);
    if ( pitchAngle > SITHMODERNCONTROL_ZERO_EPSILON )
    {
        float step = SITHMODERNCONTROL_SWIM_PITCH_SPEED * secDeltaTime;
        if ( step > pitchAngle )
        {
            step = pitchAngle;
        }

        if ( pitchAngle < SITHMODERNCONTROL_SWIM_EASE_ANGLE )
        {
            step *= pitchAngle / SITHMODERNCONTROL_SWIM_EASE_ANGLE;
        }

        if ( pitchAngle < SITHMODERNCONTROL_SWIM_SNAP_ANGLE )
        {
            step = pitchAngle;
        }

        rdVector3 turn = { pitchDelta > 0.0f ? step : -step, 0.0f, 0.0f };
        rdMatrix_PreRotate34(&pPlayer->orient, &turn);
    }

    rdMatrix_Normalize34(&pPlayer->orient);
}

float sithModernFacing_GetHorizontalSpeed(const rdVector3* pVelocity)
{
    return sqrtf(pVelocity->x * pVelocity->x + pVelocity->y * pVelocity->y);
}

// Added: rotate the horizontal velocity by the same yaw the facing turned this frame, so the
// old momentum follows the new facing instead of carrying across it. The vertical velocity stays.
void sithModernFacing_RotateVelocity(SithThing* pPlayer, float yawDelta)
{
    if ( fabsf(yawDelta) <= SITHMODERNCONTROL_ZERO_EPSILON )
    {
        return;
    }

    float sinYaw, cosYaw;
    stdMath_SinCos(yawDelta, &sinYaw, &cosYaw);

    rdVector3* pVelocity = &pPlayer->moveInfo.physics.velocity;
    float x = pVelocity->x;
    float y = pVelocity->y;
    pVelocity->x = cosYaw * x - sinYaw * y;
    pVelocity->y = sinYaw * x + cosYaw * y;
}
