// Added: Keep pushing blocks; see sithPushChain.h.
#include "sithPushChain.h"

#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>

#include <rdroid/Math/rdVector.h>

#include <std/General/std.h>
#include <std/General/stdConfig.h>

#include <math.h>

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
#define SITHPUSHCHAIN_SUPPORTED 1
#else
#define SITHPUSHCHAIN_SUPPORTED 0
#endif

// A push moves the block 0.2 units; the last animation step may leave it a little short.
#define SITHPUSHCHAIN_MIN_DISTANCE       0.15f
#define SITHPUSHCHAIN_MAX_DISTANCE       0.25f
#define SITHPUSHCHAIN_MAX_OFFSET         0.02f   // sideways, and up or down, over one push
#define SITHPUSHCHAIN_MAX_REST_MOVE      0.001f  // sideways, after the push has ended
#define SITHPUSHCHAIN_MAX_REST_SINK      0.0005f // down without a floor: the block falls
#define SITHPUSHCHAIN_SECDETACHEDWAIT    0.05f   // enough for a falling block to show it
#define SITHPUSHCHAIN_SECMAXWAIT         1.4f    // the animation the chain leaves out takes this long
#define SITHPUSHCHAIN_MATCH_DOT          0.99f
#define SITHPUSHCHAIN_MAXCOGS            8u

typedef struct sSithPushChain
{
    bool bActive;
    bool bPull;
    bool bWaiting;   // the push is over, the next one has not started
    bool bBlockDone; // the block animation has ended and its scripts got their message
    SithThing* pBlock;
    uint32_t blockSignature;
    int blockCollideType; // the block's own type; the push animation takes it away and puts it back
    rdVector3 moveNorm;   // from Indy to the block
    rdVector3 startPos;
    rdVector3 donePos;
    float secDetached; // the block has had no floor contact for this long
    float secWaiting;
    int numTicksSinceDone;
} SithPushChain;

static int sithPushChain_bEnabled = SITHPUSHCHAIN_SUPPORTED;
static SithPushChain sithPushChain_chain;

void sithPushChain_LoadConfig(void)
{
#if SITHPUSHCHAIN_SUPPORTED
    sithPushChain_bEnabled = stdConfig_HasStarted()
        ? stdConfig_GetBool(SITHPUSHCHAIN_CFG_GAMEPLAY_KEEPPUSHING, true) != 0
        : 1;
#else
    sithPushChain_bEnabled = 0;
#endif
}

int sithPushChain_IsEnabled(void)
{
    return sithPushChain_bEnabled;
}

void J3DAPI sithPushChain_SetEnabled(int bEnabled)
{
#if SITHPUSHCHAIN_SUPPORTED
    const int bNewValue = bEnabled != 0;
    if ( bNewValue == sithPushChain_bEnabled )
    {
        return;
    }

    sithPushChain_bEnabled = bNewValue;
    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetBool(SITHPUSHCHAIN_CFG_GAMEPLAY_KEEPPUSHING, bNewValue);
    }
#else
    J3D_UNUSED(bEnabled);
    sithPushChain_bEnabled = 0;
#endif
}

void sithPushChain_Reset(void)
{
    STD_ZEROMEM(&sithPushChain_chain, sizeof(sithPushChain_chain));
}

void J3DAPI sithPushChain_Stop(SithThing* pThing)
{
    if ( sithPushChain_chain.bWaiting && pThing && pThing->moveStatus == SITHPLAYERMOVE_PUSHPULL_READY )
    {
        pThing->moveStatus = SITHPLAYERMOVE_STILL;
    }

    sithPushChain_Reset();
}

void J3DAPI sithPushChain_PrepareSave(SithThing* pThing)
{
    if ( sithPushChain_chain.bWaiting )
    {
        sithPushChain_Stop(pThing);
    }
}

void J3DAPI sithPushChain_Begin(const SithThing* pThing, SithThing* pBlock, const rdVector3* pMoveNorm, bool bPull)
{
    sithPushChain_Reset();
    if ( !sithPushChain_bEnabled || pThing != sithPlayer_g_pLocalPlayerThing || !pBlock )
    {
        return;
    }

    sithPushChain_chain.bActive          = true;
    sithPushChain_chain.bPull            = bPull;
    sithPushChain_chain.pBlock           = pBlock;
    sithPushChain_chain.blockSignature   = pBlock->signature;
    sithPushChain_chain.blockCollideType = (int)pBlock->collide.type;
    sithPushChain_chain.moveNorm         = *pMoveNorm;
    sithPushChain_chain.startPos         = pBlock->pos;
}

// Activate and the direction this chain started with. Forward wins over back, as in the press.
static bool sithPushChain_IsInputHeld(void)
{
    if ( !sithControl_GetKey(SITHCONTROL_ACT2, NULL) )
    {
        return false;
    }

    bool bForward = false;
    bool bBack    = false;
    sithModernControls_ReadTankKeys(&bForward, &bBack);
    return sithPushChain_chain.bPull ? (bBack && !bForward) : bForward;
}

// Nothing else has taken Indy over, neither during the push nor after it.
static bool sithPushChain_IsPlayerFree(const SithThing* pThing)
{
    const SithActorInfo* pActor = &pThing->thingInfo.actorInfo;
    if ( (pThing->flags & (SITH_TF_DYING | SITH_TF_DESTROYED | SITH_TF_DISABLED)) != 0
        || pThing->moveType != SITH_MT_PHYSICS
        || (pActor->flags & (SITH_AF_CONTROLSDISABLED | SITH_AF_IMMOBILE)) != 0
        || (sithCamera_g_stateFlags & SITHCAMERA_STATE_CUTSCENE) != 0 )
    {
        return false;
    }

    if ( pActor->bForceMovePlay )
    {
        return pThing->moveStatus == (sithPushChain_chain.bPull ? SITHPLAYERMOVE_PULLING : SITHPLAYERMOVE_PUSHING);
    }

    // The end of a push clears the cutscene mode it set, so a set one belongs to a script.
    const SithThingMoveStatus status = sithPushChain_chain.bWaiting
        ? SITHPLAYERMOVE_PUSHPULL_READY
        : SITHPLAYERMOVE_STILL;
    return pThing->moveStatus == status
        && !sithPlayerControls_g_bCutsceneMode
        && !pActor->bControlsDisabled
        && pThing->attach.flags != 0
        && pThing->pInSector
        && (pThing->pInSector->flags & (SITH_SECTOR_UNDERWATER | SITH_SECTOR_AETHERIUM)) == 0;
}

static bool sithPushChain_IsBlockValid(void)
{
    const SithThing* pBlock = sithPushChain_chain.pBlock;
    return pBlock->type != SITH_THING_FREE
        && pBlock->signature == sithPushChain_chain.blockSignature
        && pBlock->pInSector
        && (pBlock->flags & SITH_TF_MOVABLE) != 0
        && (pBlock->flags & (SITH_TF_DISABLED | SITH_TF_DYING | SITH_TF_DESTROYED)) == 0;
}

// The block ended where a push ends. Anything else means a script moved it.
static bool sithPushChain_IsPushDistanceRight(void)
{
    const rdVector3* pNorm = &sithPushChain_chain.moveNorm;
    rdVector3 moved;
    rdVector_Sub3(&moved, &sithPushChain_chain.donePos, &sithPushChain_chain.startPos);

    const float along    = (moved.x * pNorm->x + moved.y * pNorm->y) * (sithPushChain_chain.bPull ? -1.0f : 1.0f);
    const float sideways = moved.x * pNorm->y - moved.y * pNorm->x;
    return along >= SITHPUSHCHAIN_MIN_DISTANCE
        && along <= SITHPUSHCHAIN_MAX_DISTANCE
        && fabsf(sideways) <= SITHPUSHCHAIN_MAX_OFFSET
        && fabsf(moved.z) <= SITHPUSHCHAIN_MAX_OFFSET;
}

// The block rests where the push left it.
static bool sithPushChain_IsBlockResting(void)
{
    const SithThing* pBlock = sithPushChain_chain.pBlock;
    rdVector3 moved;
    rdVector_Sub3(&moved, &pBlock->pos, &sithPushChain_chain.donePos);

    if ( fabsf(moved.x) > SITHPUSHCHAIN_MAX_REST_MOVE
        || fabsf(moved.y) > SITHPUSHCHAIN_MAX_REST_MOVE
        || fabsf(moved.z) > SITHPUSHCHAIN_MAX_OFFSET )
    {
        return false;
    }

    return pBlock->attach.flags != 0 || moved.z >= -SITHPUSHCHAIN_MAX_REST_SINK;
}

// A handler of the block's arrival on a floor surface below it that has not finished, such as one
// that sleeps before it locks the block. The search is the one sithAnimate sends the message with.
static bool sithPushChain_IsFloorScriptRunning(void)
{
    const SithThing* pBlock = sithPushChain_chain.pBlock;
    if ( !sithCollision_BeginReadOnlySearch() )
    {
        return false;
    }

    const rdVector3 moveNorm = { 0.0f, 0.0f, -1.0f };
    sithCollision_SearchForCollisions(pBlock->pInSector, NULL, &pBlock->pos, &moveNorm,
        pBlock->collide.movesize * 4.0f, pBlock->collide.movesize / 2.0f, 0x2812);

    bool bRunning = false;
    SithCollision* pCollision;
    while ( !bRunning && (pCollision = sithCollision_PopStack()) != NULL )
    {
        if ( (pCollision->type & SITHCOLLISION_WORLD) == 0
            || !pCollision->pSurfaceCollided
            || (pCollision->pSurfaceCollided->flags & SITH_SURFACE_COGLINKED) == 0 )
        {
            continue;
        }

        SithCog* apCogs[SITHPUSHCHAIN_MAXCOGS];
        const size_t numCogs = sithCog_GetSurfaceMessageCogs(pCollision->pSurfaceCollided, pBlock,
            SITHCOG_MSG_ENTERED, apCogs, STD_ARRAYLEN(apCogs));
        for ( size_t i = 0; i < numCogs && i < STD_ARRAYLEN(apCogs); ++i )
        {
            if ( apCogs[i]->status != SITHCOG_STATUS_STOPPED )
            {
                bRunning = true;
                break;
            }
        }
    }

    sithCollision_DecreaseStackLevel();
    sithCollision_EndReadOnlySearch();
    return bRunning;
}

void J3DAPI sithPushChain_Update(SithThing* pThing, float secDeltaTime)
{
    SithPushChain* pChain = &sithPushChain_chain;
    if ( !pChain->bActive )
    {
        return;
    }

    if ( !sithPushChain_bEnabled
        || !pThing
        || sithTime_IsPaused()
        || !sithPushChain_IsPlayerFree(pThing)
        || !sithPushChain_IsBlockValid()
        || !sithPushChain_IsInputHeld() )
    {
        sithPushChain_Stop(pThing);
        return;
    }

    if ( pChain->bBlockDone )
    {
        ++pChain->numTicksSinceDone;
        pChain->secDetached = pChain->pBlock->attach.flags == 0 ? pChain->secDetached + secDeltaTime : 0.0f;
    }
    else if ( (int)pChain->pBlock->collide.type == pChain->blockCollideType )
    {
        pChain->bBlockDone = true;
        pChain->donePos    = pChain->pBlock->pos;
        if ( !sithPushChain_IsPushDistanceRight() )
        {
            sithPushChain_Stop(pThing);
            return;
        }
    }

    if ( pChain->bBlockDone && !sithPushChain_IsBlockResting() )
    {
        sithPushChain_Stop(pThing);
        return;
    }

    if ( pThing->thingInfo.actorInfo.bForceMovePlay )
    {
        return;
    }

    // The block is done at the latest in this tick, on the last frame of Indy's animation. One that
    // isn't never will be: something in Indy's way cut his push short.
    if ( !pChain->bBlockDone )
    {
        sithPushChain_Stop(pThing);
        return;
    }

    if ( pChain->bWaiting )
    {
        // The longest wait was already over on the last tick and still no push started.
        if ( pChain->secWaiting >= SITHPUSHCHAIN_SECMAXWAIT )
        {
            sithPushChain_Stop(pThing);
            return;
        }

        pChain->secWaiting += secDeltaTime;
        return;
    }

    // Still in the push/pull state: the Modern movement doesn't turn him and he doesn't walk.
    pChain->bWaiting   = true;
    pThing->moveStatus = SITHPLAYERMOVE_PUSHPULL_READY;
}

bool sithPushChain_IsWaiting(void)
{
    return sithPushChain_chain.bWaiting;
}

bool J3DAPI sithPushChain_IsNextDue(const SithThing* pThing)
{
    const SithPushChain* pChain = &sithPushChain_chain;

    // The tick after the block's last one has run its physics and the level scripts.
    if ( !pChain->bWaiting || pChain->numTicksSinceDone < 1 )
    {
        return false;
    }

    if ( pChain->pBlock->attach.flags == 0 && pChain->secDetached < SITHPUSHCHAIN_SECDETACHEDWAIT )
    {
        return false;
    }

    // The same animation can't start again before its old track is gone.
    if ( pThing->pPuppetState
        && sithPuppet_GetModeTrack(pThing, pChain->bPull ? SITHPUPPETSUBMODE_PULLITEM : SITHPUPPETSUBMODE_PUSHITEM) )
    {
        return false;
    }

    return pChain->secWaiting >= SITHPUSHCHAIN_SECMAXWAIT || !sithPushChain_IsFloorScriptRunning();
}

bool J3DAPI sithPushChain_Matches(const SithThing* pBlock, const rdVector3* pMoveNorm)
{
    return sithPushChain_chain.bActive
        && pBlock == sithPushChain_chain.pBlock
        && rdVector_Dot3(pMoveNorm, &sithPushChain_chain.moveNorm) > SITHPUSHCHAIN_MATCH_DOT;
}

bool sithPushChain_IsPull(void)
{
    return sithPushChain_chain.bPull;
}
