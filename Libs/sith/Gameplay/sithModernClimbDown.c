// Added: climbing down an edge with the Modern movement (ADR-0029): the gestures from standing and the
// running edge's last stretch.
#include "sithModernClimbDown.h"
#include "sithModernFacing.h"
#include "sithModernMode.h"

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Gameplay/sithPlayerActions.h>

#include <std/General/stdMath.h>

#include <math.h>

#define SITHMODERNCONTROL_CLIMBDOWN_BEHIND 135.0f // Added: more than this from Indy's facing is behind him
#define SITHMODERNCONTROL_CLIMBDOWN_AHEAD  45.0f  // Added: within this of Indy's facing is into the drop
#define SITHMODERNCONTROL_CLIMBDOWN_HOLD   0.25f  // Added: seconds the into-the-drop push must be held
#define SITHMODERNCONTROL_CLIMBDOWN_SPEED  0.01f  // Added: stopped at the edge, in units per second

static float sithModernClimbDown_secAhead; // Added: owner report 2026-11-29: held push into the drop
static bool sithModernClimbDown_bAheadTried; // Added: the held push already checked this edge
static bool sithModernClimbDown_bRunEdgeSeen; // Added: running ahead with a hangable ledge just past him

// Added: owner report 2026-11-29: with the Modern movement the original Back from still never
// sees the key, so a stand at an edge needs its own climb-down gestures. The decision is pure:
// behind is the original semantics, a back quick-step is the same check, and a push into the drop
// needs a short hold so a normal first step off the edge does not turn Indy around.
SithModernClimbDown sithModernControls_ClimbDownGesture(float headingDeltaDeg, bool bStill, bool bBackStep,
    float secHeldAhead)
{
    if ( !bStill )
    {
        return SITHMODERNCLIMBDOWN_NONE;
    }

    if ( bBackStep )
    {
        return SITHMODERNCLIMBDOWN_BEHIND;
    }

    float delta = fabsf(headingDeltaDeg);
    if ( delta > SITHMODERNCONTROL_CLIMBDOWN_BEHIND )
    {
        return SITHMODERNCLIMBDOWN_BEHIND;
    }

    if ( delta <= SITHMODERNCONTROL_CLIMBDOWN_AHEAD
        && secHeldAhead >= SITHMODERNCONTROL_CLIMBDOWN_HOLD )
    {
        return SITHMODERNCLIMBDOWN_AHEAD;
    }

    return SITHMODERNCLIMBDOWN_NONE;
}

// Added: a running push into the drop is checked right away, every frame. Running does not stop at
// the walking edge check, so waiting for a hold would let Indy run off the edge.
bool sithModernControls_ShouldCheckRunningEdge(float headingDeltaDeg, bool bRun, bool bOnGround)
{
    return bRun
        && bOnGround
        && fabsf(headingDeltaDeg) <= SITHMODERNCONTROL_CLIMBDOWN_AHEAD;
}

// Added: the running edge's last stretch. He keeps running while the push stays ahead on the
// ground and a ledge is still there one frame ahead; the moment the prediction leaves the band he
// climbs down. Jump, leaving the ground, or turning away cancels it for the original code.
SithModernRunEdge sithModernControls_RunEdgeStep(bool bJump, bool bRunAhead, bool bOnGround,
    bool bLedgeNextFrame)
{
    if ( bJump )
    {
        return SITHMODERNRUNEDGE_CANCEL;
    }

    if ( !bOnGround || !bRunAhead )
    {
        return SITHMODERNRUNEDGE_CANCEL;
    }

    if ( !bLedgeNextFrame )
    {
        return SITHMODERNRUNEDGE_CLIMB;
    }

    return SITHMODERNRUNEDGE_KEEP_RUNNING;
}

// Added: a released stick, a move, or leaving the ground breaks the held push and lets a later
// press try the edge again.
void sithModernClimbDown_Reset(void)
{
    sithModernClimbDown_secAhead    = 0.0f;
    sithModernClimbDown_bAheadTried = false;

    // Added: the running edge's last stretch lives on the same camera-relative, grounded path.
    sithModernClimbDown_bRunEdgeSeen = false;
}

// Added: the original Back-from-still switch, unchanged. The check itself keeps its weapon guard.
static bool sithModernClimbDown_TryClimbDown(SithThing* pPlayer)
{
    switch ( sithPlayerActions_CheckClimbDownWall(pPlayer) )
    {
        case 1:
            sithPlayerActions_ClimbDownToClimb(pPlayer, /*bAngled=*/0);
            return true;

        case 2:
            sithPlayerActions_ClimbDownToHang(pPlayer);
            return true;

        case 3:
            sithPlayerActions_ClimbDownToClimb(pPlayer, /*bAngled=*/1);
            return true;

        default:
            return false;
    }
}

// Added: the one-frame prediction. The original climb-down check only passes in a short band, so
// look where he would be one and a half frames ahead at the current run speed. A ledge still there
// means keep running; the band ending means it is time to climb down now.
static bool sithModernClimbDown_RunEdgeLedgeNextFrame(SithThing* pPlayer, float secDeltaTime)
{
    const rdVector3 savedPos     = pPlayer->pos;
    SithSector* pSavedSector     = pPlayer->pInSector;
    const rdMatrix34 savedOrient = pPlayer->orient;

    rdVector3 next = savedPos;
    next.x += pPlayer->moveInfo.physics.velocity.x * secDeltaTime * 1.5f;
    next.y += pPlayer->moveInfo.physics.velocity.y * secDeltaTime * 1.5f;

    rdVector3 nextCopy = next;
    SithSector* pNextSector = sithCollision_FindSectorInRadius(
        pSavedSector, &savedPos, &nextCopy, 0.0f);
    if ( !pNextSector )
    {
        return false;
    }

    pPlayer->pos       = next;
    pPlayer->pInSector = pNextSector;
    sithModernFacing_TurnToYaw(pPlayer, sithModernFacing_GetYaw(&savedOrient) + 180.0f,
        secDeltaTime, /*bSnap=*/true);
    const bool bLedge = sithPlayerActions_CheckClimbDownWall(pPlayer) != 0;

    pPlayer->pos       = savedPos;
    pPlayer->pInSector = pSavedSector;
    pPlayer->orient    = savedOrient;
    return bLedge;
}

// Added: one frame of the armed running last stretch. It predicts the next frame's ledge and
// either keeps running, cancels for the original code, or climbs down now from the real position.
// Returns true when the climb-down owns the frame.
static bool sithModernClimbDown_UpdateRunEdge(SithThing* pPlayer, float playerYaw, bool bRunAhead,
    float secDeltaTime)
{
    if ( !sithModernClimbDown_bRunEdgeSeen )
    {
        return false;
    }

    const bool bJump     = sithControl_GetKey(SITHCONTROL_JUMP, NULL) != 0;
    const bool bOnGround = pPlayer->attach.flags != 0
        && !pPlayer->thingInfo.actorInfo.bForceMovePlay;

    bool bLedgeNextFrame = false;
    if ( !bJump && bOnGround && bRunAhead )
    {
        bLedgeNextFrame = sithModernClimbDown_RunEdgeLedgeNextFrame(pPlayer, secDeltaTime);
    }

    switch ( sithModernControls_RunEdgeStep(bJump, bRunAhead, bOnGround, bLedgeNextFrame) )
    {
        case SITHMODERNRUNEDGE_CANCEL:
            // Added: jump, released stick, or leaving the ground; the original code owns it.
            sithModernClimbDown_bRunEdgeSeen = false;
            return false;

        case SITHMODERNRUNEDGE_CLIMB:
        {
            // Added: the band ends this frame; stop at the edge and run the climb-down.
            sithModernClimbDown_bRunEdgeSeen     = false;
            pPlayer->moveInfo.physics.velocity.x = 0.0f;
            pPlayer->moveInfo.physics.velocity.y = 0.0f;
            rdMatrix34 savedOrient = pPlayer->orient;
            sithModernFacing_TurnToYaw(pPlayer, playerYaw + 180.0f, secDeltaTime, /*bSnap=*/true);
            if ( sithModernClimbDown_TryClimbDown(pPlayer) )
            {
                return true;
            }

            // Added: the edge is gone; restore his facing and let the update continue.
            pPlayer->orient = savedOrient;
            return false;
        }

        case SITHMODERNRUNEDGE_KEEP_RUNNING:
        default:
            return false;
    }
}

// Added: one frame of an armed last stretch. Returns true when the climb-down owns the frame.
static bool sithModernClimbDown_UpdateLastStretch(SithThing* pPlayer, const SithModernInput* pIn,
    float inMagnitude, const SithModernOutput* pOut, float secDeltaTime)
{
    const float playerYaw = pIn->playerYaw;

    // Added: a running push that found a hangable ledge just past him gets one short last
    // stretch. He keeps his velocity and keys, so the original run handler still sees a jump and
    // leaps; the moment next frame would leave the hang band he climbs down instead.
    if ( sithModernClimbDown_bRunEdgeSeen )
    {
        const bool bRunAhead = inMagnitude >= SITHMODERNCONTROL_ZERO_EPSILON
            && pOut->bTurnTowardTarget
            && pPlayer->pInSector != NULL
            && pPlayer->thingInfo.actorInfo.pPlayer != NULL
            && sithModernControls_ShouldCheckRunningEdge(
                fabsf(stdMath_NormalizeAngleAcute(pOut->targetYaw - playerYaw)),
                pOut->run.bPressed, pPlayer->attach.flags != 0);

        if ( sithModernClimbDown_UpdateRunEdge(pPlayer, playerYaw, bRunAhead, secDeltaTime) )
        {
            return true;
        }
    }

    return false;
}

// Added: one frame of the climb-down gestures. Returns true when the climb-down owns the frame.
static bool sithModernClimbDown_UpdateGesture(SithThing* pPlayer, const SithModernInput* pIn,
    float inMagnitude, const SithModernOutput* pOut, float secDeltaTime)
{
    const SithModernControlMode mode = pIn->mode;
    const float playerYaw            = pIn->playerYaw;

    // Added: owner report 2026-11-29: climbing down to hang works with the Modern movement again.
    // The camera-relative movement overrides Back from still, so from standing this runs the
    // original edge check with Indy's back to the drop, from a back quick-step, or after a short
    // held push into the drop. The check and the climb-down functions are unchanged; a success
    // owns the frame, before the facing turn and the movement keys.
    if ( mode == SITHMODERNCONTROL_MODE_CAMERA_RELATIVE
        && !pIn->bLocked
        && !sithModernMode_IsSwimming(pPlayer)
        && !pPlayer->thingInfo.actorInfo.bForceMovePlay
        && pPlayer->attach.flags != 0
        && pPlayer->pInSector != NULL
        && pPlayer->thingInfo.actorInfo.pPlayer != NULL
        && inMagnitude >= SITHMODERNCONTROL_ZERO_EPSILON
        && (!pIn->bQuickStepHeld || pOut->quickStep == SITHMODERNSTEP_BACK) )
    {
        const bool bStill    = pPlayer->moveStatus == SITHPLAYERMOVE_STILL;
        const bool bBackStep = pOut->quickStep == SITHMODERNSTEP_BACK;

        float headingDelta = 0.0f;
        bool bAheadHeld    = false;
        bool bRunAhead     = false;
        if ( !bBackStep )
        {
            headingDelta = fabsf(stdMath_NormalizeAngleAcute(pOut->targetYaw - playerYaw));
            bRunAhead    = sithModernControls_ShouldCheckRunningEdge(
                headingDelta, pOut->run.bPressed, pPlayer->attach.flags != 0);

            // Added: a running push toward the drop checks at once, every frame. On a hit, keep
            // his exact facing and start the last stretch without touching his velocity or keys,
            // so the original run jump still works; on a miss, restore the facing and keep
            // running, so the check repeats as he reaches the edge. A jump wins outright.
            if ( bRunAhead && sithControl_GetKey(SITHCONTROL_JUMP, NULL) == 0 )
            {
                rdMatrix34 savedOrient = pPlayer->orient;
                sithModernFacing_TurnToYaw(pPlayer, playerYaw + 180.0f, secDeltaTime, /*bSnap=*/true);

                if ( sithPlayerActions_CheckClimbDownWall(pPlayer) != 0 )
                {
                    // Added: keep the exact facing and arm the last stretch. Even on this arming
                    // frame, climb now if the next frame would already leave the hang band.
                    pPlayer->orient = savedOrient;
                    if ( !sithModernClimbDown_bRunEdgeSeen )
                    {
                        sithModernClimbDown_bRunEdgeSeen = true;
                        if ( sithModernClimbDown_UpdateRunEdge(
                                pPlayer, playerYaw, bRunAhead, secDeltaTime) )
                        {
                            return true;
                        }
                    }
                }
                else
                {
                    pPlayer->orient = savedOrient;
                }
            }

            bAheadHeld = bStill
                && headingDelta <= SITHMODERNCONTROL_CLIMBDOWN_AHEAD
                && sithModernFacing_GetHorizontalSpeed(&pPlayer->moveInfo.physics.velocity)
                    < SITHMODERNCONTROL_CLIMBDOWN_SPEED;
        }

        // Added: the running last stretch keeps its armed state; do not clear it while he runs on.
        if ( !bAheadHeld )
        {
            if ( !(sithModernClimbDown_bRunEdgeSeen && bRunAhead) )
            {
                sithModernClimbDown_Reset();
            }
        }
        else if ( !sithModernClimbDown_bAheadTried )
        {
            sithModernClimbDown_secAhead += secDeltaTime > 0.0f ? secDeltaTime : 0.0f;
        }

        SithModernClimbDown gesture = sithModernControls_ClimbDownGesture(
            headingDelta, bStill, bBackStep, sithModernClimbDown_secAhead);

        if ( gesture == SITHMODERNCLIMBDOWN_AHEAD )
        {
            rdMatrix34 savedOrient = pPlayer->orient;
            sithModernFacing_TurnToYaw(pPlayer, playerYaw + 180.0f, secDeltaTime, /*bSnap=*/true);
            if ( sithModernClimbDown_TryClimbDown(pPlayer) )
            {
                return true;
            }

            // Added: no edge here; restore the exact facing and wait for the push to be released.
            pPlayer->orient                 = savedOrient;
            sithModernClimbDown_bAheadTried = true;
            sithModernClimbDown_secAhead    = 0.0f;
        }
        else if ( gesture == SITHMODERNCLIMBDOWN_BEHIND )
        {
            if ( sithModernClimbDown_TryClimbDown(pPlayer) )
            {
                return true;
            }
        }
    }

    return false;
}

bool sithModernClimbDown_Update(SithThing* pPlayer, const SithModernInput* pIn, float inMagnitude,
    const SithModernOutput* pOut, float secDeltaTime)
{
    return sithModernClimbDown_UpdateLastStretch(pPlayer, pIn, inMagnitude, pOut, secDeltaTime)
        || sithModernClimbDown_UpdateGesture(pPlayer, pIn, inMagnitude, pOut, secDeltaTime);
}
