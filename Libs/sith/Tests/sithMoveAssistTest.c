// Added: the easier-moves tests. They build a small synthetic world with the real collision and
// player code, and drive both the direct ledge finder and the real standing/falling move calls.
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

TEST_GROUP(sithMoveAssist);

static SithWorld sithMoveAssistTest_world;
static SithSector sithMoveAssistTest_aSectors[2];
#define sithMoveAssistTest_sector (sithMoveAssistTest_aSectors[0])
static SithSurface sithMoveAssistTest_aSurfaces[8];
static SithSurfaceAdjoin sithMoveAssistTest_aAdjoins[2];
static int sithMoveAssistTest_aFaceVertexIndices[8][4];
static int sithMoveAssistTest_aAdjoinFaceVertexIndices[2][4];
static rdVector3 sithMoveAssistTest_aVertices[64];
static SithThing sithMoveAssistTest_aThings[4];
static SithPlayer sithMoveAssistTest_player;
static int sithMoveAssistTest_numSurfaces;
static int sithMoveAssistTest_numVertices;
static int sithMoveAssistTest_sectorSurfaceStart[2];
static int sithMoveAssistTest_sectorSurfaceCount[2];
static int sithMoveAssistTest_curSector;

static rdModel3 sithMoveAssistTest_model;
static rdModel3Mesh sithMoveAssistTest_mesh;
static rdFace sithMoveAssistTest_meshFace;
static rdVector3 sithMoveAssistTest_aMeshVertices[4];
static int sithMoveAssistTest_aMeshFaceIndices[4];

static tHostServices sithMoveAssistTest_hostServices;
static tHostServices* sithMoveAssistTest_pSavedHostServices;
static SithWorld* sithMoveAssistTest_pSavedWorld;
static SithThing* sithMoveAssistTest_pSavedLocalPlayer;
static int sithMoveAssistTest_numAsserts;

#define PLAYER (&sithMoveAssistTest_aThings[0])
#define BLOCK (&sithMoveAssistTest_aThings[1])
#define LEDGE (&sithMoveAssistTest_aThings[2])
#define BLOCKER (&sithMoveAssistTest_aThings[3])

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
#define SITHMOVEASSIST_TEST_SUPPORTED 1
#else
#define SITHMOVEASSIST_TEST_SUPPORTED 0
#endif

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

typedef enum eSithMoveAssistLedgeScene
{
    LEDGESCENE_ANGLES = 0,
    LEDGESCENE_LEFT,
    LEDGESCENE_RIGHT,
    LEDGESCENE_MISS,
    LEDGESCENE_BLOCKED,
    LEDGESCENE_END,
    LEDGESCENE_SQUARE_SIDE_PASS,
    LEDGESCENE_GROUND,
    LEDGESCENE_WEAPON,
} SithMoveAssistLedgeScene;

static void sithMoveAssistTest_PrepareLedge(bool bModel, SithMoveAssistLedgeScene scene,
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
static SithSurface* sithMoveAssistTest_PrepareLeftBlockedRightHits(void)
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

static void sithMoveAssistTest_PrepareAdjoinCross(bool bModel)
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

typedef struct sSithMoveAssistLedgeOutcome
{
    float distance;
    SithSurface* pSurf;
    rdFace* pFace;
    rdModel3Mesh* pMesh;
    SithThing* pThing;
    rdVector3 pos;
    rdVector3 velocity;
    SithSurface* pMemSurf;
    rdFace* pMemFace;
    rdModel3* pMemModel;
} SithMoveAssistLedgeOutcome;

static SithMoveAssistLedgeOutcome sithMoveAssistTest_RunFindLedge(int bUseOriginal)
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

static void sithMoveAssistTest_AssertOutcomesEqual(const SithMoveAssistLedgeOutcome* pA,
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

static void sithMoveAssistTest_AssertOptionOffMatchesOriginal(bool bModel,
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

static void sithMoveAssistTest_PreparePushScene(float angleDeg, float blockX, float blockY)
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

static int sithMoveAssistTest_QueryPushPull(void)
{
    SithPlayerInteraction interaction;
    return sithPlayerControls_QueryInteraction(PLAYER, &interaction);
}

static int sithMoveAssistTest_PressPushPull(void)
{
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_ACT2, 1, 1.0f);
    sithPlayerControls_ProcessStillMoveForTest(PLAYER, 0.0f, 1.0f, false);
    return PLAYER->moveStatus == SITHPLAYERMOVE_PUSHPULL_READY;
}

TEST(sithMoveAssist, PushPullWidensAnglesAndPromptMatchesPress)
{
    const float aAngles[] = { 0.0f, 14.0f, 16.0f, 37.0f, 39.0f };
    for ( size_t i = 0; i < STD_ARRAYLEN(aAngles); ++i )
    {
        const float angle = aAngles[i];
        const int bOriginalAccepts = angle < 15.0f;
        const int bHelpAccepts = SITHMOVEASSIST_TEST_SUPPORTED && angle < 38.0f;

        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        sithMoveAssist_SetEnabled(0);
        const int bQueryOff = sithMoveAssistTest_QueryPushPull();
        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        const int bPressOff = sithMoveAssistTest_PressPushPull();
        TEST_ASSERT_EQUAL_INT(bOriginalAccepts, bQueryOff);
        TEST_ASSERT_EQUAL_INT(bQueryOff, bPressOff);

        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        sithMoveAssist_SetEnabled(1);
        const int bQueryOn = sithMoveAssistTest_QueryPushPull();
        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        const int bPressOn = sithMoveAssistTest_PressPushPull();
        TEST_ASSERT_EQUAL_INT(bOriginalAccepts || bHelpAccepts, bQueryOn);
        TEST_ASSERT_EQUAL_INT(bQueryOn, bPressOn);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, PushPullUsesSnappedDirectionForTheLastDot)
{
    // Facing 37 degrees puts the original 15 degree cone out of reach. A block 14 degrees off
    // the snapped +y passes the 0.94 dot; one 37 degrees off does not.
    for ( int bWithWeapon = 0; bWithWeapon < 2; ++bWithWeapon )
    {
        sithMoveAssistTest_PreparePushScene(37.0f, 0.005f, 0.02f);
        if ( bWithWeapon )
        {
            PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
            sithMoveAssistTest_player.curWeaponID = SITHWEAPON_PISTOL;
        }
        sithMoveAssist_SetEnabled(1);
        const int bAccepted = sithMoveAssistTest_QueryPushPull();
        TEST_ASSERT_EQUAL_INT(!bWithWeapon && SITHMOVEASSIST_TEST_SUPPORTED, bAccepted);

        sithMoveAssistTest_PreparePushScene(37.0f, 0.015f, 0.02f);
        sithMoveAssist_SetEnabled(1);
        TEST_ASSERT_EQUAL_INT(0, sithMoveAssistTest_QueryPushPull());
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, PushPullWeaponInHandStaysOff)
{
    for ( int bOption = 0; bOption < 2; ++bOption )
    {
        sithMoveAssistTest_PreparePushScene(0.0f, 0.0f, 0.05f);
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssistTest_player.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssist_SetEnabled(bOption);
        const int bQuery = sithMoveAssistTest_QueryPushPull();
        sithMoveAssistTest_PreparePushScene(0.0f, 0.0f, 0.05f);
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssistTest_player.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssist_SetEnabled(bOption);
        const int bPress = sithMoveAssistTest_PressPushPull();
        TEST_ASSERT_EQUAL_INT(0, bQuery);
        TEST_ASSERT_EQUAL_INT(bQuery, bPress);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeAnglesDifferByGeometryAndOption)
{
    const float aAngles[] = { 0.0f, 17.0f, 20.0f, 31.0f, 33.0f };
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        for ( size_t i = 0; i < STD_ARRAYLEN(aAngles); ++i )
        {
            const float angle = aAngles[i];
            const int bOriginalAccepts = angle < 18.0f;
            const int bHelpAccepts = SITHMOVEASSIST_TEST_SUPPORTED && angle < 32.0f;

            sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_ANGLES, angle);
            sithMoveAssist_SetEnabled(1);
            const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
            const int bAccepted = outcome.distance >= 0.0f;
            TEST_ASSERT_EQUAL_INT(bOriginalAccepts || bHelpAccepts, bAccepted);
            TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
            TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.y);
            TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.z);

            if ( bAccepted )
            {
                if ( bModel )
                {
                    TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, outcome.pFace);
                }
                else
                {
                    TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0], outcome.pSurf);
                }
                TEST_ASSERT_EQUAL_PTR((bModel ? &sithMoveAssistTest_meshFace : NULL),
                    outcome.pMemFace);
                TEST_ASSERT_EQUAL_PTR((bModel ? &sithMoveAssistTest_model : NULL),
                    outcome.pMemModel);
                TEST_ASSERT_EQUAL_PTR((bModel ? NULL : &sithMoveAssistTest_aSurfaces[0]),
                    outcome.pMemSurf);
            }
            else
            {
                TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
                TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
                if ( bModel && !bOriginalAccepts )
                {
                    // Option off keeps the original's remembered model face; option on restores
                    // it after the help also refuses.
                    if ( SITHMOVEASSIST_TEST_SUPPORTED )
                    {
                        TEST_ASSERT_NULL(outcome.pMemFace);
                        TEST_ASSERT_NULL(outcome.pMemModel);
                    }
                    else
                    {
                        TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, outcome.pMemFace);
                    }
                }
                else
                {
                    TEST_ASSERT_NULL(outcome.pMemSurf);
                    TEST_ASSERT_NULL(outcome.pMemFace);
                    TEST_ASSERT_NULL(outcome.pMemModel);
                }
            }

            sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0,
                LEDGESCENE_ANGLES, angle);
        }
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeMiddleMissesFindEitherSide)
{
    const float aOffsets[] = { -0.02f, 0.02f };
    const SithMoveAssistLedgeScene aScenes[] = { LEDGESCENE_LEFT, LEDGESCENE_RIGHT };
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        for ( size_t i = 0; i < 2; ++i )
        {
            sithMoveAssistTest_PrepareLedge(bModel != 0, aScenes[i], 0.0f);
            sithMoveAssist_SetEnabled(1);
            const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
            if ( SITHMOVEASSIST_TEST_SUPPORTED )
            {
                TEST_ASSERT_TRUE(outcome.distance >= 0.0f);
                TEST_ASSERT_EQUAL_FLOAT(aOffsets[i], outcome.pos.x);
                TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.y);
                TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.z);
                TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
                if ( bModel )
                {
                    TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, outcome.pFace);
                    TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, outcome.pMemFace);
                    TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_model, outcome.pMemModel);
                }
                else
                {
                    TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0], outcome.pSurf);
                    TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0], outcome.pMemSurf);
                }
            }
            else
            {
                TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
                TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
            }

            sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0, aScenes[i], 0.0f);
        }
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeBothSideProbesMissingRefuses)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_MISS, 0.0f);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
        TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
        TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
        TEST_ASSERT_NULL(outcome.pMemSurf);
        TEST_ASSERT_NULL(outcome.pMemFace);
        TEST_ASSERT_NULL(outcome.pMemModel);
        sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0, LEDGESCENE_MISS, 0.0f);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeBlockedSideWayRefusesAndChangesNothing)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_BLOCKED, 0.0f);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
        TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
        TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
        TEST_ASSERT_NULL(outcome.pMemSurf);
        TEST_ASSERT_NULL(outcome.pMemFace);
        TEST_ASSERT_NULL(outcome.pMemModel);
        sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0, LEDGESCENE_BLOCKED, 0.0f);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeEndOfSquareReachRefuses)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_END, 31.0f);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
        TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
        TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
        TEST_ASSERT_NULL(outcome.pMemSurf);
        TEST_ASSERT_NULL(outcome.pMemFace);
        TEST_ASSERT_NULL(outcome.pMemModel);
        sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0, LEDGESCENE_END, 31.0f);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeGroundTooCloseRefusesAndRemembersLikeOriginal)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        // The original accepts the facing, the ground refuses, and the help does nothing more.
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_GROUND, 0.0f);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome atZero = sithMoveAssistTest_RunFindLedge(0);
        TEST_ASSERT_EQUAL_FLOAT(-1.0f, atZero.distance);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, atZero.velocity.z); // the original's own reset stays
        if ( bModel )
        {
            TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, atZero.pMemFace);
            TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_model, atZero.pMemModel);
        }
        else
        {
            TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0], atZero.pMemSurf);
        }
        sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0, LEDGESCENE_GROUND, 0.0f);

        // The help reaches the ledge at 20 degrees; the probe's ground check refuses and remembers
        // the ledge, but the help does not stop Indy's movement.
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_GROUND, 20.0f);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome atTwenty = sithMoveAssistTest_RunFindLedge(0);
        TEST_ASSERT_EQUAL_FLOAT(-1.0f, atTwenty.distance);
        TEST_ASSERT_EQUAL_FLOAT(-0.2f, atTwenty.velocity.z);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, atTwenty.pos.x);
        if ( SITHMOVEASSIST_TEST_SUPPORTED )
        {
            if ( bModel )
            {
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, atTwenty.pMemFace);
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_model, atTwenty.pMemModel);
            }
            else
            {
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0], atTwenty.pMemSurf);
            }
        }
        sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0, LEDGESCENE_GROUND, 20.0f);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeSameLedgeTwiceInOneFallIsSkipped)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_ANGLES, 0.0f);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome first = sithMoveAssistTest_RunFindLedge(0);
        TEST_ASSERT_TRUE(first.distance >= 0.0f);
        SithSurface* pRememberedSurf = sithPlayerActions_g_pCurHitLedgeSurface;
        rdFace* pRememberedFace       = sithPlayerActions_g_pCurHitLedgeModelFace;
        rdModel3* pRememberedModel    = sithPlayerActions_g_pCurHitLedgeModel;

        PLAYER->moveInfo.physics.velocity = (rdVector3){ 0.0f, 0.0f, -0.2f };
        const SithMoveAssistLedgeOutcome second = sithMoveAssistTest_RunFindLedge(0);
        TEST_ASSERT_EQUAL_FLOAT(-1.0f, second.distance);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, second.pos.x);
        TEST_ASSERT_EQUAL_FLOAT(-0.2f, second.velocity.z);
        TEST_ASSERT_EQUAL_PTR(pRememberedSurf, second.pMemSurf);
        TEST_ASSERT_EQUAL_PTR(pRememberedFace, second.pMemFace);
        TEST_ASSERT_EQUAL_PTR(pRememberedModel, second.pMemModel);

        // Option off matches the original for both calls of the pair.
        sithMoveAssist_SetEnabled(0);
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_ANGLES, 0.0f);
        const SithMoveAssistLedgeOutcome origFirst = sithMoveAssistTest_RunFindLedge(1);
        PLAYER->moveInfo.physics.velocity = (rdVector3){ 0.0f, 0.0f, -0.2f };
        const SithMoveAssistLedgeOutcome origSecond = sithMoveAssistTest_RunFindLedge(1);
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_ANGLES, 0.0f);
        const SithMoveAssistLedgeOutcome wrapFirst = sithMoveAssistTest_RunFindLedge(0);
        PLAYER->moveInfo.physics.velocity = (rdVector3){ 0.0f, 0.0f, -0.2f };
        const SithMoveAssistLedgeOutcome wrapSecond = sithMoveAssistTest_RunFindLedge(0);
        sithMoveAssistTest_AssertOutcomesEqual(&origFirst, &wrapFirst);
        sithMoveAssistTest_AssertOutcomesEqual(&origSecond, &wrapSecond);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeWeaponInHandRefuses)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        for ( int bOption = 0; bOption < 2; ++bOption )
        {
            sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_WEAPON, 20.0f);
            sithMoveAssist_SetEnabled(bOption);
            const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
            TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
            TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
            TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
            TEST_ASSERT_NULL(outcome.pMemSurf);
            TEST_ASSERT_NULL(outcome.pMemFace);
            TEST_ASSERT_NULL(outcome.pMemModel);
            sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0,
                LEDGESCENE_WEAPON, 20.0f);
        }
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeSquareFailureContinuesToASideProbe)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_SQUARE_SIDE_PASS, 20.0f);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
        if ( SITHMOVEASSIST_TEST_SUPPORTED )
        {
            float sinAngle, cosAngle;
            stdMath_SinCos(20.0f, &sinAngle, &cosAngle);
            TEST_ASSERT_TRUE(outcome.distance >= 0.0f);
            TEST_ASSERT_EQUAL_FLOAT(0.02f * cosAngle, outcome.pos.x);
            TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
            if ( bModel )
            {
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, outcome.pFace);
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, outcome.pMemFace);
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_model, outcome.pMemModel);
            }
            else
            {
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0], outcome.pSurf);
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0], outcome.pMemSurf);
            }
        }
        else
        {
            TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
            TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
        }
        sithMoveAssistTest_AssertOptionOffMatchesOriginal(bModel != 0,
            LEDGESCENE_SQUARE_SIDE_PASS, 20.0f);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeBlockedLeftContinuesToTheRightLedge)
{
    sithMoveAssistTest_PrepareLeftBlockedRightHits();
    sithMoveAssist_SetEnabled(1);
    const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
    if ( SITHMOVEASSIST_TEST_SUPPORTED )
    {
        TEST_ASSERT_TRUE(outcome.distance >= 0.0f);
        TEST_ASSERT_EQUAL_FLOAT(0.02f, outcome.pos.x);
        TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
        TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[1], outcome.pSurf);
        TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[1], outcome.pMemSurf);
        TEST_ASSERT_NULL(outcome.pMemFace);
        TEST_ASSERT_NULL(outcome.pMemModel);
    }
    else
    {
        TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, outcome.pos.x);
    }

    // Option off matches the original in the same scene.
    sithMoveAssistTest_PrepareLeftBlockedRightHits();
    sithMoveAssist_SetEnabled(0);
    const SithMoveAssistLedgeOutcome original = sithMoveAssistTest_RunFindLedge(1);
    sithMoveAssistTest_PrepareLeftBlockedRightHits();
    const SithMoveAssistLedgeOutcome wrapped = sithMoveAssistTest_RunFindLedge(0);
    sithMoveAssistTest_AssertOutcomesEqual(&original, &wrapped);
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, SideProbeAcrossAdjoinUsesTheNeighbourSector)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        sithMoveAssistTest_PrepareAdjoinCross(bModel != 0);
        sithMoveAssist_SetEnabled(1);
        const SithMoveAssistLedgeOutcome outcome = sithMoveAssistTest_RunFindLedge(0);
        if ( SITHMOVEASSIST_TEST_SUPPORTED )
        {
            TEST_ASSERT_TRUE(outcome.distance >= 0.0f);
            TEST_ASSERT_EQUAL_FLOAT(0.01f, outcome.pos.x);
            TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSectors[1], PLAYER->pInSector);
            TEST_ASSERT_EQUAL_FLOAT(-0.2f, outcome.velocity.z);
            if ( bModel )
            {
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_meshFace, outcome.pMemFace);
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_model, outcome.pMemModel);
            }
            else
            {
                TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[2], outcome.pMemSurf);
            }
        }
        else
        {
            TEST_ASSERT_EQUAL_FLOAT(-1.0f, outcome.distance);
            TEST_ASSERT_EQUAL_FLOAT(-0.01f, outcome.pos.x);
            TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSectors[0], PLAYER->pInSector);
        }

        // Option off matches the original in the two-sector scene too.
        sithMoveAssistTest_PrepareAdjoinCross(bModel != 0);
        sithMoveAssist_SetEnabled(0);
        const SithMoveAssistLedgeOutcome original = sithMoveAssistTest_RunFindLedge(1);
        const SithSector* pOriginalSector = PLAYER->pInSector;
        sithMoveAssistTest_PrepareAdjoinCross(bModel != 0);
        const SithMoveAssistLedgeOutcome wrapped = sithMoveAssistTest_RunFindLedge(0);
        const SithSector* pWrappedSector = PLAYER->pInSector;
        sithMoveAssistTest_AssertOutcomesEqual(&original, &wrapped);
        TEST_ASSERT_EQUAL_PTR(pOriginalSector, pWrappedSector);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, LedgeTooFastIsIgnored)
{
    for ( int bModel = 0; bModel < 2; ++bModel )
    {
        sithMoveAssistTest_PrepareLedge(bModel != 0, LEDGESCENE_ANGLES, 20.0f);
        PLAYER->moveInfo.physics.velocity = (rdVector3){ 0.0f, 0.0f, -1.2f };
        PLAYER->moveInfo.physics.thrust = (rdVector3){ 0.3f, 0.4f, 0.5f };
        PLAYER->moveInfo.physics.angularVelocity = (rdVector3){ 0.1f, 0.2f, 0.3f };
        sithMoveAssist_SetEnabled(1);
        sithPlayerControls_ProcessFallingMoveForTest(PLAYER, 0.0f);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, PLAYER->pos.x);
        TEST_ASSERT_EQUAL_FLOAT(-1.2f, PLAYER->moveInfo.physics.velocity.z);
        TEST_ASSERT_NULL(sithPlayerActions_g_pCurHitLedgeSurface);
        TEST_ASSERT_NULL(sithPlayerActions_g_pCurHitLedgeModelFace);
        TEST_ASSERT_NULL(sithPlayerActions_g_pCurHitLedgeModel);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, FallingCallGrabsThroughTheHelpAndStopsOnlyOnGrab)
{
    // A side probe moved Indy to the ledge and GrabLedge ran from there.
    sithMoveAssistTest_PrepareLedge(false, LEDGESCENE_RIGHT, 0.0f);
    sithMoveAssist_SetEnabled(1);
    sithPlayer_g_pLocalPlayerThing = NULL; // skip the presentation keyframe/sound block
    sithPlayerControls_ProcessFallingMoveForTest(PLAYER, 0.0f);
    if ( SITHMOVEASSIST_TEST_SUPPORTED )
    {
        TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_HANGING, PLAYER->moveStatus);
        TEST_ASSERT_EQUAL_FLOAT(0.02f, PLAYER->pos.x);
        TEST_ASSERT_EQUAL_FLOAT(0.082f, PLAYER->pos.z);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, PLAYER->moveInfo.physics.velocity.z);
        TEST_ASSERT_EQUAL_PTR(&sithMoveAssistTest_aSurfaces[0],
            sithPlayerActions_g_pCurHitLedgeSurface);
    }
    else
    {
        TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_FALLING, PLAYER->moveStatus);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, PLAYER->pos.x);
        TEST_ASSERT_EQUAL_FLOAT(-0.2f, PLAYER->moveInfo.physics.velocity.z);
    }

    // A refused help leaves velocity untouched and does not move or attach Indy.
    sithMoveAssistTest_PrepareLedge(false, LEDGESCENE_BLOCKED, 0.0f);
    sithMoveAssist_SetEnabled(1);
    sithPlayer_g_pLocalPlayerThing = NULL;
    sithPlayerControls_ProcessFallingMoveForTest(PLAYER, 0.0f);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_FALLING, PLAYER->moveStatus);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, PLAYER->pos.x);
    TEST_ASSERT_EQUAL_FLOAT(-0.2f, PLAYER->moveInfo.physics.velocity.z);
    TEST_ASSERT_EQUAL_INT(0, PLAYER->attach.flags);
    TEST_ASSERT_NULL(sithPlayerActions_g_pCurHitLedgeSurface);

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST_GROUP_RUNNER(sithMoveAssist)
{
    RUN_TEST_CASE(sithMoveAssist, PushPullWidensAnglesAndPromptMatchesPress);
    RUN_TEST_CASE(sithMoveAssist, PushPullUsesSnappedDirectionForTheLastDot);
    RUN_TEST_CASE(sithMoveAssist, PushPullWeaponInHandStaysOff);
    RUN_TEST_CASE(sithMoveAssist, LedgeAnglesDifferByGeometryAndOption);
    RUN_TEST_CASE(sithMoveAssist, LedgeMiddleMissesFindEitherSide);
    RUN_TEST_CASE(sithMoveAssist, LedgeBothSideProbesMissingRefuses);
    RUN_TEST_CASE(sithMoveAssist, LedgeBlockedSideWayRefusesAndChangesNothing);
    RUN_TEST_CASE(sithMoveAssist, LedgeEndOfSquareReachRefuses);
    RUN_TEST_CASE(sithMoveAssist, LedgeGroundTooCloseRefusesAndRemembersLikeOriginal);
    RUN_TEST_CASE(sithMoveAssist, LedgeSameLedgeTwiceInOneFallIsSkipped);
    RUN_TEST_CASE(sithMoveAssist, LedgeWeaponInHandRefuses);
    RUN_TEST_CASE(sithMoveAssist, LedgeSquareFailureContinuesToASideProbe);
    RUN_TEST_CASE(sithMoveAssist, LedgeBlockedLeftContinuesToTheRightLedge);
    RUN_TEST_CASE(sithMoveAssist, SideProbeAcrossAdjoinUsesTheNeighbourSector);
    RUN_TEST_CASE(sithMoveAssist, LedgeTooFastIsIgnored);
    RUN_TEST_CASE(sithMoveAssist, FallingCallGrabsThroughTheHelpAndStopsOnlyOnGrab);
}
