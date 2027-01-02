// Added: Faster moves, drawing and putting away; see sithFastMount.h.
#include "sithFastMount.h"

#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#include <rdroid/Engine/rdPuppet.h>

// Both scopes only live during one message, so nothing has to be reset or saved.
static const SithThing* sithFastMount_pChangeThing;
static float sithFastMount_secPrevMountWait;
static bool sithFastMount_bTrackStarted;
static float sithFastMount_sleepSpeed = 1.0f;

void J3DAPI sithFastMount_BeginChange(const SithThing* pThing)
{
    if ( !sithFasterMoves_IsEnabled() || pThing->type != SITH_THING_PLAYER )
    {
        return;
    }

    sithFastMount_pChangeThing     = pThing;
    sithFastMount_secPrevMountWait = sithWeapon_GetMountWait();
    sithFastMount_bTrackStarted    = false;
}

void sithFastMount_EndChange(void)
{
    const float secWait = sithWeapon_GetMountWait() - sithTime_g_secGameTime;
    if ( sithFastMount_pChangeThing
        && sithFastMount_bTrackStarted
        && sithWeapon_GetMountWait() != sithFastMount_secPrevMountWait
        && secWait > 0.0f )
    {
        sithWeapon_SetMountWait(secWait / SITHFASTERMOVES_SPEED);
    }

    sithFastMount_pChangeThing = NULL;
}

void J3DAPI sithFastMount_TrackStarted(SithThing* pThing, int trackNum)
{
    if ( trackNum < 0 || !sithFastMount_pChangeThing || pThing != sithFastMount_pChangeThing )
    {
        return;
    }

    rdPuppet_SetPlaybackSpeed(pThing->renderData.pPuppet, trackNum, SITHFASTERMOVES_SPEED);
    sithFastMount_bTrackStarted = true;
}

void J3DAPI sithFastMount_BeginMarker(const SithThing* pThing, int trackNum)
{
    if ( sithFasterMoves_IsEnabled() && pThing->type == SITH_THING_PLAYER )
    {
        sithFastMount_sleepSpeed = J3DMAX(pThing->renderData.pPuppet->aTracks[trackNum].playbackSpeed, 1.0f);
    }
}

void sithFastMount_EndMarker(void)
{
    sithFastMount_sleepSpeed = 1.0f;
}

float J3DAPI sithFastMount_ScaleSleep(float secWait)
{
    return sithFastMount_sleepSpeed > 1.0f ? secWait / sithFastMount_sleepSpeed : secWait;
}
