// Added: Faster moves, crouching; see sithCrouchTurn.h.
#include "sithCrouchTurn.h"

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/World/sithSoundClass.h>

#include <rdroid/Engine/rdPuppet.h>

// The sizes and heights of the original moves.
#define SITHCROUCHTURN_MOVESIZE_CRAWL 0.02f
#define SITHCROUCHTURN_MOVESIZE_STAND 0.039999999f
#define SITHCROUCHTURN_CRAWL_DEPTH    0.045f // Indy's position is this much lower in the crawl
#define SITHCROUCHTURN_STAND_ROOM     0.115f // the room above the crawl position that standing up needs

static bool sithCrouchTurn_bKeyUsed;

void sithCrouchTurn_Reset(void)
{
    sithCrouchTurn_bKeyUsed = false;
}

// The animation track of a running crouch or stand-up move, or NULL.
static rdPuppetTrack* sithCrouchTurn_GetTrack(const SithThing* pThing, bool* pbDownAnim)
{
    if ( !pThing->thingInfo.actorInfo.bForceMovePlay
        || !pThing->pPuppetState
        || (pThing->moveStatus != SITHPLAYERMOVE_STAND_TO_CRAWL && pThing->moveStatus != SITHPLAYERMOVE_CRAWL_TO_STAND) )
    {
        return NULL;
    }

    const SithPuppetTrack* pTrack = sithPuppet_GetModeTrack(pThing, SITHPUPPETSUBMODE_STAND2CRAWL);
    *pbDownAnim = pTrack != NULL;
    if ( !pTrack )
    {
        pTrack = sithPuppet_GetModeTrack(pThing, SITHPUPPETSUBMODE_CRAWL2STAND);
    }

    return pTrack ? &pThing->renderData.pPuppet->aTracks[pTrack->trackNum] : NULL;
}

void J3DAPI sithCrouchTurn_Begin(SithThing* pThing, SithPuppetSubMode submode)
{
    if ( sithFasterMoves_IsEnabled() )
    {
        sithPuppet_SetModeSpeed(pThing, submode, SITHFASTERMOVES_SPEED);
        sithCrouchTurn_bKeyUsed = true;
    }
}

bool sithCrouchTurn_IsKeyFree(void)
{
    return !sithCrouchTurn_bKeyUsed;
}

static bool sithCrouchTurn_TurnUp(SithThing* pThing, bool bDownAnim)
{
    // Indy is somewhere between the two positions, so the room is measured from where the crawl is.
    const float crawlZ = pThing->forceMoveStartPos.z - (bDownAnim ? SITHCROUCHTURN_CRAWL_DEPTH : 0.0f);
    if ( !sithPlayerActions_HasRoomToStand(pThing, crawlZ + SITHCROUCHTURN_STAND_ROOM - pThing->pos.z) )
    {
        return false;
    }

    pThing->collide.movesize = SITHCROUCHTURN_MOVESIZE_STAND;
    pThing->moveStatus       = SITHPLAYERMOVE_CRAWL_TO_STAND;
    sithSoundClass_PlayModeFirst(pThing, SITHSOUNDCLASS_CLIMBONTO);
    return true;
}

static bool sithCrouchTurn_TurnDown(SithThing* pThing)
{
    if ( sithPlayerActions_HasActiveWeapon(pThing)
        || ((pThing->attach.flags & SITH_ATTACH_SURFACE) != 0
            && (pThing->attach.attachedToStructure.pSurfaceAttached->flags & (SITH_SURFACE_SHALLOWWATER | SITH_SURFACE_WATER)) != 0) )
    {
        return false;
    }

    pThing->collide.movesize = SITHCROUCHTURN_MOVESIZE_CRAWL;
    pThing->moveStatus       = SITHPLAYERMOVE_STAND_TO_CRAWL;
    sithSoundClass_PlayModeFirst(pThing, SITHSOUNDCLASS_CLIMBDOWNONTO);
    return true;
}

void J3DAPI sithCrouchTurn_Update(SithThing* pThing)
{
    if ( !sithFasterMoves_IsEnabled() || !sithControl_GetKey(SITHCONTROL_CRAWLTOGGLE, NULL) )
    {
        sithCrouchTurn_bKeyUsed = false;
        return;
    }

    bool bDownAnim;
    if ( sithCrouchTurn_bKeyUsed || !sithCrouchTurn_GetTrack(pThing, &bDownAnim) )
    {
        return;
    }

    // A refused turn leaves the press unused, as the original does when it can't stand up.
    sithCrouchTurn_bKeyUsed = pThing->moveStatus == SITHPLAYERMOVE_STAND_TO_CRAWL
        ? sithCrouchTurn_TurnUp(pThing, bDownAnim)
        : sithCrouchTurn_TurnDown(pThing);
}

void J3DAPI sithCrouchTurn_UpdateTrack(SithThing* pThing)
{
    bool bDownAnim;
    rdPuppetTrack* pTrack = pThing->type == SITH_THING_PLAYER ? sithCrouchTurn_GetTrack(pThing, &bDownAnim) : NULL;
    if ( !pTrack )
    {
        return;
    }

    // A loaded backward track has the speed 1: sithDSS replaces a speed below zero.
    const bool bBackward = bDownAnim != (pThing->moveStatus == SITHPLAYERMOVE_STAND_TO_CRAWL);
    if ( bBackward != (pTrack->playbackSpeed < 0.0f) )
    {
        pTrack->playbackSpeed = bBackward ? -SITHFASTERMOVES_SPEED : SITHFASTERMOVES_SPEED;
    }
}
