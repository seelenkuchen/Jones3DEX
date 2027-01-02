// Added: shared fixture for the Auto-grab ladders and Keep pushing blocks tests.
#include "sithAutoMoveTestSupport.h"

#include "sithModernKeyboardTestSupport.h"

#include <string.h>

#include <rdroid/Math/rdVector.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithAnimate.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithLadderGrab.h>
#include <sith/Gameplay/sithMoveAssist.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithPushChain.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>

#include <sound/Sound.h>

#include <std/General/stdKeys.h>
#include <std/General/stdMath.h>
#include <std/General/stdUtil.h>

#define SITHAUTOMOVETEST_HEIGHT     0.09f
#define SITHAUTOMOVETEST_RADIUS     0.04f
#define SITHAUTOMOVETEST_BLOCKSIZE  0.05f
#define SITHAUTOMOVETEST_PUSHLENGTH 0.2f

static SithWorld sithAutoMoveTest_world;
static SithSector sithAutoMoveTest_sector;
static SithSurface sithAutoMoveTest_aSurfaces[3];
static int sithAutoMoveTest_aFaceVerts[3][4];
static rdVector3 sithAutoMoveTest_aVertices[12];
static SithThing sithAutoMoveTest_block;
static SithPlayer sithAutoMoveTest_playerInfo;

static rdPuppet sithAutoMoveTest_puppet;
static rdModel3 sithAutoMoveTest_model;
static rdModel3HNode sithAutoMoveTest_node;
static rdMatrix34 sithAutoMoveTest_aJoints[1];
static rdVector3 sithAutoMoveTest_aTweakedAngles[1];
static SithPuppetState sithAutoMoveTest_puppetState;
static SithPuppetClass sithAutoMoveTest_puppetClass;
static rdKeyframe sithAutoMoveTest_loopKf;
static rdKeyframe sithAutoMoveTest_onceKf;
static rdKeyframe sithAutoMoveTest_pushKf;
static rdKeyframe sithAutoMoveTest_pullKf;
static rdKeyframeNode sithAutoMoveTest_aStillNodes[1];
static rdKeyframeNode sithAutoMoveTest_aPushNodes[1];
static rdKeyframeNode sithAutoMoveTest_aPullNodes[1];
static rdKeyframeNodeEntry sithAutoMoveTest_aPushEntries[1];
static rdKeyframeNodeEntry sithAutoMoveTest_aPullEntries[1];
static float sithAutoMoveTest_stickX;
static float sithAutoMoveTest_stickY;

static SithAutoMoveTestScripts sithAutoMoveTest_pfScripts;
static int sithAutoMoveTest_numComments;

// The player controls of this suite are compiled with the voice call renamed to this recorder.
tSoundChannelHandle J3DAPI sithAutoMoveTest_PlayVoiceModeRandom(SithThing* pThing, SithSoundClassMode mode)
{
    (void)pThing;
    (void)mode;
    ++sithAutoMoveTest_numComments;
    return SOUND_INVALIDHANDLE;
}

static void sithAutoMoveTest_SetMode(SithPuppetSubMode mode, rdKeyframe* pKeyframe, rdKeyframeFlags flags)
{
    sithAutoMoveTest_puppetClass.aModes[0][mode].pKeyframe    = pKeyframe;
    sithAutoMoveTest_puppetClass.aModes[0][mode].flags        = flags;
    sithAutoMoveTest_puppetClass.aModes[0][mode].lowPriority  = 1;
    sithAutoMoveTest_puppetClass.aModes[0][mode].highPriority = 2;
}

static void sithAutoMoveTest_SetKeyframe(rdKeyframe* pKeyframe, size_t numFrames, float fps, rdKeyframeNode* aNodes)
{
    memset(pKeyframe, 0, sizeof(*pKeyframe));
    pKeyframe->numFrames = numFrames;
    pKeyframe->fps       = fps;
    pKeyframe->numJoints = 1;
    pKeyframe->aNodes    = aNodes;
}

// A push or pull animation: its root goes straight along by way units.
static void sithAutoMoveTest_SetMoveKeyframe(rdKeyframe* pKeyframe, size_t numFrames, rdKeyframeNode* aNodes, rdKeyframeNodeEntry* aEntries, float way)
{
    memset(aNodes, 0, sizeof(*aNodes));
    memset(aEntries, 0, sizeof(*aEntries));
    aEntries[0].flags    = 1;
    aEntries[0].dpos.y   = way / (float)numFrames;
    aNodes[0].numEntries = 1;
    aNodes[0].aEntries   = aEntries;
    sithAutoMoveTest_SetKeyframe(pKeyframe, numFrames, SITHAUTOMOVETEST_FPS, aNodes);
}

void sithAutoMoveTest_SetPushFrames(size_t numFrames)
{
    sithAutoMoveTest_SetMoveKeyframe(&sithAutoMoveTest_pushKf, numFrames, sithAutoMoveTest_aPushNodes, sithAutoMoveTest_aPushEntries,
        SITHAUTOMOVETEST_PUSHLENGTH);
}

static void sithAutoMoveTest_SetUpPuppet(SithThing* pPlayer)
{
    memset(&sithAutoMoveTest_puppet, 0, sizeof(sithAutoMoveTest_puppet));
    memset(&sithAutoMoveTest_model, 0, sizeof(sithAutoMoveTest_model));
    memset(&sithAutoMoveTest_node, 0, sizeof(sithAutoMoveTest_node));
    memset(sithAutoMoveTest_aJoints, 0, sizeof(sithAutoMoveTest_aJoints));
    memset(sithAutoMoveTest_aTweakedAngles, 0, sizeof(sithAutoMoveTest_aTweakedAngles));
    memset(&sithAutoMoveTest_puppetState, 0, sizeof(sithAutoMoveTest_puppetState));
    memset(&sithAutoMoveTest_puppetClass, 0, sizeof(sithAutoMoveTest_puppetClass));
    memset(sithAutoMoveTest_aStillNodes, 0, sizeof(sithAutoMoveTest_aStillNodes));

    sithAutoMoveTest_SetKeyframe(&sithAutoMoveTest_loopKf, 20, 25.0f, sithAutoMoveTest_aStillNodes);
    sithAutoMoveTest_SetKeyframe(&sithAutoMoveTest_onceKf, 20, 25.0f, sithAutoMoveTest_aStillNodes);
    sithAutoMoveTest_SetPushFrames(SITHAUTOMOVETEST_PUSHFRAMES);
    sithAutoMoveTest_SetMoveKeyframe(&sithAutoMoveTest_pullKf, SITHAUTOMOVETEST_PUSHFRAMES, sithAutoMoveTest_aPullNodes, sithAutoMoveTest_aPullEntries,
        -SITHAUTOMOVETEST_PUSHLENGTH);

    const rdKeyframeFlags once = RDKEYFRAME_NOLOOP | RDKEYFRAME_DISABLE_FADEIN;
    const rdKeyframeFlags move = once | RDKEYFRAME_FORCEMOVE;
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_STAND, &sithAutoMoveTest_loopKf, RDKEYFRAME_DISABLE_FADEIN);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_WALK, &sithAutoMoveTest_loopKf, RDKEYFRAME_DISABLE_FADEIN);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_RUN, &sithAutoMoveTest_loopKf, RDKEYFRAME_DISABLE_FADEIN);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_MOUNTWALL, &sithAutoMoveTest_onceKf, once);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_CLIMBWALLIDLE, &sithAutoMoveTest_loopKf, RDKEYFRAME_DISABLE_FADEIN);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_CLIMBWALLUP, &sithAutoMoveTest_onceKf, move);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_CLIMBWALLDOWN, &sithAutoMoveTest_onceKf, move);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_CLIMBWALLLEFT, &sithAutoMoveTest_onceKf, move);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_CLIMBWALLRIGHT, &sithAutoMoveTest_onceKf, move);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_PUSHPULLREADY, &sithAutoMoveTest_onceKf, once);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_PUSHITEM, &sithAutoMoveTest_pushKf, move);
    sithAutoMoveTest_SetMode(SITHPUPPETSUBMODE_PULLITEM, &sithAutoMoveTest_pullKf, move);

    sithAutoMoveTest_model.numHNodes       = 1;
    sithAutoMoveTest_model.aHierarchyNodes = &sithAutoMoveTest_node;

    pPlayer->renderData.type            = RD_THING_MODEL3;
    pPlayer->renderData.data.pModel3    = &sithAutoMoveTest_model;
    pPlayer->renderData.pThing          = pPlayer;
    pPlayer->renderData.pPuppet         = &sithAutoMoveTest_puppet;
    pPlayer->renderData.paJointMatrices = sithAutoMoveTest_aJoints;
    pPlayer->renderData.apTweakedAngles = sithAutoMoveTest_aTweakedAngles;
    sithAutoMoveTest_puppet.pThing      = &pPlayer->renderData;

    pPlayer->pPuppetClass = &sithAutoMoveTest_puppetClass;
    pPlayer->pPuppetState = &sithAutoMoveTest_puppetState;
}

static SithSurface* sithAutoMoveTest_SetSurface(int idx, const rdVector3* aCorners, const rdVector3* pNormal, SithSurfaceFlag flags)
{
    SithSurface* pSurf = &sithAutoMoveTest_aSurfaces[idx];
    memset(pSurf, 0, sizeof(*pSurf));
    for ( int i = 0; i < 4; ++i )
    {
        sithAutoMoveTest_aVertices[idx * 4 + i] = aCorners[i];
        sithAutoMoveTest_aFaceVerts[idx][i]     = idx * 4 + i;
    }

    pSurf->pSector          = &sithAutoMoveTest_sector;
    pSurf->flags            = flags;
    pSurf->face.numVertices = 4;
    pSurf->face.aVertices   = sithAutoMoveTest_aFaceVerts[idx];
    pSurf->face.normal      = *pNormal;

    sithAutoMoveTest_sector.numSurfaces = idx + 1;
    sithAutoMoveTest_world.numSurfaces  = idx + 1;
    sithAutoMoveTest_world.numVertices  = (idx + 1) * 4;
    return pSurf;
}

static void sithAutoMoveTest_SetUpWorld(void)
{
    memset(&sithAutoMoveTest_world, 0, sizeof(sithAutoMoveTest_world));
    memset(&sithAutoMoveTest_sector, 0, sizeof(sithAutoMoveTest_sector));
    memset(&sithAutoMoveTest_block, 0, sizeof(sithAutoMoveTest_block));
    memset(&sithAutoMoveTest_playerInfo, 0, sizeof(sithAutoMoveTest_playerInfo));

    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithAutoMoveTest_sector.collideBox.v0 = (rdVector3){ -10.0f, -10.0f, -1.0f };
    sithAutoMoveTest_sector.collideBox.v1 = (rdVector3){ 10.0f, 10.0f, 2.0f };
    sithAutoMoveTest_sector.radius        = 20.0f;
    sithAutoMoveTest_sector.pFirstSurface = sithAutoMoveTest_aSurfaces;

    sithAutoMoveTest_world.aVertices  = sithAutoMoveTest_aVertices;
    sithAutoMoveTest_world.aSectors   = &sithAutoMoveTest_sector;
    sithAutoMoveTest_world.numSectors = 1;
    sithAutoMoveTest_world.aSurfaces  = sithAutoMoveTest_aSurfaces;
    sithAutoMoveTest_world.aThings    = pPlayer;
    sithAutoMoveTest_world.numThings  = 1;

    const rdVector3 aFloor[4] = { { -5.0f, -5.0f, 0.0f }, { 5.0f, -5.0f, 0.0f }, { 5.0f, 5.0f, 0.0f }, { -5.0f, 5.0f, 0.0f } };
    const rdVector3 up        = { 0.0f, 0.0f, 1.0f };
    SithSurface* pFloor       = sithAutoMoveTest_SetSurface(0, aFloor, &up, SITH_SURFACE_ISFLOOR | SITH_SURFACE_COLLISION);

    pPlayer->pInSector                      = &sithAutoMoveTest_sector;
    pPlayer->pos                            = (rdVector3){ 0.0f, 0.0f, SITHAUTOMOVETEST_HEIGHT };
    pPlayer->controlType                    = SITH_CT_PLAYER;
    pPlayer->collide.type                   = SITH_COLLIDE_SPHERE;
    pPlayer->collide.size                   = SITHAUTOMOVETEST_RADIUS;
    pPlayer->collide.movesize               = SITHAUTOMOVETEST_RADIUS;
    pPlayer->moveInfo.physics.height        = SITHAUTOMOVETEST_HEIGHT;
    pPlayer->moveInfo.physics.surfDrag      = 2.0f;
    pPlayer->thingInfo.actorInfo.maxThrust  = 1.0f;
    pPlayer->thingInfo.actorInfo.pPlayer    = &sithAutoMoveTest_playerInfo;
    pPlayer->thingInfo.actorInfo.weaponInfo.selectedWeaponID   = SITHWEAPON_NOWEAPONSELECTED;
    pPlayer->thingInfo.actorInfo.weaponInfo.deselectedWeaponID = SITHWEAPON_NOWEAPONDESELECTED;
    pPlayer->attach.flags                                 = SITH_ATTACH_SURFACE;
    pPlayer->attach.pFace                                 = &pFloor->face;
    pPlayer->attach.attachedToStructure.pSurfaceAttached = pFloor;
    sithAutoMoveTest_SetWeapon(SITHWEAPON_NO_WEAPON);

    sithWorld_g_pCurrentWorld        = &sithAutoMoveTest_world;
    sithCamera_g_pCurCamera->pSector = &sithAutoMoveTest_sector;
}

void sithAutoMoveTest_Startup(void)
{
    sithModernKeyboardTest_Startup();
    sithAutoMoveTest_SetStick(0.0f, 0.0f);

    // The controls read more keys than the movement layer.
    sithControl_Close();
    static const SithControlFunction aOwnKeys[] = {
        SITHCONTROL_FORWARD, SITHCONTROL_BACK, SITHCONTROL_TURNLEFT, SITHCONTROL_TURNRIGHT,
        SITHCONTROL_LEFT, SITHCONTROL_RIGHT, SITHCONTROL_JUMP, SITHCONTROL_RUNFWD, SITHCONTROL_ACT1,
        SITHCONTROL_TARGETLOCK, SITHCONTROL_STPLEFT, SITHCONTROL_STPRIGHT, SITHCONTROL_QUICKSTEP };
    for ( int keyId = 0; keyId < (int)SITHCONTROL_MAXFUNCTIONS; ++keyId )
    {
        bool bOwnKey = false;
        for ( size_t i = 0; i < STD_ARRAYLEN(aOwnKeys); ++i )
        {
            bOwnKey = bOwnKey || (int)aOwnKeys[i] == keyId;
        }

        if ( !bOwnKey )
        {
            sithControl_RegisterKeyFunction((SithControlFunction)keyId);
        }
    }
    sithControl_Open();
    sithControl_BindControl(SITHCONTROL_ACT2, SITHAUTOMOVETEST_KEY_ACTIVATE, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_ACT3, SITHAUTOMOVETEST_KEY_ROLL, (SithControlBindFlag)0);

    sithCollision_ResetGlobals();
    sithCollision_Startup();
    sithAnimate_Startup();
    sithAnimate_Open();
    sithWeapon_ResetGlobals();
    sithTime_g_bPaused     = 0;
    sithTime_g_clockTime   = 1000u;
    sithCamera_g_stateFlags = (SithCameraState)0;

    sithMoveAssist_LoadConfig();
    sithLadderGrab_LoadConfig();
    sithPushChain_LoadConfig();
    sithPlayerControls_Reset();

    sithAutoMoveTest_SetUpWorld();
    sithAutoMoveTest_SetUpPuppet(sithModernKeyboardTest_GetPlayer());
    sithAutoMoveTest_pfScripts   = NULL;
    sithAutoMoveTest_numComments = 0;
}

void sithAutoMoveTest_Shutdown(void)
{
    sithPuppet_RemoveAllTracks(sithModernKeyboardTest_GetPlayer());
    sithAnimate_Close();
    sithAnimate_Shutdown();
    sithPlayerControls_Reset();
    sithCamera_g_stateFlags   = (SithCameraState)0;
    sithTime_g_bPaused        = 0;
    sithWorld_g_pCurrentWorld = NULL;
    sithModernKeyboardTest_ResetStick();
    sithModernKeyboardTest_Shutdown();
    sithCollision_Shutdown();
}

SithThing* sithAutoMoveTest_GetPlayer(void)
{
    return sithModernKeyboardTest_GetPlayer();
}

SithSurface* sithAutoMoveTest_GetFloor(void)
{
    return &sithAutoMoveTest_aSurfaces[0];
}

SithSector* sithAutoMoveTest_GetSector(void)
{
    return &sithAutoMoveTest_sector;
}

SithSurface* sithAutoMoveTest_AddWall(float y, SithSurfaceFlag flags)
{
    const rdVector3 aWall[4] = { { -5.0f, y, 0.0f }, { 5.0f, y, 0.0f }, { 5.0f, y, 1.0f }, { -5.0f, y, 1.0f } };
    const rdVector3 normal   = { 0.0f, -1.0f, 0.0f };
    return sithAutoMoveTest_SetSurface(1, aWall, &normal, flags | SITH_SURFACE_COLLISION);
}

SithSurface* sithAutoMoveTest_AddSecondWall(float y, float zMin, float zMax, SithSurfaceFlag flags)
{
    const rdVector3 aWall[4] = { { -5.0f, y, zMin }, { 5.0f, y, zMin }, { 5.0f, y, zMax }, { -5.0f, y, zMax } };
    const rdVector3 normal   = { 0.0f, -1.0f, 0.0f };
    return sithAutoMoveTest_SetSurface(2, aWall, &normal, flags | SITH_SURFACE_COLLISION);
}

SithThing* sithAutoMoveTest_AddBlock(void)
{
    SithThing* pBlock = &sithAutoMoveTest_block;
    pBlock->idx              = 1;
    pBlock->signature        = 77;
    pBlock->type             = SITH_THING_COG;
    pBlock->flags            = SITH_TF_MOVABLE;
    pBlock->moveType         = SITH_MT_PHYSICS;
    pBlock->pInSector        = &sithAutoMoveTest_sector;
    pBlock->collide.type     = SITH_COLLIDE_SPHERE;
    pBlock->collide.size     = SITHAUTOMOVETEST_BLOCKSIZE;
    pBlock->collide.movesize = SITHAUTOMOVETEST_BLOCKSIZE;
    pBlock->orient           = sithAutoMoveTest_GetPlayer()->orient;
    pBlock->pos              = (rdVector3){ 0.0f, SITHAUTOMOVETEST_RADIUS + SITHAUTOMOVETEST_BLOCKSIZE + 0.001f, SITHAUTOMOVETEST_HEIGHT };
    pBlock->attach.flags     = SITH_ATTACH_SURFACE | SITH_ATTACH_NOMOVE;
    pBlock->attach.pFace     = &sithAutoMoveTest_GetFloor()->face;
    pBlock->attach.attachedToStructure.pSurfaceAttached = sithAutoMoveTest_GetFloor();
    sithAutoMoveTest_sector.pFirstThingInSector = pBlock;
    return pBlock;
}

static void sithAutoMoveTest_SetYaw(rdMatrix34* pOrient, float yawDeg)
{
    float sinYaw, cosYaw;
    stdMath_SinCos(yawDeg, &sinYaw, &cosYaw);
    pOrient->lvec = (rdVector3){ -sinYaw, cosYaw, 0.0f };
    pOrient->rvec = (rdVector3){ cosYaw, sinYaw, 0.0f };
    pOrient->uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
}

void sithAutoMoveTest_FaceYaw(float yawDeg)
{
    sithAutoMoveTest_SetYaw(&sithAutoMoveTest_GetPlayer()->orient, yawDeg);
}

void sithAutoMoveTest_SetCameraYaw(float yawDeg)
{
    sithAutoMoveTest_SetYaw(&sithCamera_g_pCurCamera->orient, yawDeg);
}

void sithAutoMoveTest_SetWeapon(int weaponId)
{
    sithAutoMoveTest_playerInfo.curWeaponID = weaponId;
    sithAutoMoveTest_GetPlayer()->thingInfo.actorInfo.weaponInfo.curWeaponID = weaponId;
}

void sithAutoMoveTest_SetScripts(SithAutoMoveTestScripts pfScripts)
{
    sithAutoMoveTest_pfScripts = pfScripts;
}

bool sithAutoMoveTest_IsPushing(void)
{
    return sithAutoMoveTest_GetPlayer()->thingInfo.actorInfo.bForceMovePlay == 1;
}

void sithAutoMoveTest_SetStick(float x, float y)
{
    sithAutoMoveTest_stickX = x;
    sithAutoMoveTest_stickY = y;
    sithModernKeyboardTest_SetStick(x, y);
}

void sithAutoMoveTest_Tick(void)
{
    SithThing* pPlayer = sithAutoMoveTest_GetPlayer();
    sithControl_ReadControls();
    sithModernKeyboardTest_SetStick(sithAutoMoveTest_stickX, sithAutoMoveTest_stickY); // the read centres it
    sithTime_g_clockTime += (tStdTime)(SITHAUTOMOVETEST_TICK * 1000.0f);

    sithAnimate_Update(SITHAUTOMOVETEST_TICK);
    sithPlayerControls_Process(pPlayer, SITHAUTOMOVETEST_TICK);
    sithPuppet_UpdatePuppet(pPlayer, SITHAUTOMOVETEST_TICK);
    if ( sithAutoMoveTest_pfScripts )
    {
        sithAutoMoveTest_pfScripts();
    }
}

void sithAutoMoveTest_Ticks(int numTicks)
{
    for ( int i = 0; i < numTicks; ++i )
    {
        sithAutoMoveTest_Tick();
    }
}

int sithAutoMoveTest_FinishPush(int maxTicks)
{
    for ( int i = 1; i <= maxTicks; ++i )
    {
        sithAutoMoveTest_Tick();
        if ( !sithAutoMoveTest_IsPushing() )
        {
            return i;
        }
    }
    return -1;
}

int sithAutoMoveTest_GetCommentCount(void)
{
    return sithAutoMoveTest_numComments;
}
