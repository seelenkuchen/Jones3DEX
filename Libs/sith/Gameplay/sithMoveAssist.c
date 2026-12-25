// Added: Easier climbing's state and air ledge-grab help; see sithMoveAssist.h.
#include "sithMoveAssist.h"

#include <sith/Engine/sithCollision.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWorld.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <std/General/std.h>
#include <std/General/stdConfig.h>

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
#define SITHMOVEASSIST_SUPPORTED 1
#else
#define SITHMOVEASSIST_SUPPORTED 0
#endif

static int sithMoveAssist_bEnabled = SITHMOVEASSIST_SUPPORTED;

void sithMoveAssist_LoadConfig(void)
{
#if SITHMOVEASSIST_SUPPORTED
    if ( stdConfig_HasStarted() )
    {
        sithMoveAssist_bEnabled = stdConfig_GetBool(
            SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, true) != 0;
    }
    else
    {
        sithMoveAssist_bEnabled = 1;
    }
#else
    sithMoveAssist_bEnabled = 0;
#endif
}

int sithMoveAssist_IsEnabled(void)
{
    return sithMoveAssist_bEnabled;
}

void J3DAPI sithMoveAssist_SetEnabled(int bEnabled)
{
#if SITHMOVEASSIST_SUPPORTED
    const int bNewValue = bEnabled != 0;
    if ( bNewValue == sithMoveAssist_bEnabled )
    {
        return;
    }

    sithMoveAssist_bEnabled = bNewValue;
    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetBool(SITHMOVEASSIST_CFG_GAMEPLAY_EASIERMOVES, bNewValue);
    }
#else
    J3D_UNUSED(bEnabled);
    sithMoveAssist_bEnabled = 0;
#endif
}

static void sithMoveAssist_RestoreLedgeMemory(SithSurface* pSurface, rdFace* pFace,
    rdModel3* pModel)
{
    sithPlayerActions_g_pCurHitLedgeSurface   = pSurface;
    sithPlayerActions_g_pCurHitLedgeModelFace = pFace;
    sithPlayerActions_g_pCurHitLedgeModel     = pModel;
}

// Added: true when a normal-direction step from the probe base at probe height reaches the same
// ledge. GrabLedge turns Indy square to the ledge, so the base must be in front of it, not just
// beside its end.
static bool sithMoveAssist_LedgeSquareHit(SithThing* pThing, SithSector* pBaseSector,
    const rdVector3* pBasePos, SithSurface* pLedgeSurf, rdFace* pLedgeFace,
    SithThing* pLedgeThing)
{
    rdVector3 normal;
    if ( pLedgeSurf )
    {
        normal = pLedgeSurf->face.normal;
    }
    else if ( pLedgeFace && pLedgeThing )
    {
        rdMatrix_TransformVector34(&normal, &pLedgeFace->normal, &pLedgeThing->orient);
    }
    else
    {
        return false;
    }

    rdVector3 startPos = *pBasePos;
    startPos.z += 0.090000004f;

    SithSector* pSector = sithCollision_FindSectorInRadius(pBaseSector, pBasePos,
        &startPos, 0.0f);
    if ( !pSector )
    {
        return false;
    }

    const rdVector3 moveNorm = RDVECTOR_NEG3(normal);
    sithCollision_SearchForCollisions(pSector, pThing, &startPos, &moveNorm,
        SITHMOVEASSIST_LEDGE_SQUARE_REACH, 0.0049999999f, 0xA00);

    bool bHit = false;
    SithCollision* pCollision;
    while ( (pCollision = sithCollision_PopStack()) != NULL )
    {
        if ( pLedgeSurf )
        {
            if ( (pCollision->type & SITHCOLLISION_WORLD) != 0
                && pCollision->pSurfaceCollided == pLedgeSurf )
            {
                bHit = true;
                break;
            }
        }
        else if ( (pCollision->type & SITHCOLLISION_THING) != 0
            && pCollision->pFaceCollided == pLedgeFace
            && pCollision->pThingCollided == pLedgeThing )
        {
            bHit = true;
            break;
        }
    }

    sithCollision_DecreaseStackLevel();
    return bHit;
}

// Added: the sideways way between the current position and a side probe base must be free of
// world surfaces and other things.
static bool sithMoveAssist_IsSideStepFree(SithThing* pThing, const rdVector3* pSideDir)
{
    sithCollision_SearchForCollisions(pThing->pInSector, pThing, &pThing->pos, pSideDir,
        SITHMOVEASSIST_LEDGE_SIDE_OFFSET, pThing->collide.movesize, 0xA00);

    bool bFree = true;
    SithCollision* pCollision;
    while ( (pCollision = sithCollision_PopStack()) != NULL )
    {
        if ( (pCollision->type & SITHCOLLISION_WORLD) != 0 )
        {
            bFree = false;
            break;
        }

        if ( (pCollision->type & SITHCOLLISION_THING) != 0
            && pCollision->pThingCollided != pThing )
        {
            bFree = false;
            break;
        }
    }

    sithCollision_DecreaseStackLevel();
    return bFree;
}

// Added: moves Indy to a passing side probe and updates his sector the way GrabLedge does.
static void sithMoveAssist_MoveToProbe(SithThing* pThing, SithSector* pBaseSector,
    const rdVector3* pProbeBase)
{
    pThing->pos = *pProbeBase;

    if ( pBaseSector != pThing->pInSector )
    {
        sithThing_ExitSector(pThing);
        sithThing_EnterSector(pThing, pBaseSector, 1, 0);
    }
}

static void sithMoveAssist_AssignOutputs(SithSurface** ppLedgeSurf, rdFace** ppLedgeThingFace,
    rdModel3Mesh** ppLedgeThingMesh, SithThing** ppLedgeThing, SithSurface* pSurf, rdFace* pFace,
    rdModel3Mesh* pMesh, SithThing* pThing)
{
    if ( pSurf )
    {
        *ppLedgeSurf = pSurf;
    }

    if ( pFace )
    {
        *ppLedgeThingFace = pFace;
        *ppLedgeThingMesh = pMesh;
        *ppLedgeThing     = pThing;
    }
}

float J3DAPI sithMoveAssist_FindLedge(SithThing* pThing, const rdVector3* pPYR,
    SithSurface** ppLedgeSurf, rdFace** ppLedgeThingFace, rdModel3Mesh** ppLedgeThingMesh,
    SithThing** ppLedgeThing)
{
    SithSurface* pSavedSurface  = sithPlayerActions_g_pCurHitLedgeSurface;
    rdFace* pSavedFace          = sithPlayerActions_g_pCurHitLedgeModelFace;
    rdModel3* pSavedModel       = sithPlayerActions_g_pCurHitLedgeModel;

    SithPlayerActionsLedgeProbe original;
    float distance = sithPlayerActions_FindLedgeEx(pThing, pPYR, &pThing->pos,
        pThing->pInSector, SITHMOVEASSIST_LEDGE_ORIGINAL_DOT, 1, ppLedgeSurf,
        ppLedgeThingFace, ppLedgeThingMesh, ppLedgeThing, &original);
    if ( distance >= 0.0f )
    {
        return distance;
    }

    if ( !sithMoveAssist_bEnabled || sithPlayerActions_HasActiveWeapon(pThing) )
    {
        return -1.0f;
    }

    // The original accepted a ledge by facing and then refused it for the ground below; it
    // already stopped Indy, so the help does nothing more this frame.
    if ( original.bGroundRefused )
    {
        return -1.0f;
    }

    // The original recorded only a model face at a bad angle; put the old memory back so the
    // face can be tried again with the wider facing dot.
    if ( !original.bFacingAccepted && original.bModelFaceRecorded )
    {
        sithMoveAssist_RestoreLedgeMemory(pSavedSurface, pSavedFace, pSavedModel);
    }

    SithSurface* pRememberedSurface = sithPlayerActions_g_pCurHitLedgeSurface;
    rdFace* pRememberedFace         = sithPlayerActions_g_pCurHitLedgeModelFace;
    rdModel3* pRememberedModel      = sithPlayerActions_g_pCurHitLedgeModel;

    SithSurface* pSurf      = NULL;
    rdFace* pFace           = NULL;
    rdModel3Mesh* pMesh     = NULL;
    SithThing* pLedgeThing  = NULL;
    for ( int probeNum = 0; probeNum < 3; ++probeNum )
    {
        rdVector3 sideDir   = { 0.0f, 0.0f, 0.0f };
        rdVector3 probeBase = pThing->pos;
        SithSector* pBaseSector = pThing->pInSector;
        if ( probeNum != 0 )
        {
            const float sign = probeNum == 1 ? -1.0f : 1.0f;
            sideDir.x = pThing->orient.rvec.x * sign;
            sideDir.y = pThing->orient.rvec.y * sign;
            sideDir.z = pThing->orient.rvec.z * sign;
            probeBase.x += sideDir.x * SITHMOVEASSIST_LEDGE_SIDE_OFFSET;
            probeBase.y += sideDir.y * SITHMOVEASSIST_LEDGE_SIDE_OFFSET;
            probeBase.z += sideDir.z * SITHMOVEASSIST_LEDGE_SIDE_OFFSET;

            if ( !sithMoveAssist_IsSideStepFree(pThing, &sideDir) )
            {
                sithMoveAssist_RestoreLedgeMemory(pRememberedSurface, pRememberedFace,
                    pRememberedModel);
                continue;
            }

            const rdVector3 probeTarget = probeBase;
            pBaseSector = sithCollision_FindSectorInRadius(pThing->pInSector, &pThing->pos,
                &probeBase, 0.0f);
            if ( !pBaseSector
                || probeBase.x != probeTarget.x
                || probeBase.y != probeTarget.y
                || probeBase.z != probeTarget.z )
            {
                sithMoveAssist_RestoreLedgeMemory(pRememberedSurface, pRememberedFace,
                    pRememberedModel);
                continue;
            }
        }

        SithPlayerActionsLedgeProbe probe;
        pSurf       = NULL;
        pFace       = NULL;
        pMesh       = NULL;
        pLedgeThing = NULL;
        distance = sithPlayerActions_FindLedgeEx(pThing, pPYR, &probeBase, pBaseSector,
            SITHMOVEASSIST_LEDGE_FACING_DOT, 0, &pSurf, &pFace, &pMesh, &pLedgeThing,
            &probe);
        if ( distance < 0.0f )
        {
            if ( probe.bGroundRefused )
            {
                // Refuse and remember the refused ledge like the original.
                return -1.0f;
            }

            sithMoveAssist_RestoreLedgeMemory(pRememberedSurface, pRememberedFace,
                pRememberedModel);
            continue;
        }

        if ( !sithMoveAssist_LedgeSquareHit(pThing, pBaseSector, &probeBase, pSurf, pFace,
            pLedgeThing) )
        {
            sithMoveAssist_RestoreLedgeMemory(pRememberedSurface, pRememberedFace,
                pRememberedModel);
            continue;
        }

        if ( probeNum != 0 )
        {
            sithMoveAssist_MoveToProbe(pThing, pBaseSector, &probeBase);
        }

        sithMoveAssist_AssignOutputs(ppLedgeSurf, ppLedgeThingFace, ppLedgeThingMesh,
            ppLedgeThing, pSurf, pFace, pMesh, pLedgeThing);
        return distance;
    }

    sithMoveAssist_RestoreLedgeMemory(pRememberedSurface, pRememberedFace, pRememberedModel);
    return -1.0f;
}
