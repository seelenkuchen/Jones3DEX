// Added: Faster moves on a ledge; see sithLedgeStep.h.
#include "sithLedgeStep.h"

#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/World/sithWorld.h>

#include <rdroid/Engine/rdPuppet.h>
#include <rdroid/Math/rdMath.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <math.h>

// The original ledge search of a sideways step (sithPlayerControls_FindLedgeInDirection).
#define SITHLEDGESTEP_HAND_HEIGHT     0.12f
#define SITHLEDGESTEP_SEARCH_DISTANCE 0.1f
#define SITHLEDGESTEP_SEARCH_RADIUS   0.0049999999f
#define SITHLEDGESTEP_NORMAL_DOT      0.89999998f

// Where a grab puts Indy (sithPlayerActions_GrabLedge).
#define SITHLEDGESTEP_HANG_HEIGHT     0.118f
#define SITHLEDGESTEP_WALL_DISTANCE   0.024f

#define SITHLEDGESTEP_MAX_CORRECTION  0.01f // a ledge that would move him further isn't the one he holds
#define SITHLEDGESTEP_BLEND_TIME      0.1f

typedef struct sSithLedgeStepHold
{
    SithSurface* pSurf; // NULL for a ledge of a thing
    SithThing* pThing;
    rdFace* pFace;
    rdModel3Mesh* pMesh;
} SithLedgeStepHold;

// The track of a running sideways step, or NULL.
static rdPuppetTrack* sithLedgeStep_GetTrack(const SithThing* pThing, int* pTrackNum, bool* pbRight)
{
    if ( pThing->type != SITH_THING_PLAYER
        || pThing->moveStatus != SITHPLAYERMOVE_HANGING
        || !pThing->thingInfo.actorInfo.bForceMovePlay
        || !pThing->pPuppetState )
    {
        return NULL;
    }

    const SithPuppetTrack* pTrack = sithPuppet_GetModeTrack(pThing, SITHPUPPETSUBMODE_HANGSHIMRIGHT);
    *pbRight = pTrack != NULL;
    if ( !pTrack )
    {
        pTrack = sithPuppet_GetModeTrack(pThing, SITHPUPPETSUBMODE_HANGSHIMLEFT);
    }

    if ( !pTrack )
    {
        return NULL;
    }

    *pTrackNum = pTrack->trackNum;
    return &pThing->renderData.pPuppet->aTracks[pTrack->trackNum];
}

// A stopped step pauses and fades out; nothing else does that to one.
static bool sithLedgeStep_IsStopping(const rdPuppetTrack* pTrack)
{
    return (pTrack->status & RDPUPPET_TRACK_PAUSED) != 0 && (pTrack->status & RDPUPPET_TRACK_FADEOUT) != 0;
}

// Right wins over left, as in the original move code.
static bool sithLedgeStep_IsDirectionHeld(bool bRight)
{
    SithModernTankKeys keys;
    sithModernControls_ReadTankKeys(&keys);
    return bRight ? keys.bTurnRight : (keys.bTurnLeft && !keys.bTurnRight);
}

// Whether a grab of this ledge would leave Indy where he is, apart from a small correction.
static bool sithLedgeStep_IsAtHold(const SithThing* pThing, const SithLedgeStepHold* pHold)
{
    float topZ;
    rdVector3 normal;
    rdVector3 vertex;
    if ( pHold->pSurf )
    {
        topZ   = sithPlayerActions_GetLedgeSurfaceGrabPosZ(pHold->pSurf);
        normal = pHold->pSurf->face.normal;
        vertex = sithWorld_g_pCurrentWorld->aVertices[pHold->pSurf->face.aVertices[0]];
    }
    else
    {
        topZ = pHold->pThing->pos.z + sithPlayerActions_GetLedgeThingGrabPosZ(pHold->pThing, pHold->pFace, pHold->pMesh);
        rdMatrix_TransformVector34(&normal, &pHold->pFace->normal, &pHold->pThing->orient);
        rdMatrix_TransformVector34(&vertex, &pHold->pMesh->apVertices[pHold->pFace->aVertices[0]], &pHold->pThing->orient);
        rdVector_Add3Acc(&vertex, &pHold->pThing->pos);
    }

    const rdVector3 handPos  = { pThing->pos.x, pThing->pos.y, topZ };
    const float wallDistance = rdMath_DistancePointToPlane(&handPos, &normal, &vertex);
    return fabsf(topZ - SITHLEDGESTEP_HANG_HEIGHT - pThing->pos.z) <= SITHLEDGESTEP_MAX_CORRECTION
        && fabsf(wallDistance - SITHLEDGESTEP_WALL_DISTANCE) <= SITHLEDGESTEP_MAX_CORRECTION;
}

// The ledge he holds in front of the hands. The attached wall decides what fits, as in the original search.
// Two ledges can lie on top of each other there, so each hit is checked for its height and distance.
static bool sithLedgeStep_FindHold(const SithThing* pThing, SithLedgeStepHold* pHold)
{
    rdVector3 startPos = pThing->pos;
    startPos.z += SITHLEDGESTEP_HAND_HEIGHT;

    SithSector* pStartSector = sithCollision_FindSectorInRadius(pThing->pInSector, &pThing->pos, &startPos, 0.0f);
    if ( !pStartSector )
    {
        return false;
    }

    bool bFound = false;
    sithCollision_SearchForCollisions(pStartSector, (SithThing*)pThing, &startPos, &pThing->orient.lvec,
        SITHLEDGESTEP_SEARCH_DISTANCE, SITHLEDGESTEP_SEARCH_RADIUS, 0xA00);

    SithCollision* pCollision;
    while ( !bFound && (pCollision = sithCollision_PopStack()) != NULL )
    {
        if ( (pCollision->type & SITHCOLLISION_WORLD) != 0
            && (pThing->attach.flags & SITH_ATTACH_CLIMBSURFACE) != 0
            && pCollision->pSurfaceCollided
            && (pCollision->pSurfaceCollided->flags & SITH_SURFACE_LEDGE) != 0 )
        {
            bFound = rdVector_Dot3(&pThing->attach.attachedToStructure.pSurfaceAttached->face.normal,
                &pCollision->pSurfaceCollided->face.normal) >= SITHLEDGESTEP_NORMAL_DOT;
            *pHold = (SithLedgeStepHold){ .pSurf = pCollision->pSurfaceCollided };
        }
        else if ( (pCollision->type & SITHCOLLISION_THING) != 0
            && (pThing->attach.flags & SITH_ATTACH_THINGFACE) != 0
            && pCollision->pFaceCollided
            && pCollision->pThingCollided == pThing->attach.attachedToStructure.pThingAttached )
        {
            bFound = (pCollision->pFaceCollided->flags & RD_FF_3DO_LEDGE) != 0;
            *pHold = (SithLedgeStepHold){ NULL, pCollision->pThingCollided, pCollision->pFaceCollided, pCollision->pMeshCollided };
        }

        bFound = bFound && sithLedgeStep_IsAtHold(pThing, pHold);
    }

    sithCollision_DecreaseStackLevel();
    return bFound;
}

static void sithLedgeStep_Stop(SithThing* pThing, int trackNum, const SithLedgeStepHold* pHold)
{
    sithPlayerActions_GrabLedge(pThing, 0.0f, pHold->pSurf, pHold->pFace, pHold->pMesh, pHold->pThing);

    // The step's animation stays on top of the hanging pose and fades. Its end finishes the move in the
    // original code, which restores the collision size.
    rdPuppet_FadeOutTrack(pThing->renderData.pPuppet, trackNum, SITHLEDGESTEP_BLEND_TIME);
    rdPuppet_SetStatus(pThing->renderData.pPuppet, trackNum, RDPUPPET_TRACK_PAUSED);
}

void J3DAPI sithLedgeStep_Update(SithThing* pThing, bool bFast)
{
    if ( !sithFasterMoves_IsEnabled() )
    {
        return;
    }

    const float speed = bFast ? SITHFASTERMOVES_SPEED : 1.0f;
    if ( pThing->moveStatus == SITHPLAYERMOVE_PULLINGUP )
    {
        // Only the pull-up from hanging; the one from a climbing wall has its own animation and speed.
        sithPuppet_SetModeSpeed(pThing, SITHPUPPETSUBMODE_MOUNTLEDGE, speed);
        return;
    }

    int trackNum;
    bool bRight;
    rdPuppetTrack* pTrack = sithLedgeStep_GetTrack(pThing, &trackNum, &bRight);
    if ( !pTrack || sithLedgeStep_IsStopping(pTrack) )
    {
        return;
    }

    rdPuppet_SetPlaybackSpeed(pThing->renderData.pPuppet, trackNum, speed);

    // In the tick that starts a step, the keys still hold this tick's translated input.
    SithLedgeStepHold hold;
    if ( pTrack->curFrame > 0.0f
        && !sithLedgeStep_IsDirectionHeld(bRight)
        && sithLedgeStep_FindHold(pThing, &hold) )
    {
        sithLedgeStep_Stop(pThing, trackNum, &hold);
    }
}

void J3DAPI sithLedgeStep_HoldStop(SithThing* pThing)
{
    int trackNum;
    bool bRight;
    const rdPuppetTrack* pTrack = sithLedgeStep_GetTrack(pThing, &trackNum, &bRight);
    if ( pTrack && sithLedgeStep_IsStopping(pTrack) )
    {
        // The sideways way inside the fading animation shrinks; the start position takes it up.
        rdVector_Sub3(&pThing->forceMoveStartPos, &pThing->pos, &pThing->renderData.paJointMatrices->dvec);
    }
}

void J3DAPI sithLedgeStep_PrepareSave(SithThing* pThing)
{
    int trackNum;
    bool bRight;
    const rdPuppetTrack* pTrack = pThing ? sithLedgeStep_GetTrack(pThing, &trackNum, &bRight) : NULL;
    if ( pTrack && sithLedgeStep_IsStopping(pTrack) )
    {
        sithPuppet_FinishForceMove(pThing, /*bStopTracks=*/1);
    }
}
