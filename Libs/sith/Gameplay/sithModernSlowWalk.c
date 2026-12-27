// Added: the Modern keyboard style's slow-walk steps (ADR-0029, amendment 2026-12-27).
#include "sithModernSlowWalk.h"

#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>

// Added: true while the continuous backpedal was started by the slow-walk rule.
static bool sithModernSlowWalk_bBackpedal;

SithModernSlowWalk sithModernSlowWalk_Decide(const SithModernSlowWalkInput* pIn)
{
    if ( !pIn
        || !pIn->bModernKeyboard
        || !pIn->bGroundedCameraRelative
        || !pIn->bFromKeys
        || !pIn->bWalking
        || pIn->bLocked
        || pIn->bQuickStepHeld
        || pIn->bSwimming
        || pIn->bCrawling
        || pIn->bVehicle )
    {
        return SITHMODERNSLOWWALK_NONE;
    }

    const int y = (pIn->bForward ? 1 : 0) - (pIn->bBack ? 1 : 0);
    const int x = (pIn->bRight ? 1 : 0) - (pIn->bLeft ? 1 : 0);
    if ( y > 0 )
    {
        return SITHMODERNSLOWWALK_FORWARD;
    }

    if ( y < 0 )
    {
        return SITHMODERNSLOWWALK_BACK;
    }

    if ( x < 0 )
    {
        return SITHMODERNSLOWWALK_SIDEWAYS_LEFT;
    }

    if ( x > 0 )
    {
        return SITHMODERNSLOWWALK_SIDEWAYS_RIGHT;
    }

    return SITHMODERNSLOWWALK_NONE;
}

SithModernSlowWalk sithModernSlowWalk_Evaluate(const SithThing* pPlayer, SithModernControlMode mode,
    bool bModernKeyboard, bool bFromKeys, bool bWalking, bool bLocked, bool bQuickStepHeld,
    bool bSwimming, bool bForward, bool bBack, bool bLeft, bool bRight)
{
    SithModernSlowWalkInput in = { 0 };
    in.bModernKeyboard         = bModernKeyboard;
    in.bGroundedCameraRelative = mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE
        && pPlayer != NULL
        && pPlayer->attach.flags != 0;
    in.bFromKeys       = bFromKeys;
    in.bWalking        = bWalking;
    in.bLocked         = bLocked;
    in.bQuickStepHeld  = bQuickStepHeld;
    in.bSwimming       = bSwimming;
    in.bCrawling       = pPlayer != NULL
        && pPlayer->moveStatus == SITHPLAYERMOVE_CRAWLIDLE;
    in.bVehicle        = sithPlayerControls_GetVehicleBoardedThing() != NULL;
    in.bForward        = bForward;
    in.bBack           = bBack;
    in.bLeft           = bLeft;
    in.bRight          = bRight;
    return sithModernSlowWalk_Decide(&in);
}

bool sithModernSlowWalk_HandleActive(SithModernSlowWalk decision, bool bLocked, SithThing* pPlayer)
{
    if ( !sithPlayerActions_IsTimedStepActive() )
    {
        sithModernSlowWalk_bBackpedal = false;
        return false;
    }

    if ( !sithModernSlowWalk_bBackpedal )
    {
        return false;
    }

    if ( !sithPlayerActions_IsBackpedalActive() )
    {
        sithModernSlowWalk_bBackpedal = false;
        return false;
    }

    if ( decision == SITHMODERNSLOWWALK_BACK && !bLocked )
    {
        return true;
    }

    // Added: a release, Shift release or another direction ends the backward walk in this frame.
    sithPlayerActions_StopTimedStep(pPlayer);
    sithModernSlowWalk_bBackpedal = false;
    return true;
}

static void sithModernSlowWalk_ClearMoveKeys(SithModernOutput* pOut)
{
    pOut->forward           = (SithModernKey){ false, 0.0f };
    pOut->back              = (SithModernKey){ false, 0.0f };
    pOut->turnLeft          = (SithModernKey){ false, 0.0f };
    pOut->turnRight         = (SithModernKey){ false, 0.0f };
    pOut->bTurnTowardTarget = true;
    pOut->targetYaw         = 0.0f;
}

bool sithModernSlowWalk_Apply(SithThing* pPlayer, SithModernSlowWalk decision, float cameraYaw,
    SithModernOutput* pOut)
{
    if ( !pPlayer || !pOut )
    {
        return false;
    }

    if ( decision == SITHMODERNSLOWWALK_SIDEWAYS_LEFT
        || decision == SITHMODERNSLOWWALK_SIDEWAYS_RIGHT )
    {
        sithModernSlowWalk_ClearMoveKeys(pOut);
        pOut->targetYaw = cameraYaw;
        if ( decision == SITHMODERNSLOWWALK_SIDEWAYS_LEFT )
        {
            pOut->strafeLeft = (SithModernKey){ true, 1.0f };
        }
        else
        {
            pOut->strafeRight = (SithModernKey){ true, 1.0f };
        }

        return false;
    }

    if ( decision == SITHMODERNSLOWWALK_BACK )
    {
        sithModernSlowWalk_ClearMoveKeys(pOut);
        pOut->targetYaw = cameraYaw;
        if ( !sithPlayerActions_IsBackpedalActive() )
        {
            sithPlayerActions_StartBackpedal(pPlayer);
        }

        sithModernSlowWalk_bBackpedal = sithPlayerActions_IsBackpedalActive();
        return sithModernSlowWalk_bBackpedal;
    }

    return false;
}
