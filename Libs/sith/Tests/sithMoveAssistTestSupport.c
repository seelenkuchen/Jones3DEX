#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithIntersect.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithMoveAssist.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdControl.h>
#include <std/General/stdMath.h>
#include <std/Null/stdControlNull.h>
#include "sithMoveAssistTestSupport.h"

static SithWorld sithMoveAssistTest_world;
SithSector sithMoveAssistTest_aSectors[2];
SithSurface sithMoveAssistTest_aSurfaces[8];
static SithSurfaceAdjoin sithMoveAssistTest_aAdjoins[2];
static int sithMoveAssistTest_aFaceVertexIndices[8][4];
static int sithMoveAssistTest_aAdjoinFaceVertexIndices[2][4];
static rdVector3 sithMoveAssistTest_aVertices[64];
SithThing sithMoveAssistTest_aThings[4];
SithPlayer sithMoveAssistTest_player;
static int sithMoveAssistTest_numSurfaces;
static int sithMoveAssistTest_numVertices;
static int sithMoveAssistTest_sectorSurfaceStart[2];
static int sithMoveAssistTest_sectorSurfaceCount[2];
static int sithMoveAssistTest_curSector;

rdModel3 sithMoveAssistTest_model;
static rdModel3Mesh sithMoveAssistTest_mesh;
rdFace sithMoveAssistTest_meshFace;
static rdVector3 sithMoveAssistTest_aMeshVertices[4];
static int sithMoveAssistTest_aMeshFaceIndices[4];

static tHostServices sithMoveAssistTest_hostServices;
static tHostServices* sithMoveAssistTest_pSavedHostServices;
static SithWorld* sithMoveAssistTest_pSavedWorld;
static SithThing* sithMoveAssistTest_pSavedLocalPlayer;
static int sithMoveAssistTest_numAsserts;



// The shared directory CMake renames the player-action COG messages for the interaction suite;
// this suite never sends one, so the seams are quiet stubs.
void J3DAPI sithInteractionTest_SurfaceSendMessage(const SithSurface* pSurf,
    const SithThing* pSrcThing, SithCogMsgType messageType)
{
    (void)pSurf;
    (void)pSrcThing;
    (void)messageType;
}

int J3DAPI sithInteractionTest_ThingSendMessage(const SithThing* pThing,
    const SithThing* pSrcThing, SithCogMsgType messageType)
{
    (void)pThing;
    (void)pSrcThing;
    (void)messageType;
    return 0;
}

void J3DAPI sithInteractionTest_SendMessage(SithCog* pCog, SithCogMsgType messageType,
    SithCogSymbolRefType senderType, int senderIdx, SithCogSymbolRefType srcType, int srcIdx,
    int linkId)
{
    (void)pCog;
    (void)messageType;
    (void)senderType;
    (void)senderIdx;
    (void)srcType;
    (void)srcIdx;
    (void)linkId;
}

void J3DAPI sithInteractionTest_SectorSendMessage(const SithSector* pSector,
    const SithThing* pThing, SithCogMsgType messageType)
{
    (void)pSector;
    (void)pThing;
    (void)messageType;
}

int J3DAPI sithInteractionTest_ThingSendMessageEx(const SithThing* pThing,
    const SithThing* pSrcThing, SithCogMsgType messageType, int param0, int param1, int param2,
    int param3)
{
    (void)pThing;
    (void)pSrcThing;
    (void)messageType;
    (void)param0;
    (void)param1;
    (void)param2;
    (void)param3;
    return 0;
}

static int J3DAPI sithMoveAssistTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithMoveAssistTest_RecordAssert(const char* pText, const char* pFile, int line)
{
    (void)pText;
    (void)pFile;
    (void)line;
    ++sithMoveAssistTest_numAsserts;
}

static void sithMoveAssistTest_InitThing(SithThing* pThing, int idx, SithThingType type)
{
    STD_ZEROMEM(pThing, sizeof(*pThing));
    pThing->idx       = idx;
    pThing->type      = type;
    pThing->moveType  = SITH_MT_PHYSICS;
    pThing->controlType = SITH_CT_PLAYER;
    pThing->pInSector = &sithMoveAssistTest_sector;
    pThing->collide.type = SITH_COLLIDE_SPHERE;
    pThing->collide.size = 0.05f;
    pThing->collide.movesize = 0.05f;
    pThing->orient.rvec = (rdVector3){ 1.0f, 0.0f, 0.0f };
    pThing->orient.lvec = (rdVector3){ 0.0f, 1.0f, 0.0f };
    pThing->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
}

static void sithMoveAssistTest_ResetScene(void)
{
    STD_ZEROMEM(sithMoveAssistTest_aSectors, sizeof(sithMoveAssistTest_aSectors));
    STD_ZEROMEM(sithMoveAssistTest_aSurfaces, sizeof(sithMoveAssistTest_aSurfaces));
    STD_ZEROMEM(sithMoveAssistTest_aAdjoins, sizeof(sithMoveAssistTest_aAdjoins));
    STD_ZEROMEM(sithMoveAssistTest_aFaceVertexIndices,
        sizeof(sithMoveAssistTest_aFaceVertexIndices));
    STD_ZEROMEM(sithMoveAssistTest_aAdjoinFaceVertexIndices,
        sizeof(sithMoveAssistTest_aAdjoinFaceVertexIndices));
    STD_ZEROMEM(sithMoveAssistTest_aVertices, sizeof(sithMoveAssistTest_aVertices));
    STD_ZEROMEM(sithMoveAssistTest_aThings, sizeof(sithMoveAssistTest_aThings));
    STD_ZEROMEM(&sithMoveAssistTest_player, sizeof(sithMoveAssistTest_player));
    STD_ZEROMEM(&sithMoveAssistTest_model, sizeof(sithMoveAssistTest_model));
    STD_ZEROMEM(&sithMoveAssistTest_mesh, sizeof(sithMoveAssistTest_mesh));
    STD_ZEROMEM(&sithMoveAssistTest_meshFace, sizeof(sithMoveAssistTest_meshFace));
    STD_ZEROMEM(sithMoveAssistTest_aMeshVertices,
        sizeof(sithMoveAssistTest_aMeshVertices));
    STD_ZEROMEM(sithMoveAssistTest_aMeshFaceIndices,
        sizeof(sithMoveAssistTest_aMeshFaceIndices));

    sithMoveAssistTest_numSurfaces = 0;
    sithMoveAssistTest_numVertices = 0;
    STD_ZEROMEM(sithMoveAssistTest_sectorSurfaceStart,
        sizeof(sithMoveAssistTest_sectorSurfaceStart));
    STD_ZEROMEM(sithMoveAssistTest_sectorSurfaceCount,
        sizeof(sithMoveAssistTest_sectorSurfaceCount));
    sithMoveAssistTest_curSector = 0;

    for ( int i = 0; i < (int)STD_ARRAYLEN(sithMoveAssistTest_aThings); ++i )
    {
        sithMoveAssistTest_InitThing(&sithMoveAssistTest_aThings[i], i, SITH_THING_COG);
    }

    sithMoveAssistTest_world.aThings    = sithMoveAssistTest_aThings;
    sithMoveAssistTest_world.numThings  = STD_ARRAYLEN(sithMoveAssistTest_aThings);
    sithMoveAssistTest_world.aSectors   = sithMoveAssistTest_aSectors;
    sithMoveAssistTest_world.numSectors = 2;
    sithMoveAssistTest_world.aVertices  = sithMoveAssistTest_aVertices;
    sithMoveAssistTest_world.numVertices = sithMoveAssistTest_numVertices;

    PLAYER->type = SITH_THING_PLAYER;
    PLAYER->thingInfo.actorInfo.pPlayer = &sithMoveAssistTest_player;
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_NOWEAPONSELECTED;
    PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID = SITHWEAPON_NOWEAPONDESELECTED;
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    PLAYER->thingInfo.actorInfo.weaponInfo.secAimWaitEndTime = 0.0f;
    sithMoveAssistTest_player.curWeaponID = SITHWEAPON_NO_WEAPON;
    PLAYER->moveInfo.physics.height = 0.090000004f;

    sithWorld_g_pCurrentWorld      = &sithMoveAssistTest_world;
    sithPlayer_g_pLocalPlayerThing = PLAYER;
    sithPlayer_g_playerNum         = 0;
    sithPlayer_g_numPlayers        = 1;
    sithPlayer_g_aPlayers[0].pThing = PLAYER;

    sithTime_g_clockTime   = 1000u;
    sithTime_g_secGameTime = 100.0;
    sithTime_g_bPaused     = 0;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithPlayerActions_msecCurActivateTime = 0;
    sithPlayerActions_g_pCurHitLedgeSurface   = NULL;
    sithPlayerActions_g_pCurHitLedgeModelFace = NULL;
    sithPlayerActions_g_pCurHitLedgeModel     = NULL;
}

static void sithMoveAssistTest_FinalizeScene(void)
{
    sithMoveAssistTest_world.numVertices = sithMoveAssistTest_numVertices;
    for ( int sectorIdx = 0; sectorIdx < 2; ++sectorIdx )
    {
        SithSector* pSector = &sithMoveAssistTest_aSectors[sectorIdx];
        if ( sithMoveAssistTest_sectorSurfaceCount[sectorIdx] > 0 )
        {
            pSector->pFirstSurface = &sithMoveAssistTest_aSurfaces[
                sithMoveAssistTest_sectorSurfaceStart[sectorIdx]];
            pSector->numSurfaces = sithMoveAssistTest_sectorSurfaceCount[sectorIdx];
        }
        else
        {
            pSector->pFirstSurface = NULL;
            pSector->numSurfaces   = 0;
        }
    }
}

// Added: a vertical wall quad at y from xMin to xMax and zBottom to zTop, with its face normal
// toward the player (-y).
static SithSurface* sithMoveAssistTest_AddWall(float y, float xMin, float xMax,
    float zBottom, float zTop, SithSurfaceFlag flags)
{
    const int sectorIdx = sithMoveAssistTest_curSector;
    if ( sithMoveAssistTest_sectorSurfaceCount[sectorIdx] == 0 )
    {
        sithMoveAssistTest_sectorSurfaceStart[sectorIdx] = sithMoveAssistTest_numSurfaces;
    }
    const int surfaceIdx = sithMoveAssistTest_numSurfaces++;
    ++sithMoveAssistTest_sectorSurfaceCount[sectorIdx];
    const int vertexIdx  = sithMoveAssistTest_numVertices;
    sithMoveAssistTest_aVertices[vertexIdx + 0] = (rdVector3){ xMin, y, zBottom };
    sithMoveAssistTest_aVertices[vertexIdx + 1] = (rdVector3){ xMax, y, zBottom };
    sithMoveAssistTest_aVertices[vertexIdx + 2] = (rdVector3){ xMax, y, zTop };
    sithMoveAssistTest_aVertices[vertexIdx + 3] = (rdVector3){ xMin, y, zTop };
    sithMoveAssistTest_numVertices += 4;

    for ( int i = 0; i < 4; ++i )
    {
        sithMoveAssistTest_aFaceVertexIndices[surfaceIdx][i] = vertexIdx + i;
    }

    SithSurface* pSurf = &sithMoveAssistTest_aSurfaces[surfaceIdx];
    pSurf->pSector = &sithMoveAssistTest_aSectors[sectorIdx];
    pSurf->flags   = flags;
    pSurf->face.numVertices = 4;
    pSurf->face.aVertices   = sithMoveAssistTest_aFaceVertexIndices[surfaceIdx];
    pSurf->face.normal      = (rdVector3){ 0.0f, -1.0f, 0.0f };
    return pSurf;
}

static SithSurface* sithMoveAssistTest_AddFloor(float z)
{
    const int sectorIdx = sithMoveAssistTest_curSector;
    if ( sithMoveAssistTest_sectorSurfaceCount[sectorIdx] == 0 )
    {
        sithMoveAssistTest_sectorSurfaceStart[sectorIdx] = sithMoveAssistTest_numSurfaces;
    }
    const int surfaceIdx = sithMoveAssistTest_numSurfaces++;
    ++sithMoveAssistTest_sectorSurfaceCount[sectorIdx];
    const int vertexIdx  = sithMoveAssistTest_numVertices;
    sithMoveAssistTest_aVertices[vertexIdx + 0] = (rdVector3){ -1.0f, -1.0f, z };
    sithMoveAssistTest_aVertices[vertexIdx + 1] = (rdVector3){  1.0f, -1.0f, z };
    sithMoveAssistTest_aVertices[vertexIdx + 2] = (rdVector3){  1.0f,  1.0f, z };
    sithMoveAssistTest_aVertices[vertexIdx + 3] = (rdVector3){ -1.0f,  1.0f, z };
    sithMoveAssistTest_numVertices += 4;

    for ( int i = 0; i < 4; ++i )
    {
        sithMoveAssistTest_aFaceVertexIndices[surfaceIdx][i] = vertexIdx + i;
    }

    SithSurface* pSurf = &sithMoveAssistTest_aSurfaces[surfaceIdx];
    pSurf->pSector = &sithMoveAssistTest_aSectors[sectorIdx];
    pSurf->flags   = SITH_SURFACE_COLLISION;
    pSurf->face.numVertices = 4;
    pSurf->face.aVertices   = sithMoveAssistTest_aFaceVertexIndices[surfaceIdx];
    pSurf->face.normal      = (rdVector3){ 0.0f, 0.0f, 1.0f };
    return pSurf;
}

static void sithMoveAssistTest_SetUpModelLedge(const rdVector3* pThingPos, float y,
    float xMin, float xMax, float zBottom, float zTop)
{
    sithMoveAssistTest_aMeshVertices[0] = (rdVector3){ xMin, y, zBottom };
    sithMoveAssistTest_aMeshVertices[1] = (rdVector3){ xMax, y, zBottom };
    sithMoveAssistTest_aMeshVertices[2] = (rdVector3){ xMax, y, zTop };
    sithMoveAssistTest_aMeshVertices[3] = (rdVector3){ xMin, y, zTop };
    for ( int i = 0; i < 4; ++i )
    {
        sithMoveAssistTest_aMeshFaceIndices[i] = i;
    }

    sithMoveAssistTest_mesh.numFaces     = 1;
    sithMoveAssistTest_mesh.aFaces       = &sithMoveAssistTest_meshFace;
    sithMoveAssistTest_mesh.apVertices   = sithMoveAssistTest_aMeshVertices;
    sithMoveAssistTest_mesh.numVertices  = 4;

    sithMoveAssistTest_meshFace.numVertices = 4;
    sithMoveAssistTest_meshFace.aVertices   = sithMoveAssistTest_aMeshFaceIndices;
    sithMoveAssistTest_meshFace.flags       = RD_FF_3DO_LEDGE;
    sithMoveAssistTest_meshFace.normal      = (rdVector3){ 0.0f, -1.0f, 0.0f };

    sithMoveAssistTest_model.aGeos[0].numMeshes = 1;
    sithMoveAssistTest_model.aGeos[0].aMeshes   = &sithMoveAssistTest_mesh;

    LEDGE->type = SITH_THING_COG;
    LEDGE->pos  = *pThingPos;
    LEDGE->pInSector = &sithMoveAssistTest_aSectors[sithMoveAssistTest_curSector];
    LEDGE->collide.type     = SITH_COLLIDE_FACE;
    LEDGE->collide.size     = 0.5f;
    LEDGE->collide.movesize = 0.05f;
    LEDGE->renderData.type  = RD_THING_MODEL3;
    LEDGE->renderData.data.pModel3 = &sithMoveAssistTest_model;
    LEDGE->pNextThingInSector = NULL;
    sithMoveAssistTest_aSectors[sithMoveAssistTest_curSector].pFirstThingInSector = LEDGE;
}

static void sithMoveAssistTest_SetUpBlocker(float x, float y, float z, float size)
{
    BLOCKER->type = SITH_THING_COG;
    BLOCKER->pos  = (rdVector3){ x, y, z };
    BLOCKER->pInSector = &sithMoveAssistTest_aSectors[sithMoveAssistTest_curSector];
    BLOCKER->collide.type = SITH_COLLIDE_SPHERE;
    BLOCKER->collide.size = size;
    BLOCKER->collide.movesize = size;
    BLOCKER->pNextThingInSector =
        sithMoveAssistTest_aSectors[sithMoveAssistTest_curSector].pFirstThingInSector;
    sithMoveAssistTest_aSectors[sithMoveAssistTest_curSector].pFirstThingInSector = BLOCKER;
}

static void sithMoveAssistTest_SetPlayerFacing(float angleDeg)
{
    float sinAngle, cosAngle;
    stdMath_SinCos(angleDeg, &sinAngle, &cosAngle);
    PLAYER->orient.lvec = (rdVector3){ sinAngle, cosAngle, 0.0f };
    PLAYER->orient.rvec = (rdVector3){ cosAngle, -sinAngle, 0.0f };
    PLAYER->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    PLAYER->orient.dvec = (rdVector3){ 0.0f, 0.0f, 0.0f };
}

void sithMoveAssistTest_PrepareLedge(bool bModel, SithMoveAssistLedgeScene scene,
    float angleDeg)
{
    sithMoveAssistTest_ResetScene();

    float xMin = -0.2f;
    float xMax =  0.2f;
    int bFloor = 0;
    int bBlocker = 0;
    int bWeapon = 0;
    switch ( scene )
    {
        case LEDGESCENE_LEFT:    xMin = -0.2f; xMax = -0.01f; break;
        case LEDGESCENE_RIGHT:
        case LEDGESCENE_BLOCKED: xMin =  0.01f; xMax =  0.2f; bBlocker = scene == LEDGESCENE_BLOCKED; break;
        case LEDGESCENE_MISS:    xMin =  0.05f; xMax =  0.2f; break;
        case LEDGESCENE_END:     xMin =  0.03f; xMax =  0.2f; break;
        case LEDGESCENE_SQUARE_SIDE_PASS: xMin = 0.01f; xMax = 0.2f; break;
        case LEDGESCENE_GROUND:  bFloor = 1; break;
        case LEDGESCENE_WEAPON:  bWeapon = 1; break;
        default: break;
    }

    if ( bModel )
    {
        const rdVector3 thingPos = { 0.0f, 0.0f, 0.0f };
        sithMoveAssistTest_SetUpModelLedge(&thingPos, 0.08f, xMin, xMax, -0.2f, 0.2f);
    }
    else
    {
        sithMoveAssistTest_AddWall(0.08f, xMin, xMax, -0.2f, 0.2f,
            SITH_SURFACE_LEDGE | SITH_SURFACE_COLLISION);
    }

    if ( bFloor )
    {
        sithMoveAssistTest_AddFloor(0.0f);
    }

    if ( bBlocker )
    {
        sithMoveAssistTest_SetUpBlocker(0.05f, 0.0f, 0.0f, 0.02f);
    }

    sithMoveAssistTest_FinalizeScene();
    sithMoveAssistTest_SetPlayerFacing(angleDeg);

    PLAYER->pos = (rdVector3){ 0.0f, 0.0f, 0.0f };
    PLAYER->moveInfo.physics.velocity = (rdVector3){ 0.0f, 0.0f, -0.2f };
    PLAYER->moveInfo.physics.angularVelocity = (rdVector3){ 0.0f, 0.0f, 0.0f };
    PLAYER->moveStatus = SITHPLAYERMOVE_FALLING;
    PLAYER->attach.flags = 0;

    if ( bWeapon )
    {
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssistTest_player.curWeaponID = SITHWEAPON_PISTOL;
    }
}

static void sithMoveAssistTest_SetCurSector(int sectorIdx)
{
    sithMoveAssistTest_curSector = sectorIdx;
}

// Added: a one-way portal surface in the given sector on the x = plane, with its face normal
// pointing into that sector.
static SithSurface* sithMoveAssistTest_AddAdjoinPortal(int sectorIdx, float x,
    const int* pFaceOrder, const rdVector3* pNormal)
{
    const int vertexIdx = sithMoveAssistTest_numVertices;
    sithMoveAssistTest_aVertices[vertexIdx + 0] = (rdVector3){ x, -1.0f, -1.0f };
    sithMoveAssistTest_aVertices[vertexIdx + 1] = (rdVector3){ x,  1.0f, -1.0f };
    sithMoveAssistTest_aVertices[vertexIdx + 2] = (rdVector3){ x,  1.0f,  1.0f };
    sithMoveAssistTest_aVertices[vertexIdx + 3] = (rdVector3){ x, -1.0f,  1.0f };
    sithMoveAssistTest_numVertices += 4;

    if ( sithMoveAssistTest_sectorSurfaceCount[sectorIdx] == 0 )
    {
        sithMoveAssistTest_sectorSurfaceStart[sectorIdx] = sithMoveAssistTest_numSurfaces;
    }
    const int surfaceIdx = sithMoveAssistTest_numSurfaces++;
    ++sithMoveAssistTest_sectorSurfaceCount[sectorIdx];
    for ( int i = 0; i < 4; ++i )
    {
        sithMoveAssistTest_aAdjoinFaceVertexIndices[sectorIdx][i] =
            vertexIdx + pFaceOrder[i];
    }

    SithSurface* pSurf = &sithMoveAssistTest_aSurfaces[surfaceIdx];
    pSurf->pSector = &sithMoveAssistTest_aSectors[sectorIdx];
    pSurf->pAdjoin = &sithMoveAssistTest_aAdjoins[sectorIdx];
    pSurf->flags   = (SithSurfaceFlag)0;
    pSurf->face.numVertices = 4;
    pSurf->face.aVertices   = sithMoveAssistTest_aAdjoinFaceVertexIndices[sectorIdx];
    pSurf->face.normal      = *pNormal;
    return pSurf;
}

// Added: two sectors, A at x < 0 and B at x > 0, joined by matching portals in the x = plane.
static void sithMoveAssistTest_AddTwoSectorAdjoin(float x)
{
    static const int aOrderA[4] = { 0, 3, 2, 1 };
    static const int aOrderB[4] = { 0, 1, 2, 3 };
    const rdVector3 normalA = { -1.0f, 0.0f, 0.0f };
    const rdVector3 normalB = {  1.0f, 0.0f, 0.0f };

    sithMoveAssistTest_SetCurSector(0);
    SithSurface* pSurfA = sithMoveAssistTest_AddAdjoinPortal(0, x, aOrderA, &normalA);
    sithMoveAssistTest_SetCurSector(1);
    SithSurface* pSurfB = sithMoveAssistTest_AddAdjoinPortal(1, x, aOrderB, &normalB);

    sithMoveAssistTest_aAdjoins[0].flags = SITH_ADJOIN_MOVE | SITH_ADJOIN_VISIBLE;
    sithMoveAssistTest_aAdjoins[0].pAdjoinSector  = &sithMoveAssistTest_aSectors[1];
    sithMoveAssistTest_aAdjoins[0].pAdjoinSurface = pSurfB;
    sithMoveAssistTest_aAdjoins[0].pMirrorAdjoin  = &sithMoveAssistTest_aAdjoins[1];
    sithMoveAssistTest_aAdjoins[1].flags = SITH_ADJOIN_MOVE | SITH_ADJOIN_VISIBLE;
    sithMoveAssistTest_aAdjoins[1].pAdjoinSector  = &sithMoveAssistTest_aSectors[0];
    sithMoveAssistTest_aAdjoins[1].pAdjoinSurface = pSurfA;
    sithMoveAssistTest_aAdjoins[1].pMirrorAdjoin  = &sithMoveAssistTest_aAdjoins[0];

    sithMoveAssistTest_aSectors[0].pFirstAdjoin = &sithMoveAssistTest_aAdjoins[0];
    sithMoveAssistTest_aSectors[1].pFirstAdjoin = &sithMoveAssistTest_aAdjoins[1];
}

// Added: left and right ledges with a gap the middle misses, and a blocker across the left
// sideways way only.
SithSurface* sithMoveAssistTest_PrepareLeftBlockedRightHits(void)
{
    sithMoveAssistTest_ResetScene();
    sithMoveAssistTest_SetCurSector(0);
    sithMoveAssistTest_AddWall(0.08f, -0.2f, -0.01f, -0.2f, 0.2f,
        SITH_SURFACE_LEDGE | SITH_SURFACE_COLLISION);
    SithSurface* pRight = sithMoveAssistTest_AddWall(0.08f, 0.01f, 0.2f, -0.2f, 0.2f,
        SITH_SURFACE_LEDGE | SITH_SURFACE_COLLISION);
    sithMoveAssistTest_FinalizeScene();
    sithMoveAssistTest_SetPlayerFacing(0.0f);
    PLAYER->pos = (rdVector3){ 0.0f, 0.0f, 0.0f };
    PLAYER->moveInfo.physics.velocity = (rdVector3){ 0.0f, 0.0f, -0.2f };
    PLAYER->moveStatus = SITHPLAYERMOVE_FALLING;
    PLAYER->attach.flags = 0;
    sithMoveAssistTest_SetUpBlocker(-0.05f, 0.0f, 0.0f, 0.02f);
    return pRight;
}

void sithMoveAssistTest_PrepareAdjoinCross(bool bModel)
{
    sithMoveAssistTest_ResetScene();
    sithMoveAssistTest_AddTwoSectorAdjoin(0.0f);
    sithMoveAssistTest_SetCurSector(1);
    if ( bModel )
    {
        const rdVector3 thingPos = { 0.0f, 0.0f, 0.0f };
        sithMoveAssistTest_SetUpModelLedge(&thingPos, 0.08f, 0.003f, 0.2f, -0.2f, 0.2f);
    }
    else
    {
        sithMoveAssistTest_AddWall(0.08f, 0.003f, 0.2f, -0.2f, 0.2f,
            SITH_SURFACE_LEDGE | SITH_SURFACE_COLLISION);
    }
    sithMoveAssistTest_FinalizeScene();
    sithMoveAssistTest_SetPlayerFacing(0.0f);
    PLAYER->pos = (rdVector3){ -0.01f, 0.0f, 0.0f };
    PLAYER->pInSector = &sithMoveAssistTest_aSectors[0];
    PLAYER->moveInfo.physics.velocity = (rdVector3){ 0.0f, 0.0f, -0.2f };
    PLAYER->moveStatus = SITHPLAYERMOVE_FALLING;
    PLAYER->attach.flags = 0;
}

static void sithMoveAssistTest_ResetGlobals(void)
{
    sithPlayerActions_g_pCurHitLedgeSurface   = NULL;
    sithPlayerActions_g_pCurHitLedgeModelFace = NULL;
    sithPlayerActions_g_pCurHitLedgeModel     = NULL;
}

SithMoveAssistLedgeOutcome sithMoveAssistTest_RunFindLedge(int bUseOriginal)
{
    SithSurface* pSurf  = NULL;
    rdFace* pFace       = NULL;
    rdModel3Mesh* pMesh = NULL;
    SithThing* pThing   = NULL;
    float distance = bUseOriginal
        ? sithPlayerActions_FindLedge(PLAYER, &PLAYER->orient.lvec, &pSurf, &pFace, &pMesh,
            &pThing)
        : sithMoveAssist_FindLedge(PLAYER, &PLAYER->orient.lvec, &pSurf, &pFace, &pMesh,
            &pThing);

    SithMoveAssistLedgeOutcome outcome;
    STD_ZEROMEM(&outcome, sizeof(outcome));
    outcome.distance = distance;
    outcome.pSurf    = pSurf;
    outcome.pFace    = pFace;
    outcome.pMesh    = pMesh;
    outcome.pThing   = pThing;
    outcome.pos      = PLAYER->pos;
    outcome.velocity = PLAYER->moveInfo.physics.velocity;
    outcome.pMemSurf = sithPlayerActions_g_pCurHitLedgeSurface;
    outcome.pMemFace = sithPlayerActions_g_pCurHitLedgeModelFace;
    outcome.pMemModel = sithPlayerActions_g_pCurHitLedgeModel;
    return outcome;
}

void sithMoveAssistTest_AssertOutcomesEqual(const SithMoveAssistLedgeOutcome* pA,
    const SithMoveAssistLedgeOutcome* pB)
{
    TEST_ASSERT_EQUAL_FLOAT(pA->distance, pB->distance);
    TEST_ASSERT_EQUAL_PTR(pA->pSurf, pB->pSurf);
    TEST_ASSERT_EQUAL_PTR(pA->pFace, pB->pFace);
    TEST_ASSERT_EQUAL_PTR(pA->pMesh, pB->pMesh);
    TEST_ASSERT_EQUAL_PTR(pA->pThing, pB->pThing);
    TEST_ASSERT_EQUAL_FLOAT(pA->pos.x, pB->pos.x);
    TEST_ASSERT_EQUAL_FLOAT(pA->pos.y, pB->pos.y);
    TEST_ASSERT_EQUAL_FLOAT(pA->pos.z, pB->pos.z);
    TEST_ASSERT_EQUAL_FLOAT(pA->velocity.x, pB->velocity.x);
    TEST_ASSERT_EQUAL_FLOAT(pA->velocity.y, pB->velocity.y);
    TEST_ASSERT_EQUAL_FLOAT(pA->velocity.z, pB->velocity.z);
    TEST_ASSERT_EQUAL_PTR(pA->pMemSurf, pB->pMemSurf);
    TEST_ASSERT_EQUAL_PTR(pA->pMemFace, pB->pMemFace);
    TEST_ASSERT_EQUAL_PTR(pA->pMemModel, pB->pMemModel);
}

void sithMoveAssistTest_AssertOptionOffMatchesOriginal(bool bModel,
    SithMoveAssistLedgeScene scene, float angleDeg)
{
    sithMoveAssist_SetEnabled(0);
    sithMoveAssistTest_PrepareLedge(bModel, scene, angleDeg);
    const SithMoveAssistLedgeOutcome original = sithMoveAssistTest_RunFindLedge(1);

    sithMoveAssistTest_PrepareLedge(bModel, scene, angleDeg);
    const SithMoveAssistLedgeOutcome wrapped = sithMoveAssistTest_RunFindLedge(0);
    sithMoveAssistTest_AssertOutcomesEqual(&original, &wrapped);
}

TEST_SETUP(sithMoveAssist)
{
    STD_ZEROMEM(&sithMoveAssistTest_hostServices, sizeof(sithMoveAssistTest_hostServices));
    sithMoveAssistTest_hostServices.pStatusPrint  = sithMoveAssistTest_Print;
    sithMoveAssistTest_hostServices.pMessagePrint = sithMoveAssistTest_Print;
    sithMoveAssistTest_hostServices.pWarningPrint = sithMoveAssistTest_Print;
    sithMoveAssistTest_hostServices.pErrorPrint   = sithMoveAssistTest_Print;
    sithMoveAssistTest_hostServices.pDebugPrint   = sithMoveAssistTest_Print;
    sithMoveAssistTest_hostServices.pAssert       = sithMoveAssistTest_RecordAssert;

    sithMoveAssistTest_pSavedHostServices = sith_g_pHS;
    sithMoveAssistTest_pSavedWorld        = sithWorld_g_pCurrentWorld;
    sithMoveAssistTest_pSavedLocalPlayer  = sithPlayer_g_pLocalPlayerThing;
    sith_g_pHS = &sithMoveAssistTest_hostServices;
    sithMoveAssistTest_numAsserts = 0;

    sithCollision_ResetGlobals();
    sithCollision_Startup();
    sithCog_ResetGlobals();
    sithControl_ClearKeyOverrides();
    for ( int keyId = 0; keyId < (int)SITHCONTROL_MAXFUNCTIONS; ++keyId )
    {
        sithControl_RegisterKeyFunction((SithControlFunction)keyId);
    }
    sithPlayerControls_Reset();
    sithWeapon_ResetGlobals();
    sithMoveAssist_LoadConfig();
}

TEST_TEAR_DOWN(sithMoveAssist)
{
    sithCollision_Shutdown();
    sithWorld_g_pCurrentWorld      = sithMoveAssistTest_pSavedWorld;
    sithPlayer_g_pLocalPlayerThing = sithMoveAssistTest_pSavedLocalPlayer;
    sith_g_pHS                     = sithMoveAssistTest_pSavedHostServices;
    sithMoveAssistTest_ResetGlobals();
    TEST_ASSERT_EQUAL_INT(0, sithMoveAssistTest_numAsserts);
}

void sithMoveAssistTest_PreparePushScene(float angleDeg, float blockX, float blockY)
{
    sithMoveAssistTest_ResetScene();
    sithMoveAssistTest_AddWall(0.06f, -0.2f, 0.2f, -0.2f, 0.2f, (SithSurfaceFlag)0);
    sithMoveAssistTest_AddFloor(-0.07f);
    sithMoveAssistTest_FinalizeScene();
    sithMoveAssistTest_SetPlayerFacing(angleDeg);

    PLAYER->pos = (rdVector3){ 0.0f, 0.0f, 0.0f };
    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    PLAYER->attach.flags = SITH_ATTACH_THING;
    PLAYER->moveInfo.physics.height = 0.090000004f;

    BLOCK->flags = SITH_TF_MOVABLE;
    BLOCK->pos = (rdVector3){ blockX, blockY, 0.0f };
    BLOCK->collide.type = SITH_COLLIDE_SPHERE;
    BLOCK->collide.size = 0.05f;
    BLOCK->collide.movesize = 0.05f;
    BLOCK->pInSector = &sithMoveAssistTest_sector;
    BLOCK->pNextThingInSector = NULL;
    sithMoveAssistTest_sector.pFirstThingInSector = BLOCK;
}

int sithMoveAssistTest_QueryPushPull(void)
{
    SithPlayerInteraction interaction;
    return sithPlayerControls_QueryInteraction(PLAYER, &interaction);
}

int sithMoveAssistTest_PressPushPull(void)
{
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_ACT2, 1, 1.0f);
    sithPlayerControls_ProcessStillMoveForTest(PLAYER, 0.0f, 1.0f, false);
    return PLAYER->moveStatus == SITHPLAYERMOVE_PUSHPULL_READY;
}
