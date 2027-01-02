// Added: the Modern movement's pure part (ADR-0029): one frame of gathered input in, the original
// movement keys and the heading out.
#include "sithModernCompute.h"
#include "sithModernFacing.h"

#include <sith/Gameplay/sithPlayerControls.h>

#include <std/General/stdMath.h>

#include <math.h>

#define SITHMODERNCONTROL_RUN_THRESHOLD       0.75f
#define SITHMODERNCONTROL_LOCK_SIDEWAYS       0.5f
#define SITHMODERNCONTROL_QUICKSTEP_THRESHOLD 0.5f // one direction must pass this to step

// Added: turn the camera-relative move vector into the nearest of Indy's four directions. While
// locked the stick is already relative to Indy's facing toward the target, so only the screen
// axes rotate into that facing; otherwise the camera yaw rotates it into the world first.
SithModernStep sithModernCompute_ResolveQuickStep(const SithModernInput* pIn)
{
    float absX = fabsf(pIn->x);
    float absY = fabsf(pIn->y);
    if ( absX < SITHMODERNCONTROL_QUICKSTEP_THRESHOLD
        && absY < SITHMODERNCONTROL_QUICKSTEP_THRESHOLD )
    {
        return SITHMODERNSTEP_NONE;
    }

    float relativeYaw;
    if ( pIn->bLocked )
    {
        relativeYaw = -STDMATH_TODEGREESF(atan2f(pIn->x, pIn->y));
    }
    else
    {
        float worldYaw = pIn->cameraYaw - STDMATH_TODEGREESF(atan2f(pIn->x, pIn->y));
        relativeYaw    = stdMath_NormalizeAngleAcute(worldYaw - pIn->playerYaw);
    }

    if ( relativeYaw >= -45.0f && relativeYaw < 45.0f )
    {
        return SITHMODERNSTEP_FORWARD;
    }

    if ( relativeYaw >= 45.0f && relativeYaw < 135.0f )
    {
        return SITHMODERNSTEP_LEFT;
    }

    if ( relativeYaw >= -135.0f && relativeYaw < -45.0f )
    {
        return SITHMODERNSTEP_RIGHT;
    }

    return SITHMODERNSTEP_BACK;
}

void J3DAPI sithModernControls_Compute(const SithModernInput* pIn, SithModernOutput* pOut)
{
    if ( !pIn || !pOut )
    {
        return;
    }

    *pOut = (SithModernOutput){ 0 };

    if ( pIn->mode == SITHMODERNCONTROL_MODE_NONE )
    {
        return;
    }

    float magnitude = sqrtf(pIn->x * pIn->x + pIn->y * pIn->y);

    if ( pIn->mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE_SWIM )
    {
        // Added: a neutral stick underwater leaves every real key alone, so Classic's JUMP swim
        // and pitch/turn keys still work.
        if ( magnitude < SITHMODERNCONTROL_ZERO_EPSILON )
        {
            return;
        }

        float sinCameraYaw, cosCameraYaw;
        stdMath_SinCos(pIn->cameraYaw, &sinCameraYaw, &cosCameraYaw);

        float sinCameraPitch, cosCameraPitch;
        stdMath_SinCos(pIn->cameraPitch, &sinCameraPitch, &cosCameraPitch);

        // Added: the camera's forward includes its pitch, so stick up dives or rises with the
        // view; its right stays horizontal. Positive pitch is up in both.
        float forwardX = -sinCameraYaw * cosCameraPitch;
        float forwardY = cosCameraYaw * cosCameraPitch;
        float forwardZ = sinCameraPitch;
        float rightX   = cosCameraYaw;
        float rightY   = sinCameraYaw;

        float targetX = rightX * pIn->x + forwardX * pIn->y;
        float targetY = rightY * pIn->x + forwardY * pIn->y;
        float targetZ = forwardZ * pIn->y;

        float horizontal = sqrtf(targetX * targetX + targetY * targetY);
        float targetPitch = horizontal > SITHMODERNCONTROL_ZERO_EPSILON
            ? STDMATH_TODEGREESF(atan2f(targetZ, horizontal))
            : (targetZ >= 0.0f ? 90.0f : -90.0f);

        float maxPitch = sithPlayerControls_GetSwimMaxPitchAngle();
        pOut->targetPitch = STDMATH_CLAMP(targetPitch, -maxPitch, maxPitch);

        pOut->swimForward.bPressed = true;
        pOut->swimForward.amount   = 1.0f;
        pOut->bTurnTowardTarget    = true;
        pOut->targetYaw            = STDMATH_TODEGREESF(atan2f(-targetX, targetY));
        return;
    }

    bool bRun       = pIn->bRunKey || magnitude >= SITHMODERNCONTROL_RUN_THRESHOLD;
    pOut->run.bPressed = bRun;
    pOut->run.amount   = bRun ? 1.0f : 0.0f;

    if ( pIn->mode == SITHMODERNCONTROL_MODE_RELATIVE )
    {
        if ( pIn->y > 0.0f )
        {
            pOut->forward.bPressed = true;
            pOut->forward.amount   = pIn->y;
        }
        else if ( pIn->y < 0.0f )
        {
            pOut->back.bPressed = true;
            pOut->back.amount   = -pIn->y;
        }

        if ( pIn->x < 0.0f )
        {
            pOut->turnLeft.bPressed = true;
            pOut->turnLeft.amount   = -pIn->x;
        }
        else if ( pIn->x > 0.0f )
        {
            pOut->turnRight.bPressed = true;
            pOut->turnRight.amount   = pIn->x;
        }

        return;
    }

    // Added: the quick-step modifier takes the frame. One direction crosses the threshold and
    // starts one step; every other movement key stays off so a held modifier never runs.
    if ( pIn->bQuickStepHeld )
    {
        if ( pIn->bQuickStepAllowed )
        {
            pOut->quickStep = sithModernCompute_ResolveQuickStep(pIn);
        }

        if ( pIn->bLocked && pIn->bHasLockTarget )
        {
            pOut->bTurnTowardTarget = true;
            pOut->targetYaw         = pIn->lockTargetYaw;
        }

        return;
    }

    if ( pIn->bLocked )
    {
        // Added: Indy faces the locked target directly, so the original turn keys stay off.
        if ( pIn->bHasLockTarget )
        {
            pOut->bTurnTowardTarget = true;
            pOut->targetYaw         = pIn->lockTargetYaw;
        }

        // Added: a sideways stick holds the original sidestep key; the original code repeats the
        // step with its own animation and distance while the key stays down.
        // Fixed: walking keys give exactly half a unit, so the keys also step at that magnitude;
        // the stick still needs strictly more than half.
        const bool bSideways = pIn->bFromKeys
            ? fabsf(pIn->x) >= SITHMODERNCONTROL_LOCK_SIDEWAYS - SITHMODERNCONTROL_ZERO_EPSILON
            : fabsf(pIn->x) > SITHMODERNCONTROL_LOCK_SIDEWAYS;
        if ( bSideways && fabsf(pIn->x) > fabsf(pIn->y) )
        {
            if ( pIn->x > 0.0f )
            {
                pOut->strafeRight.bPressed = true;
                pOut->strafeRight.amount   = fabsf(pIn->x);
            }
            else
            {
                pOut->strafeLeft.bPressed = true;
                pOut->strafeLeft.amount   = fabsf(pIn->x);
            }

            return;
        }

        // Added: a backward stick while locked walks back continuously at the locked sidestep
        // speed. The update layer turns it into the shared timed step rather than a back hop.
        if ( pIn->y > SITHMODERNCONTROL_ZERO_EPSILON )
        {
            pOut->forward.bPressed = true;
            pOut->forward.amount   = pIn->y;
        }
        else if ( pIn->y < -SITHMODERNCONTROL_ZERO_EPSILON )
        {
            pOut->back.bPressed = true;
            pOut->back.amount   = -pIn->y;
        }

        return;
    }

    if ( magnitude < SITHMODERNCONTROL_ZERO_EPSILON )
    {
        return;
    }

    float sinCameraYaw, cosCameraYaw;
    stdMath_SinCos(pIn->cameraYaw, &sinCameraYaw, &cosCameraYaw);

    // Added: rotate the screen-space move vector into the world floor plane. Right is +X at yaw 0.
    float targetX = cosCameraYaw * pIn->x - sinCameraYaw * pIn->y;
    float targetY = sinCameraYaw * pIn->x + cosCameraYaw * pIn->y;

    // Added: the movement layer turns the facing directly toward this heading; it never presses
    // the original turn keys in camera-relative mode.
    pOut->bTurnTowardTarget = true;
    pOut->targetYaw         = STDMATH_TODEGREESF(atan2f(-targetX, targetY));
    pOut->forward.bPressed  = true;
    pOut->forward.amount    = magnitude;
}
