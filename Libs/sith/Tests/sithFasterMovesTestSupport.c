// Added: shared fixture for the Faster moves tests.
#include "sithFasterMovesTestSupport.h"

#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>
#include <std/Null/stdControlNull.h>

#define SITHFASTERMOVESTEST_LEDGE_Y 0.024f // where a grab leaves Indy at y 0
#define SITHFASTERMOVESTEST_LEDGE_Z 0.5f

typedef struct sSithFasterMovesTestAnimation
{
    rdKeyframe keyframe;
    rdKeyframeNode node;
    rdKeyframeNodeEntry aEntries[2];
} SithFasterMovesTestAnimation;

typedef enum eSithFasterMovesTestAnimationId
{
    ANIM_DOWN,
    ANIM_UP,
    ANIM_LEFT,
    ANIM_RIGHT,
    ANIM_PULLUP,
    ANIM_IDLE,
    ANIM_COUNT
} SithFasterMovesTestAnimationId;

static SithFasterMovesTestAnimation sithFasterMovesTest_aAnims[ANIM_COUNT];
static SithSurface* sithFasterMovesTest_pLedgeSurf;
static SithThing* sithFasterMovesTest_pLedgeThing;
static rdModel3 sithFasterMovesTest_ledgeModel;
static rdModel3Mesh sithFasterMovesTest_ledgeMesh;
static rdFace sithFasterMovesTest_ledgeFace;
static rdVector3 sithFasterMovesTest_aLedgeVertices[4];
static int sithFasterMovesTest_aLedgeIndices[4] = { 0, 1, 2, 3 };

// An animation for every weapon and move mode. Its root goes the way in a straight line and has
// arrived at the last frame.
static void sithFasterMovesTest_SetAnimation(SithFasterMovesTestAnimationId id, SithPuppetSubMode submode, size_t numFrames, rdVector3 way, rdKeyframeFlags flags)
{
    SithFasterMovesTestAnimation* pAnim = &sithFasterMovesTest_aAnims[id];
    memset(pAnim, 0, sizeof(*pAnim));

    const float step = 1.0f / (float)(numFrames - 1);
    pAnim->aEntries[0].flags  = 1;
    pAnim->aEntries[0].dpos   = (rdVector3){ way.x * step, way.y * step, way.z * step };
    pAnim->node.numEntries    = 1;
    pAnim->node.aEntries      = pAnim->aEntries;
    pAnim->keyframe.numFrames = numFrames;
    pAnim->keyframe.fps       = 30.0f;
    pAnim->keyframe.numJoints = 1;
    pAnim->keyframe.aNodes    = &pAnim->node;

    SithPuppetClass* pClass = (SithPuppetClass*)sithAutoMoveTest_GetPlayer()->pPuppetClass;
    for ( size_t i = 0; i < STD_ARRAYLEN(pClass->aModes); ++i )
    {
        pClass->aModes[i][submode].pKeyframe    = &pAnim->keyframe;
        pClass->aModes[i][submode].flags        = flags;
        pClass->aModes[i][submode].lowPriority  = 1;
        pClass->aModes[i][submode].highPriority = (flags & RDKEYFRAME_FORCEMOVE) != 0 ? 3 : 2;
    }
}

void sithFasterMovesTest_Startup(void)
{
    sithAutoMoveTest_Startup();
    sithFasterMoves_LoadConfig();
    sithControl_BindControl(SITHCONTROL_CRAWLTOGGLE, SITHFASTERMOVESTEST_KEY_CROUCH, (SithControlBindFlag)0);

    const rdKeyframeFlags move = RDKEYFRAME_NOLOOP | RDKEYFRAME_DISABLE_FADEIN | RDKEYFRAME_FORCEMOVE;
    sithFasterMovesTest_SetAnimation(ANIM_DOWN, SITHPUPPETSUBMODE_STAND2CRAWL, SITHFASTERMOVESTEST_DOWN_FRAMES,
        (rdVector3){ 0.0f, 0.0f, -SITHFASTERMOVESTEST_CROUCH_WAY }, move);
    sithFasterMovesTest_aAnims[ANIM_DOWN].keyframe.numMarkers       = 1;
    sithFasterMovesTest_aAnims[ANIM_DOWN].keyframe.aMarkerFrames[0] = 45.0f; // sets the crawl height
    sithFasterMovesTest_aAnims[ANIM_DOWN].keyframe.aMarkerTypes[0]  = RDKEYMARKER_CRAWL;
    sithFasterMovesTest_SetAnimation(ANIM_UP, SITHPUPPETSUBMODE_CRAWL2STAND, SITHFASTERMOVESTEST_UP_FRAMES,
        (rdVector3){ 0.0f, 0.0f, SITHFASTERMOVESTEST_CROUCH_WAY }, move);
    sithFasterMovesTest_SetAnimation(ANIM_LEFT, SITHPUPPETSUBMODE_HANGSHIMLEFT, SITHFASTERMOVESTEST_STEP_FRAMES,
        (rdVector3){ -SITHFASTERMOVESTEST_STEP_WAY, 0.0f, 0.0f }, move);
    sithFasterMovesTest_SetAnimation(ANIM_RIGHT, SITHPUPPETSUBMODE_HANGSHIMRIGHT, SITHFASTERMOVESTEST_STEP_FRAMES,
        (rdVector3){ SITHFASTERMOVESTEST_STEP_WAY, 0.0f, 0.0f }, move);
    sithFasterMovesTest_SetAnimation(ANIM_PULLUP, SITHPUPPETSUBMODE_MOUNTLEDGE, SITHFASTERMOVESTEST_PULLUP_FRAMES,
        (rdVector3){ 0.0f, 0.06f, 0.2f }, move);
    sithFasterMovesTest_SetAnimation(ANIM_IDLE, SITHPUPPETSUBMODE_HANGLEDGE, 20, (rdVector3){ 0.0f, 0.0f, 0.0f },
        RDKEYFRAME_DISABLE_FADEIN);

    sithFasterMovesTest_pLedgeSurf  = NULL;
    sithFasterMovesTest_pLedgeThing = NULL;
}

void sithFasterMovesTest_Shutdown(void)
{
    sithFasterMoves_LoadConfig();
    sithAutoMoveTest_Shutdown();
}

void sithFasterMovesTest_AddCeiling(float z)
{
    SithSurface* pCeiling = sithAutoMoveTest_AddWall(0.0f, (SithSurfaceFlag)0);
    rdVector3* aVertices  = &sithWorld_g_pCurrentWorld->aVertices[pCeiling->face.aVertices[0]];
    aVertices[0] = (rdVector3){ -5.0f, 5.0f, z };
    aVertices[1] = (rdVector3){ 5.0f, 5.0f, z };
    aVertices[2] = (rdVector3){ 5.0f, -5.0f, z };
    aVertices[3] = (rdVector3){ -5.0f, -5.0f, z };
    pCeiling->face.normal = (rdVector3){ 0.0f, 0.0f, -1.0f };
}

static void sithFasterMovesTest_SetLedgeCorners(rdVector3* aVertices, float xMin, float xMax, float topZ)
{
    aVertices[0] = (rdVector3){ xMin, SITHFASTERMOVESTEST_LEDGE_Y, topZ - 0.4f };
    aVertices[1] = (rdVector3){ xMax, SITHFASTERMOVESTEST_LEDGE_Y, topZ - 0.4f };
    aVertices[2] = (rdVector3){ xMax, SITHFASTERMOVESTEST_LEDGE_Y, topZ };
    aVertices[3] = (rdVector3){ xMin, SITHFASTERMOVESTEST_LEDGE_Y, topZ };
}

static void sithFasterMovesTest_Hang(rdFace* pFace, rdModel3Mesh* pMesh)
{
    SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    sithPuppet_RemoveAllTracks(pPlayer);
    pPlayer->pos = (rdVector3){ 0.0f, -0.01f, 0.3f };
    sithPlayerActions_GrabLedge(pPlayer, 0.0f, sithFasterMovesTest_pLedgeSurf, pFace, pMesh, sithFasterMovesTest_pLedgeThing);
    sithPuppet_PlayMode(pPlayer, SITHPUPPETSUBMODE_HANGLEDGE, NULL);
}

void sithFasterMovesTest_HangOnSurface(float xMin, float xMax)
{
    sithFasterMovesTest_pLedgeThing = NULL;
    sithFasterMovesTest_pLedgeSurf  = sithAutoMoveTest_AddWall(SITHFASTERMOVESTEST_LEDGE_Y, SITH_SURFACE_LEDGE);
    sithFasterMovesTest_SetLedgeCorners(&sithWorld_g_pCurrentWorld->aVertices[sithFasterMovesTest_pLedgeSurf->face.aVertices[0]],
        xMin, xMax, SITHFASTERMOVESTEST_LEDGE_Z);
    sithFasterMovesTest_Hang(NULL, NULL);
}

void sithFasterMovesTest_HangOnThing(float xMin, float xMax)
{
    memset(&sithFasterMovesTest_ledgeModel, 0, sizeof(sithFasterMovesTest_ledgeModel));
    memset(&sithFasterMovesTest_ledgeMesh, 0, sizeof(sithFasterMovesTest_ledgeMesh));
    memset(&sithFasterMovesTest_ledgeFace, 0, sizeof(sithFasterMovesTest_ledgeFace));

    SithThing* pThing = sithAutoMoveTest_AddBlock();
    pThing->pos              = (rdVector3){ 0.0f, 0.0f, 0.2f };
    pThing->orient           = sithAutoMoveTest_GetPlayer()->orient;
    pThing->collide.type     = SITH_COLLIDE_FACE;
    pThing->collide.size     = 1.0f;
    pThing->renderData.type  = RD_THING_MODEL3;
    pThing->renderData.data.pModel3 = &sithFasterMovesTest_ledgeModel;
    sithFasterMovesTest_pLedgeSurf  = NULL;
    sithFasterMovesTest_pLedgeThing = pThing;

    sithFasterMovesTest_SetLedgeCorners(sithFasterMovesTest_aLedgeVertices, xMin, xMax,
        SITHFASTERMOVESTEST_LEDGE_Z - pThing->pos.z);
    sithFasterMovesTest_ledgeFace.numVertices = 4;
    sithFasterMovesTest_ledgeFace.aVertices   = sithFasterMovesTest_aLedgeIndices;
    sithFasterMovesTest_ledgeFace.flags       = RD_FF_3DO_LEDGE;
    sithFasterMovesTest_ledgeFace.normal      = (rdVector3){ 0.0f, -1.0f, 0.0f };
    sithFasterMovesTest_ledgeMesh.numFaces    = 1;
    sithFasterMovesTest_ledgeMesh.aFaces      = &sithFasterMovesTest_ledgeFace;
    sithFasterMovesTest_ledgeMesh.numVertices = 4;
    sithFasterMovesTest_ledgeMesh.apVertices  = sithFasterMovesTest_aLedgeVertices;
    sithFasterMovesTest_ledgeModel.aGeos[0].numMeshes = 1;
    sithFasterMovesTest_ledgeModel.aGeos[0].aMeshes   = &sithFasterMovesTest_ledgeMesh;
    sithFasterMovesTest_Hang(&sithFasterMovesTest_ledgeFace, &sithFasterMovesTest_ledgeMesh);
}

void sithFasterMovesTest_AddLedgeAbove(void)
{
    sithAutoMoveTest_AddSecondWall(SITHFASTERMOVESTEST_LEDGE_Y, SITHFASTERMOVESTEST_LEDGE_Z, SITHFASTERMOVESTEST_LEDGE_Z + 0.3f, SITH_SURFACE_LEDGE);
}

void sithFasterMovesTest_SetLedge(bool bLedge)
{
    if ( sithFasterMovesTest_pLedgeSurf )
    {
        sithFasterMovesTest_pLedgeSurf->flags &= ~SITH_SURFACE_LEDGE;
        sithFasterMovesTest_pLedgeSurf->flags |= bLedge ? SITH_SURFACE_LEDGE : 0;
    }

    sithFasterMovesTest_ledgeFace.flags = bLedge ? RD_FF_3DO_LEDGE : 0;
}

rdPuppetTrack* sithFasterMovesTest_GetTrack(SithPuppetSubMode submode)
{
    SithThing* pPlayer            = sithAutoMoveTest_GetPlayer();
    const SithPuppetTrack* pTrack = sithPuppet_GetModeTrack(pPlayer, submode);
    return pTrack ? &pPlayer->renderData.pPuppet->aTracks[pTrack->trackNum] : NULL;
}

bool sithFasterMovesTest_IsMoving(void)
{
    return sithAutoMoveTest_GetPlayer()->thingInfo.actorInfo.bForceMovePlay == 1;
}

int sithFasterMovesTest_Finish(int maxTicks)
{
    return sithAutoMoveTest_FinishPush(maxTicks);
}

void sithFasterMovesTest_Press(int keyId, int numTicks)
{
    stdControl_QueueKeyEvent(keyId, 1);
    sithAutoMoveTest_Ticks(numTicks);
    stdControl_QueueKeyEvent(keyId, 0);
}
