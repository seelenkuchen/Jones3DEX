// Added: the Easier climbing alignment of a ground climb-on; see sithClimbAlign.h.
#include "sithClimbAlign.h"

#include <sith/Engine/sithCollision.h>
#include <sith/Gameplay/sithMoveAssist.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWorld.h>

#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMath.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <std/General/std.h>
#include <std/General/stdMath.h>

#include <math.h>

#define SITHCLIMBALIGN_DURATION           0.15f
#define SITHCLIMBALIGN_FACING_DOT         0.5f
#define SITHCLIMBALIGN_WANTED_OFFSET      0.004f
#define SITHCLIMBALIGN_DISTANCE_EPSILON   0.00001f
#define SITHCLIMBALIGN_SIDE_STEP          0.01f
#define SITHCLIMBALIGN_SIDE_TOWARD_STEPS  4
#define SITHCLIMBALIGN_SIDE_AWAY_STEPS    2
#define SITHCLIMBALIGN_HAND_OFFSET        0.02f
#define SITHCLIMBALIGN_1M_RADIUS          0.0099999998f
#define SITHCLIMBALIGN_2M_RADIUS          0.02f
#define SITHCLIMBALIGN_YAW_EPSILON        0.001f
#define SITHCLIMBALIGN_TIME_EPSILON       0.000001f

typedef struct sSithClimbAlignState
{
    bool bActive;
    bool bHasPending;

    SithThing* pThing;
    SithThing* pPendingThing;
    uint32_t signature;
    SithClimbAlignKind pendingKind;
    SithThingMoveStatus moveStatus;

    rdVector3 pendingPos;
    rdVector3 pendingLook;

    float elapsed;
    float duration;
    float startYaw;
    float deltaYaw;
    rdVector3 posDelta;
    rdVector3 appliedDelta;
    rdMatrix34 targetOrient;
} SithClimbAlignState;

static SithClimbAlignState sithClimbAlign_g_state;

static void sithClimbAlign_ResetActive(void)
{
    sithClimbAlign_g_state.bActive = false;
    sithClimbAlign_g_state.pThing  = NULL;
    sithClimbAlign_g_state.signature = 0;
    sithClimbAlign_g_state.moveStatus = SITHPLAYERMOVE_STILL;
    sithClimbAlign_g_state.elapsed = 0.0f;
    sithClimbAlign_g_state.duration = 0.0f;
    sithClimbAlign_g_state.startYaw = 0.0f;
    sithClimbAlign_g_state.deltaYaw = 0.0f;
    sithClimbAlign_g_state.posDelta = rdroid_g_zeroVector3;
    sithClimbAlign_g_state.appliedDelta = rdroid_g_zeroVector3;
}

void sithClimbAlign_Reset(void)
{
    STD_ZEROMEM(&sithClimbAlign_g_state, sizeof(sithClimbAlign_g_state));
    sithClimbAlign_g_state.moveStatus = SITHPLAYERMOVE_STILL;
}

static void sithClimbAlign_BuildOrient(rdMatrix34* pOrient, const rdVector3* pLook)
{
    // Built like sithPlayerActions_GrabLedge: look toward the wall, right across the floor plane.
    pOrient->lvec = *pLook;
    rdVector_Cross3(&pOrient->rvec, &pOrient->lvec, &rdroid_g_zVector3);
    rdVector_Normalize3Acc(&pOrient->rvec);
    rdVector_Cross3(&pOrient->uvec, &pOrient->rvec, &pOrient->lvec);
}

static float sithClimbAlign_GetYaw(const rdVector3* pLook)
{
    float length = sqrtf(pLook->x * pLook->x + pLook->y * pLook->y);
    if ( length < SITHCLIMBALIGN_YAW_EPSILON )
    {
        return 0.0f;
    }

    return STDMATH_TODEGREESF(atan2f(-pLook->x, pLook->y));
}

// Added: neighboring world surfaces can make one wall. A coplanar neighbor counts as the same
// block; one set back from the plane does not.
static int sithClimbAlign_IsSameSurface(const SithSurface* pTarget,
    const SithSurface* pOther)
{
    if ( pTarget == pOther )
    {
        return pOther != NULL;
    }

    if ( !pTarget || !pOther || !sithWorld_g_pCurrentWorld )
    {
        return 0;
    }

    if ( rdVector_Dot3(&pTarget->face.normal, &pOther->face.normal) <= 0.999f )
    {
        return 0;
    }

    const rdVector3* pTargetVert = &sithWorld_g_pCurrentWorld->aVertices[
        pTarget->face.aVertices[0]];
    const rdVector3* pOtherVert = &sithWorld_g_pCurrentWorld->aVertices[
        pOther->face.aVertices[0]];
    const float planeDistance = rdMath_DistancePointToPlane(pOtherVert,
        &pTarget->face.normal, pTargetVert);
    return fabsf(planeDistance) <= 0.001f;
}

static int sithClimbAlign_IsSameTarget(const SithPlayerActionsClimbProbe* pTarget,
    const SithPlayerActionsClimbProbe* pOther)
{
    if ( pTarget->pHitSurface )
    {
        return sithClimbAlign_IsSameSurface(pTarget->pHitSurface, pOther->pHitSurface);
    }

    if ( pTarget->pHitThing )
    {
        return pOther->pHitThing == pTarget->pHitThing;
    }

    return 0;
}

static int sithClimbAlign_TestClimb(SithThing* pThing, SithClimbAlignKind kind,
    const rdVector3* pBasePos, SithSector* pBaseSector, const rdVector3* pDirection,
    SithPlayerActionsClimbProbe* pProbe)
{
    if ( kind == SITHCLIMBALIGN_KIND_2M )
    {
        return sithPlayerActions_CanClimbOn2mEx(pThing, pBasePos, pBaseSector, pDirection, pProbe);
    }

    return sithPlayerActions_CanClimbOn1mEx(pThing, pBasePos, pBaseSector, pDirection, pProbe);
}

static int sithClimbAlign_IsPathFree(SithThing* pThing, const rdVector3* pStart,
    const rdVector3* pEnd, const SithPlayerActionsClimbProbe* pTarget)
{
    rdVector3 moveDir;
    rdVector_Sub3(&moveDir, pEnd, pStart);
    float moveDist = rdVector_Len3(&moveDir);
    if ( moveDist <= 0.0f )
    {
        return 1;
    }

    rdVector_Scale3(&moveDir, &moveDir, 1.0f / moveDist);
    sithCollision_SearchForCollisions(pThing->pInSector, pThing, pStart, &moveDir,
        moveDist, pThing->collide.movesize, 0xA00);

    int bFree = 1;
    SithCollision* pCollision;
    while ( (pCollision = sithCollision_PopStack()) != NULL )
    {
        if ( (pCollision->type & SITHCOLLISION_WORLD) != 0 )
        {
            if ( !sithClimbAlign_IsSameSurface(pTarget->pHitSurface,
                pCollision->pSurfaceCollided) )
            {
                bFree = 0;
                break;
            }
        }
        else if ( (pCollision->type & SITHCOLLISION_THING) != 0 )
        {
            if ( pCollision->pThingCollided != pThing
                && (!pTarget->pHitThing || pCollision->pThingCollided != pTarget->pHitThing) )
            {
                bFree = 0;
                break;
            }
        }
    }

    sithCollision_DecreaseStackLevel();
    return bFree;
}

static int sithClimbAlign_HandFindsBlock(SithThing* pThing, SithClimbAlignKind kind,
    const rdVector3* pCenter, const rdVector3* pRight, const rdVector3* pSquareDir,
    float offset, const SithPlayerActionsClimbProbe* pTarget)
{
    rdVector3 handPos = *pCenter;
    rdVector_MultAcc3(&handPos, pRight, offset);

    const rdVector3 handTarget = handPos;
    SithSector* pSector = sithCollision_FindSectorInRadius(pThing->pInSector, &pThing->pos,
        &handPos, 0.0f);
    if ( !pSector
        || handPos.x != handTarget.x
        || handPos.y != handTarget.y
        || handPos.z != handTarget.z )
    {
        return 0;
    }

    SithPlayerActionsClimbProbe handProbe;
    return sithClimbAlign_TestClimb(pThing, kind, &handPos, pSector, pSquareDir, &handProbe)
        && sithClimbAlign_IsSameTarget(pTarget, &handProbe);
}

static int sithClimbAlign_FindTarget(SithThing* pThing, SithClimbAlignKind kind,
    rdVector3* pOutPos, rdVector3* pOutLook)
{
    if ( !pThing || !pThing->pInSector )
    {
        return 0;
    }

    const rdVector3* pFacing = &pThing->orient.lvec;
    SithPlayerActionsClimbProbe probe;
    if ( !sithClimbAlign_TestClimb(pThing, kind, &pThing->pos, pThing->pInSector, pFacing, &probe)
        || !probe.bHasNormal )
    {
        return 0;
    }

    rdVector3 flatNormal = probe.normal;
    flatNormal.z = 0.0f;
    float flatLength = rdVector_Len3(&flatNormal);
    if ( flatLength <= 0.0f )
    {
        return 0;
    }
    rdVector_Scale3(&flatNormal, &flatNormal, 1.0f / flatLength);

    rdVector3 squareDir = RDVECTOR_NEG3(flatNormal);
    float facingDot = rdVector_Dot3(pFacing, &squareDir);
    if ( facingDot <= SITHCLIMBALIGN_FACING_DOT )
    {
        return 0;
    }

    const float searchRadius = kind == SITHCLIMBALIGN_KIND_2M
        ? SITHCLIMBALIGN_2M_RADIUS : SITHCLIMBALIGN_1M_RADIUS;
    float wallDistance = probe.distance * facingDot
        + searchRadius * rdVector_Dot3(&probe.normal, &flatNormal);
    float wantedDistance = pThing->collide.movesize + SITHCLIMBALIGN_WANTED_OFFSET;

    rdVector3 adjustedBase = pThing->pos;
    if ( wallDistance > wantedDistance + SITHCLIMBALIGN_DISTANCE_EPSILON )
    {
        float moveDist = wallDistance - wantedDistance;
        rdVector_MultAcc3(&adjustedBase, &squareDir, moveDist);
    }

    rdVector3 right;
    rdVector_Cross3(&right, &squareDir, &rdroid_g_zVector3);
    rdVector_Normalize3Acc(&right);

    const float aimSign = rdVector_Dot3(pFacing, &right) < 0.0f ? -1.0f : 1.0f;
    float offsets[1 + SITHCLIMBALIGN_SIDE_TOWARD_STEPS + SITHCLIMBALIGN_SIDE_AWAY_STEPS];
    int numOffsets = 0;
    offsets[numOffsets++] = 0.0f;
    for ( int i = 1; i <= SITHCLIMBALIGN_SIDE_TOWARD_STEPS; ++i )
    {
        offsets[numOffsets++] = aimSign * SITHCLIMBALIGN_SIDE_STEP * (float)i;
    }
    for ( int i = 1; i <= SITHCLIMBALIGN_SIDE_AWAY_STEPS; ++i )
    {
        offsets[numOffsets++] = -aimSign * SITHCLIMBALIGN_SIDE_STEP * (float)i;
    }

    int bFoundFirstGood = 0;
    rdVector3 firstGoodPos = rdroid_g_zeroVector3;
    int bFoundBothHands = 0;
    rdVector3 chosenPos = rdroid_g_zeroVector3;
    for ( int i = 0; i < numOffsets; ++i )
    {
        rdVector3 candidatePos = adjustedBase;
        rdVector_MultAcc3(&candidatePos, &right, offsets[i]);

        const rdVector3 candidateTarget = candidatePos;
        SithSector* pCandidateSector = sithCollision_FindSectorInRadius(pThing->pInSector,
            &pThing->pos, &candidatePos, 0.0f);
        if ( !pCandidateSector
            || candidatePos.x != candidateTarget.x
            || candidatePos.y != candidateTarget.y
            || candidatePos.z != candidateTarget.z )
        {
            continue;
        }

        if ( !sithClimbAlign_IsPathFree(pThing, &pThing->pos, &candidatePos, &probe) )
        {
            continue;
        }

        SithPlayerActionsClimbProbe candidateProbe;
        if ( !sithClimbAlign_TestClimb(pThing, kind, &candidatePos, pCandidateSector,
                &squareDir, &candidateProbe)
            || !sithClimbAlign_IsSameTarget(&probe, &candidateProbe) )
        {
            continue;
        }

        if ( sithClimbAlign_HandFindsBlock(pThing, kind, &candidatePos, &right, &squareDir,
                -SITHCLIMBALIGN_HAND_OFFSET, &probe)
            && sithClimbAlign_HandFindsBlock(pThing, kind, &candidatePos, &right, &squareDir,
                SITHCLIMBALIGN_HAND_OFFSET, &probe) )
        {
            chosenPos      = candidatePos;
            bFoundBothHands = 1;
            break;
        }

        if ( !bFoundFirstGood )
        {
            firstGoodPos    = candidatePos;
            bFoundFirstGood = 1;
        }
    }

    if ( !bFoundBothHands )
    {
        if ( !bFoundFirstGood )
        {
            return 0;
        }
        chosenPos = firstGoodPos;
    }

    *pOutPos  = chosenPos;
    *pOutLook = squareDir;
    return 1;
}

void sithClimbAlign_Prepare(SithThing* pThing, SithClimbAlignKind kind)
{
    sithClimbAlign_g_state.bHasPending    = false;
    sithClimbAlign_g_state.pPendingThing  = NULL;
    sithClimbAlign_g_state.pendingKind    = kind;
    sithClimbAlign_g_state.pendingPos     = rdroid_g_zeroVector3;
    sithClimbAlign_g_state.pendingLook    = rdroid_g_zeroVector3;

    if ( !sithMoveAssist_IsEnabled() )
    {
        return;
    }

    rdVector3 targetPos;
    rdVector3 targetLook;
    if ( !sithClimbAlign_FindTarget(pThing, kind, &targetPos, &targetLook) )
    {
        return;
    }

    sithClimbAlign_g_state.bHasPending   = true;
    sithClimbAlign_g_state.pPendingThing = pThing;
    sithClimbAlign_g_state.pendingKind   = kind;
    sithClimbAlign_g_state.pendingPos    = targetPos;
    sithClimbAlign_g_state.pendingLook   = targetLook;
}

void J3DAPI sithClimbAlign_Start(SithThing* pThing, SithClimbAlignKind kind)
{
    SithClimbAlignState* pState = &sithClimbAlign_g_state;
    if ( !pState->bHasPending
        || pState->pPendingThing != pThing
        || pState->pendingKind != kind )
    {
        return;
    }

    if ( !sithMoveAssist_IsEnabled() || !pThing )
    {
        return;
    }

    const SithThingMoveStatus expectedStatus = kind == SITHCLIMBALIGN_KIND_2M
        ? SITHPLAYERMOVE_PULLINGUP : SITHPLAYERMOVE_PULLINGUP_1M;
    if ( !pThing->thingInfo.actorInfo.bForceMovePlay
        || pThing->moveStatus != expectedStatus )
    {
        return;
    }

    const rdVector3 targetPos  = pState->pendingPos;
    const rdVector3 targetLook = pState->pendingLook;
    pState->bHasPending   = false;
    pState->pPendingThing = NULL;
    pState->pendingPos    = rdroid_g_zeroVector3;
    pState->pendingLook   = rdroid_g_zeroVector3;
    sithClimbAlign_ResetActive();

    pState->bActive    = true;
    pState->pThing     = pThing;
    pState->signature  = pThing->signature;
    pState->moveStatus = expectedStatus;
    pState->elapsed    = 0.0f;
    pState->duration   = SITHCLIMBALIGN_DURATION;
    pState->startYaw   = sithClimbAlign_GetYaw(&pThing->orient.lvec);
    const float targetYaw = sithClimbAlign_GetYaw(&targetLook);
    pState->deltaYaw   = stdMath_NormalizeAngleAcute(targetYaw - pState->startYaw);
    rdVector_Sub3(&pState->posDelta, &targetPos, &pThing->pos);
    pState->appliedDelta = rdroid_g_zeroVector3;

    STD_ZEROMEM(&pState->targetOrient, sizeof(pState->targetOrient));
    sithClimbAlign_BuildOrient(&pState->targetOrient, &targetLook);
}

void J3DAPI sithClimbAlign_Update(SithThing* pThing, float secDeltaTime)
{
    SithClimbAlignState* pState = &sithClimbAlign_g_state;
    if ( !pState->bActive )
    {
        return;
    }

    if ( pThing != pState->pThing )
    {
        return;
    }

    if ( pThing->signature != pState->signature
        || !pThing->thingInfo.actorInfo.bForceMovePlay
        || pThing->moveStatus != pState->moveStatus )
    {
        sithClimbAlign_ResetActive();
        return;
    }

    if ( secDeltaTime <= 0.0f )
    {
        return;
    }

    pState->elapsed += secDeltaTime;
    float t = pState->elapsed / pState->duration;
    bool bDone = false;
    if ( pState->elapsed >= pState->duration - SITHCLIMBALIGN_TIME_EPSILON )
    {
        t     = 1.0f;
        bDone = true;
    }

    rdVector3 newApplied;
    rdVector_Scale3(&newApplied, &pState->posDelta, t);
    rdVector3 delta;
    rdVector_Sub3(&delta, &newApplied, &pState->appliedDelta);
    rdVector_Add3Acc(&pThing->forceMoveStartPos, &delta);
    pState->appliedDelta = bDone ? pState->posDelta : newApplied;

    if ( bDone )
    {
        const rdVector3 dvec = pThing->orient.dvec;
        pThing->orient = pState->targetOrient;
        pThing->orient.dvec = dvec;
    }
    else
    {
        float yaw = pState->startYaw + pState->deltaYaw * t;
        float sinYaw, cosYaw;
        stdMath_SinCos(yaw, &sinYaw, &cosYaw);
        rdVector3 look = { -sinYaw, cosYaw, 0.0f };
        rdMatrix34 orient = pThing->orient;
        sithClimbAlign_BuildOrient(&orient, &look);
        pThing->orient = orient;
    }

    if ( bDone )
    {
        sithClimbAlign_ResetActive();
    }
}
