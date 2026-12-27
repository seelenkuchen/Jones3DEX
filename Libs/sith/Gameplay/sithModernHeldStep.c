// Added: the Modern held quick-step and slow-walk tap state and tracking (ADR-0029, amendment
// 2026-12-27).
#include "sithModernHeldStep.h"
#include "sithModernStepHold.h"

#include <sith/Gameplay/sithPlayerActions.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <std/General/stdMath.h>

#include <math.h>

#define SITHMODERNHELDSTEP_TURN_EPSILON 0.0001f
// Added: a free original sidestep moved Indy 0.0465 units from forceMoveStartPos when the force
// move ended in the running game (measured 2026-12-27). A wall or block leaves less than 0.01.
#define SITHMODERNHELDSTEP_SIDESTEP_MIN_DISTANCE 0.01f

typedef enum eSithModernHeldStepTracked
{
    SITHMODERNHELDSTEP_TRACKED_NONE = 0,
    SITHMODERNHELDSTEP_TRACKED_QUICK_TIMED,
    SITHMODERNHELDSTEP_TRACKED_QUICK_SIDESTEP,
    SITHMODERNHELDSTEP_TRACKED_SLOW_TAP,
} SithModernHeldStepTracked;

static SithModernStepHold sithModernHeldStep_quickStepHold;
static SithModernStepHold sithModernHeldStep_slowTapHold;
static SithModernHeldStepTracked sithModernHeldStep_trackedStep;

// Added: true while the original sidestep force move for a tracked left or right quick-step runs.
static bool sithModernHeldStep_IsSidestepActive(const SithThing* pPlayer)
{
    return pPlayer
        && pPlayer->thingInfo.actorInfo.bForceMovePlay
        && (pPlayer->moveStatus == SITHPLAYERMOVE_STRAFING_LEFT
            || pPlayer->moveStatus == SITHPLAYERMOVE_STRAFING_RIGHT);
}

// Added: run one step. Left and right are the original sidestep force moves; forward and back are
// the shared timed step over the same distance, without a hop or a one-frame move.
static bool sithModernHeldStep_TriggerStep(SithThing* pPlayer, SithModernStep step)
{
    switch ( step )
    {
        case SITHMODERNSTEP_FORWARD:
            sithPlayerActions_StartTimedStep(pPlayer, /*bBackward=*/false);
            return sithPlayerActions_IsTimedStepActive();

        case SITHMODERNSTEP_BACK:
            sithPlayerActions_StartTimedStep(pPlayer, /*bBackward=*/true);
            return sithPlayerActions_IsTimedStepActive();

        case SITHMODERNSTEP_LEFT:
            sithPlayerActions_StrafeLeft(pPlayer);
            return sithModernHeldStep_IsSidestepActive(pPlayer);

        case SITHMODERNSTEP_RIGHT:
            sithPlayerActions_StrafeRight(pPlayer);
            return sithModernHeldStep_IsSidestepActive(pPlayer);

        default:
            return false;
    }
}

// Added: yaw in the engine's convention, 0 faces +Y and positive turns left.
static float sithModernHeldStep_GetYaw(const rdMatrix34* pOrient)
{
    float length = sqrtf(pOrient->lvec.x * pOrient->lvec.x + pOrient->lvec.y * pOrient->lvec.y);
    if ( length < 0.001f )
    {
        return 0.0f;
    }

    return STDMATH_TODEGREESF(atan2f(-pOrient->lvec.x, pOrient->lvec.y));
}

// Added: snap the facing to the pushed direction, as the Modern walk does from standing.
static void sithModernHeldStep_SnapYaw(SithThing* pPlayer, float targetYaw, float secDeltaTime)
{
    if ( !pPlayer || secDeltaTime <= 0.0f )
    {
        return;
    }

    float currentYaw = sithModernHeldStep_GetYaw(&pPlayer->orient);
    float delta      = stdMath_NormalizeAngleAcute(targetYaw - currentYaw);
    if ( fabsf(delta) <= SITHMODERNHELDSTEP_TURN_EPSILON )
    {
        return;
    }

    rdVector3 turn = { 0.0f, delta, 0.0f };
    rdMatrix_PreRotate34(&pPlayer->orient, &turn);
    rdMatrix_Normalize34(&pPlayer->orient);
}

void J3DAPI sithModernHeldStep_Reset(void)
{
    sithModernStepHold_Clear(&sithModernHeldStep_quickStepHold);
    sithModernStepHold_Clear(&sithModernHeldStep_slowTapHold);
    sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_NONE;
}

void J3DAPI sithModernHeldStep_Interrupt(void)
{
    sithModernStepHold_Interrupt(&sithModernHeldStep_quickStepHold);
    sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
    sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_NONE;
}

void J3DAPI sithModernHeldStep_InterruptQuickStep(void)
{
    sithModernStepHold_Interrupt(&sithModernHeldStep_quickStepHold);
}

void sithModernHeldStep_ClearSlowTap(void)
{
    sithModernStepHold_Clear(&sithModernHeldStep_slowTapHold);
}

void sithModernHeldStep_UpdateTracked(SithThing* pPlayer)
{
    if ( sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_NONE )
    {
        return;
    }

    if ( sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_QUICK_TIMED
        || sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_SLOW_TAP )
    {
        const bool bQuick = sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_QUICK_TIMED;
        bool bFinished = false;
        if ( sithPlayerActions_IsTimedStepActive() )
        {
            if ( !sithPlayerActions_IsTimedStepFinishing() )
            {
                return;
            }

            sithPlayerActions_StopTimedStep(pPlayer);
            bFinished = true;
        }

        if ( sithPlayerActions_WasTimedStepBlocked() )
        {
            if ( bQuick )
            {
                sithModernStepHold_NoteBlocked(&sithModernHeldStep_quickStepHold);
            }
            else
            {
                sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
            }
        }
        else if ( !bFinished )
        {
            // Added: the step was cancelled outside the held-step module; end the repeat.
            if ( bQuick )
            {
                sithModernStepHold_Interrupt(&sithModernHeldStep_quickStepHold);
            }
            else
            {
                sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
            }
        }

        sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_NONE;
        return;
    }

    if ( sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_QUICK_SIDESTEP )
    {
        if ( sithModernHeldStep_IsSidestepActive(pPlayer) )
        {
            return;
        }

        // Added: the original sidestep travels about 0.0465 units, not 0.1; only a step that
        // barely moved (a wall or block) counts as blocked.
        rdVector3 delta;
        rdVector_Sub3(&delta, &pPlayer->pos, &pPlayer->forceMoveStartPos);
        float moved = rdVector_Len3(&delta);
        if ( moved + 0.0001f < SITHMODERNHELDSTEP_SIDESTEP_MIN_DISTANCE )
        {
            sithModernStepHold_NoteBlocked(&sithModernHeldStep_quickStepHold);
        }

        sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_NONE;
    }
}

bool sithModernHeldStep_UpdateQuickStep(const SithModernHeldStepQuickInput* pIn)
{
    if ( !pIn || !pIn->pPlayer )
    {
        return false;
    }

    if ( !pIn->bQuickStepHeld )
    {
        sithModernStepHold_Clear(&sithModernHeldStep_quickStepHold);
    }
    else if ( !pIn->bCameraRelative )
    {
        sithModernStepHold_Interrupt(&sithModernHeldStep_quickStepHold);
    }
    else if ( !pIn->bAboveRearm )
    {
        sithModernStepHold_Clear(&sithModernHeldStep_quickStepHold);
    }

    if ( !pIn->bCameraRelative || !pIn->bAboveRearm )
    {
        return false;
    }

    SithModernStepHoldInput holdIn;
    holdIn.step        = pIn->step;
    holdIn.bStepRunning = sithPlayerActions_IsTimedStepActive()
        || sithModernHeldStep_IsSidestepActive(pIn->pPlayer);
    holdIn.secDeltaTime = pIn->secDeltaTime;
    return sithModernStepHold_Update(&sithModernHeldStep_quickStepHold, &holdIn)
        != SITHMODERNSTEPHOLD_NONE;
}

bool sithModernHeldStep_StartQuickStep(SithThing* pPlayer, SithModernStep step)
{
    const bool bStarted = sithModernHeldStep_TriggerStep(pPlayer, step);
    sithModernStepHold_NoteAttempt(&sithModernHeldStep_quickStepHold, step, bStarted);
    if ( bStarted )
    {
        sithModernHeldStep_trackedStep = (step == SITHMODERNSTEP_LEFT || step == SITHMODERNSTEP_RIGHT)
            ? SITHMODERNHELDSTEP_TRACKED_QUICK_SIDESTEP
            : SITHMODERNHELDSTEP_TRACKED_QUICK_TIMED;
    }
    else
    {
        sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_NONE;
    }

    return bStarted;
}

bool sithModernHeldStep_HandleModeNone(SithThing* pPlayer, bool bQuickStepHeld,
    bool bSlowKeyHeld, float secDeltaTime)
{
    // Added: a quick-step sidestep is a force move, which the classifier reports as none.
    // Keep its hold time and tracked step while the force move runs.
    if ( sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_QUICK_SIDESTEP
        && sithModernHeldStep_IsSidestepActive(pPlayer) )
    {
        if ( bQuickStepHeld )
        {
            SithModernStepHoldInput holdIn;
            holdIn.step        = sithModernHeldStep_quickStepHold.lastStep;
            holdIn.bStepRunning = true;
            holdIn.secDeltaTime = secDeltaTime;
            sithModernStepHold_Update(&sithModernHeldStep_quickStepHold, &holdIn);
        }
        else
        {
            sithModernStepHold_Clear(&sithModernHeldStep_quickStepHold);
        }

        return true;
    }

    if ( sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_QUICK_TIMED
        || sithModernHeldStep_trackedStep == SITHMODERNHELDSTEP_TRACKED_SLOW_TAP )
    {
        sithPlayerActions_CancelTimedStep(); // Added: a jump or forced move ends the step
    }

    if ( bQuickStepHeld )
    {
        sithModernStepHold_Interrupt(&sithModernHeldStep_quickStepHold);
    }
    else
    {
        sithModernStepHold_Clear(&sithModernHeldStep_quickStepHold);
    }

    if ( bSlowKeyHeld )
    {
        sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
    }
    else
    {
        sithModernStepHold_Clear(&sithModernHeldStep_slowTapHold);
    }

    sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_NONE;
    return false;
}

SithModernStep sithModernHeldStep_UpdateSlowTap(const SithModernHeldStepTapInput* pIn,
    bool* pbHandOver)
{
    if ( pbHandOver )
    {
        *pbHandOver = false;
    }

    if ( !pIn || !pIn->pPlayer )
    {
        return SITHMODERNSTEP_NONE;
    }

    SithModernStep tapStep = SITHMODERNSTEP_NONE;
    if ( pIn->bShiftSlowWalk && pIn->slowWalk == SITHMODERNSLOWWALK_FORWARD )
    {
        tapStep = SITHMODERNSTEP_FORWARD;
    }
    else if ( pIn->bShiftSlowWalk && pIn->slowWalk == SITHMODERNSLOWWALK_BACK )
    {
        tapStep = SITHMODERNSTEP_BACK;
    }

    if ( tapStep == SITHMODERNSTEP_NONE )
    {
        if ( pIn->bForwardKey || pIn->bBackKey )
        {
            // Added: a direction already held outside the slow walk does not become a tap when
            // Shift is pressed or the modifier is released.
            sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
        }
        else
        {
            sithModernStepHold_Clear(&sithModernHeldStep_slowTapHold);
        }

        return SITHMODERNSTEP_NONE;
    }

    if ( !sithModernHeldStep_slowTapHold.bLatched )
    {
        const bool bStepRunning = sithPlayerActions_IsTimedStepActive()
            || sithModernHeldStep_IsSidestepActive(pIn->pPlayer);
        if ( pIn->pPlayer->moveStatus != SITHPLAYERMOVE_STILL || bStepRunning )
        {
            sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
        }
        else
        {
            SithModernStepHoldInput tapIn = { tapStep, /*bStepRunning=*/false, pIn->secDeltaTime };
            if ( sithModernStepHold_Update(&sithModernHeldStep_slowTapHold, &tapIn)
                == SITHMODERNSTEPHOLD_START_FIRST )
            {
                return tapStep;
            }
        }
    }
    else if ( sithModernHeldStep_slowTapHold.bRepeating )
    {
        const bool bStepRunning = sithPlayerActions_IsTimedStepActive()
            || sithModernHeldStep_IsSidestepActive(pIn->pPlayer);
        SithModernStepHoldInput tapIn = { tapStep, bStepRunning, pIn->secDeltaTime };
        if ( sithModernStepHold_Update(&sithModernHeldStep_slowTapHold, &tapIn)
            == SITHMODERNSTEPHOLD_START_REPEAT )
        {
            // Added: hand over to the continuous slow walk or backward walk.
            sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
            if ( pbHandOver )
            {
                *pbHandOver = true;
            }
        }
        else if ( pbHandOver
            && sithPlayerActions_IsTimedStepActive()
            && sithModernHeldStep_slowTapHold.secHeld + 0.0001f
                >= SITHMODERNSTEPHOLD_HOLD_SECONDS )
        {
            // Added: held past the hold time while the tap step still runs; hand over now without
            // waiting for the step's own end.
            sithModernStepHold_Interrupt(&sithModernHeldStep_slowTapHold);
            *pbHandOver = true;
        }
    }

    return SITHMODERNSTEP_NONE;
}

bool sithModernHeldStep_StartSlowTap(SithThing* pPlayer, SithModernStep step,
    float cameraYaw, SithModernOutput* pOut, float secDeltaTime)
{
    if ( !pPlayer || step == SITHMODERNSTEP_NONE )
    {
        return false;
    }

    if ( step == SITHMODERNSTEP_FORWARD )
    {
        // Added: a forward tap turns to the pushed direction first, as walking does.
        if ( pOut )
        {
            sithModernHeldStep_SnapYaw(pPlayer, pOut->targetYaw, secDeltaTime);
        }
    }
    else
    {
        if ( pOut )
        {
            pOut->forward           = (SithModernKey){ false, 0.0f };
            pOut->back              = (SithModernKey){ false, 0.0f };
            pOut->turnLeft          = (SithModernKey){ false, 0.0f };
            pOut->turnRight         = (SithModernKey){ false, 0.0f };
            pOut->bTurnTowardTarget = true;
            pOut->targetYaw         = cameraYaw;
        }
        sithModernHeldStep_SnapYaw(pPlayer, cameraYaw, secDeltaTime);
    }

    const bool bStarted = sithModernHeldStep_TriggerStep(pPlayer, step);
    sithModernStepHold_NoteAttempt(&sithModernHeldStep_slowTapHold, step, bStarted);
    if ( bStarted )
    {
        sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_SLOW_TAP;
    }
    else
    {
        sithModernHeldStep_trackedStep = SITHMODERNHELDSTEP_TRACKED_NONE;
    }

    return bStarted;
}
