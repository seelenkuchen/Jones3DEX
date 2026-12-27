// Added: shared fixture for the Modern held quick-step and slow-walk tap tests.
#include "sithModernStepTestSupport.h"

#include <math.h>
#include <string.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdKeys.h>
#include <std/General/stdMath.h>
#include <std/General/stdUtil.h>

#include "sithModernKeyboardTestSupport.h"

#define SITHMODERNSTEPTEST_MAX_VERTICES 8

static SithWorld sithModernStepTest_world;
static SithSector sithModernStepTest_sector;
static SithSurface sithModernStepTest_aSurfaces[2];
static int sithModernStepTest_aFaceVerts[2][4];
static rdVector3 sithModernStepTest_aVertices[SITHMODERNSTEPTEST_MAX_VERTICES];
static SithThing sithModernStepTest_target;
static SithPlayer sithModernStepTest_playerInfo;
static rdPuppet sithModernStepTest_puppet;
static rdThing sithModernStepTest_rdThing;
static rdModel3 sithModernStepTest_model;
static SithPuppetState sithModernStepTest_puppetState;
static SithPuppetClass sithModernStepTest_puppetClass;
static rdKeyframe sithModernStepTest_strafeKf;
static rdKeyframe sithModernStepTest_walkKf;
static rdKeyframe sithModernStepTest_walkBackKf;
static rdKeyframe sithModernStepTest_standKf;
static float sithModernStepTest_slopeTan;
static float sithModernStepTest_slopeGx;
static float sithModernStepTest_slopeGy;

void sithModernStepTest_Startup(void)
{
    sithModernKeyboardTest_Startup();
    sithModernCamera_ResetGlobals();
    sithCollision_ResetGlobals();
    sithCollision_Startup();
}

void sithModernStepTest_Shutdown(void)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    if ( pPlayer->pPuppetState && pPlayer->renderData.pPuppet )
    {
        sithPuppet_RemoveAllTracks(pPlayer);
    }

    sithPlayerActions_CancelTimedStep();
    sithWorld_g_pCurrentWorld = NULL;
    sithModernKeyboardTest_ResetStick();
    sithModernKeyboardTest_Shutdown();
    sithCollision_Shutdown();
}

void sithModernStepTest_ResetWorld(float floorEdgeY)
{
    sithModernKeyboardTest_ResetWorld();
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    if ( pPlayer->pPuppetState && pPlayer->renderData.pPuppet )
    {
        sithPuppet_RemoveAllTracks(pPlayer);
    }

    memset(&sithModernStepTest_world, 0, sizeof(sithModernStepTest_world));
    memset(&sithModernStepTest_sector, 0, sizeof(sithModernStepTest_sector));
    memset(sithModernStepTest_aSurfaces, 0, sizeof(sithModernStepTest_aSurfaces));
    memset(sithModernStepTest_aFaceVerts, 0, sizeof(sithModernStepTest_aFaceVerts));
    memset(sithModernStepTest_aVertices, 0, sizeof(sithModernStepTest_aVertices));
    memset(&sithModernStepTest_target, 0, sizeof(sithModernStepTest_target));
    memset(&sithModernStepTest_playerInfo, 0, sizeof(sithModernStepTest_playerInfo));
    memset(&sithModernStepTest_puppet, 0, sizeof(sithModernStepTest_puppet));
    memset(&sithModernStepTest_rdThing, 0, sizeof(sithModernStepTest_rdThing));
    memset(&sithModernStepTest_model, 0, sizeof(sithModernStepTest_model));
    memset(&sithModernStepTest_puppetState, 0, sizeof(sithModernStepTest_puppetState));
    memset(&sithModernStepTest_puppetClass, 0, sizeof(sithModernStepTest_puppetClass));
    memset(&sithModernStepTest_strafeKf, 0, sizeof(sithModernStepTest_strafeKf));
    memset(&sithModernStepTest_walkKf, 0, sizeof(sithModernStepTest_walkKf));
    memset(&sithModernStepTest_walkBackKf, 0, sizeof(sithModernStepTest_walkBackKf));
    memset(&sithModernStepTest_standKf, 0, sizeof(sithModernStepTest_standKf));
    sithModernStepTest_slopeTan = 0.0f;
    sithModernStepTest_slopeGx  = 0.0f;
    sithModernStepTest_slopeGy  = 0.0f;

    sithModernStepTest_aVertices[0] = (rdVector3){ -1.0f, -1.0f, 0.0f };
    sithModernStepTest_aVertices[1] = (rdVector3){ 1.0f, -1.0f, 0.0f };
    sithModernStepTest_aVertices[2] = (rdVector3){ 1.0f, floorEdgeY, 0.0f };
    sithModernStepTest_aVertices[3] = (rdVector3){ -1.0f, floorEdgeY, 0.0f };
    for ( int i = 0; i < 4; ++i )
    {
        sithModernStepTest_aFaceVerts[0][i] = i;
    }

    SithSurface* pFloor = &sithModernStepTest_aSurfaces[0];
    pFloor->pSector = &sithModernStepTest_sector;
    pFloor->flags = SITH_SURFACE_ISFLOOR | SITH_SURFACE_COLLISION;
    pFloor->face.numVertices = 4;
    pFloor->face.aVertices = sithModernStepTest_aFaceVerts[0];
    pFloor->face.normal = (rdVector3){ 0.0f, 0.0f, 1.0f };

    sithModernStepTest_sector.flags = 0;
    sithModernStepTest_sector.collideBox.v0 = (rdVector3){ -10.0f, -10.0f, -1.0f };
    sithModernStepTest_sector.collideBox.v1 = (rdVector3){ 10.0f, 10.0f, 1.0f };
    sithModernStepTest_sector.numSurfaces = 1;
    sithModernStepTest_sector.pFirstSurface = pFloor;
    sithModernStepTest_sector.radius = 10.0f;

    sithModernStepTest_world.numVertices = 4;
    sithModernStepTest_world.aVertices = sithModernStepTest_aVertices;
    sithModernStepTest_world.numSectors = 1;
    sithModernStepTest_world.aSectors = &sithModernStepTest_sector;
    sithModernStepTest_world.numSurfaces = 1;
    sithModernStepTest_world.aSurfaces = pFloor;
    sithModernStepTest_world.numThings = 1;
    sithModernStepTest_world.aThings = pPlayer;
    sithModernStepTest_world.gravity = 0.5f;

    pPlayer->idx = 0;
    pPlayer->pInSector = &sithModernStepTest_sector;
    pPlayer->pos = (rdVector3){ 0.0f, 0.0f, 0.09f };
    pPlayer->collide.type = SITH_COLLIDE_SPHERE;
    pPlayer->collide.movesize = 0.04f;
    pPlayer->moveInfo.physics.height = 0.09f;
    pPlayer->moveInfo.physics.flags = SITH_PF_USETHRUST | SITH_PF_ALIGNUP;
    pPlayer->moveInfo.physics.surfDrag = 2.0f;
    pPlayer->thingInfo.actorInfo.maxThrust = 1.0f;
    pPlayer->attach.flags = SITH_ATTACH_SURFACE;
    pPlayer->attach.pFace = &pFloor->face;
    pPlayer->attach.attachedToStructure.pSurfaceAttached = pFloor;

    sithModernStepTest_playerInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    pPlayer->thingInfo.actorInfo.pPlayer = &sithModernStepTest_playerInfo;
    pPlayer->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_NOWEAPONSELECTED;
    pPlayer->thingInfo.actorInfo.weaponInfo.deselectedWeaponID = SITHWEAPON_NOWEAPONDESELECTED;
    pPlayer->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;

    sithModernStepTest_strafeKf.numFrames = 10;
    sithModernStepTest_strafeKf.fps = 25.0f;
    sithModernStepTest_walkKf.numFrames = 20;
    sithModernStepTest_walkKf.fps = 25.0f;
    sithModernStepTest_walkKf.flags = RDKEYFRAME_PUPPET_CONTROLLED | RDKEYFRAME_DISABLE_FADEIN;
    sithModernStepTest_walkBackKf.numFrames = 20;
    sithModernStepTest_walkBackKf.fps = 25.0f;
    sithModernStepTest_walkBackKf.flags = RDKEYFRAME_PUPPET_CONTROLLED | RDKEYFRAME_DISABLE_FADEIN;
    sithModernStepTest_standKf.numFrames = 20;
    sithModernStepTest_standKf.fps = 25.0f;

    sithModernStepTest_puppetClass.aModes[0][SITHPUPPETSUBMODE_STRAFELEFT].pKeyframe = &sithModernStepTest_strafeKf;
    sithModernStepTest_puppetClass.aModes[0][SITHPUPPETSUBMODE_WALK].pKeyframe = &sithModernStepTest_walkKf;
    sithModernStepTest_puppetClass.aModes[0][SITHPUPPETSUBMODE_WALK].flags = sithModernStepTest_walkKf.flags;
    sithModernStepTest_puppetClass.aModes[0][SITHPUPPETSUBMODE_WALKBACK].pKeyframe = &sithModernStepTest_walkBackKf;
    sithModernStepTest_puppetClass.aModes[0][SITHPUPPETSUBMODE_WALKBACK].flags = sithModernStepTest_walkBackKf.flags;
    sithModernStepTest_puppetClass.aModes[0][SITHPUPPETSUBMODE_STAND].pKeyframe = &sithModernStepTest_standKf;

    sithModernStepTest_rdThing.data.pModel3 = &sithModernStepTest_model;
    sithModernStepTest_rdThing.pThing = pPlayer;
    sithModernStepTest_puppet.pThing = &sithModernStepTest_rdThing;

    pPlayer->pPuppetClass = &sithModernStepTest_puppetClass;
    pPlayer->pPuppetState = &sithModernStepTest_puppetState;
    pPlayer->renderData.pPuppet = &sithModernStepTest_puppet;

    sithWorld_g_pCurrentWorld = &sithModernStepTest_world;
    sithCamera_g_pCurCamera->orient.dvec = (rdVector3){ 0.0f, 0.0f, 0.09f };
    sithCamera_g_pCurCamera->pSector = &sithModernStepTest_sector;
}

void sithModernStepTest_AddWall(float wallY, float floorEdgeY)
{
    (void)floorEdgeY;
    const int base = 4;
    sithModernStepTest_aVertices[base + 0] = (rdVector3){ -1.0f, wallY, 0.0f };
    sithModernStepTest_aVertices[base + 1] = (rdVector3){ 1.0f, wallY, 0.0f };
    sithModernStepTest_aVertices[base + 2] = (rdVector3){ 1.0f, wallY, 1.0f };
    sithModernStepTest_aVertices[base + 3] = (rdVector3){ -1.0f, wallY, 1.0f };
    for ( int i = 0; i < 4; ++i )
    {
        sithModernStepTest_aFaceVerts[1][i] = base + i;
    }

    SithSurface* pWall = &sithModernStepTest_aSurfaces[1];
    pWall->pSector = &sithModernStepTest_sector;
    pWall->flags = SITH_SURFACE_COLLISION;
    pWall->face.numVertices = 4;
    pWall->face.aVertices = sithModernStepTest_aFaceVerts[1];
    pWall->face.normal = (rdVector3){ 0.0f, -1.0f, 0.0f };

    sithModernStepTest_world.numVertices = base + 4;
    sithModernStepTest_world.numSurfaces = 2;
    sithModernStepTest_sector.numSurfaces = 2;
}

void sithModernStepTest_SetTarget(bool bPresent)
{
    if ( bPresent )
    {
        sithModernStepTest_target.type = SITH_THING_ACTOR;
        sithModernStepTest_target.pos = (rdVector3){ 0.0f, 1.0f, 0.09f };
        sithModernStepTest_target.pInSector = &sithModernStepTest_sector;
        sithModernStepTest_target.collide.type = SITH_COLLIDE_SPHERE;
        sithModernStepTest_target.collide.size = 0.05f;
        sithModernStepTest_target.collide.movesize = 0.05f;
        sithModernStepTest_sector.pFirstThingInSector = &sithModernStepTest_target;
    }
    else
    {
        sithModernStepTest_sector.pFirstThingInSector = NULL;
    }
}

void sithModernStepTest_FaceYaw(float yawDeg)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    float sinYaw, cosYaw;
    stdMath_SinCos(yawDeg, &sinYaw, &cosYaw);
    pPlayer->orient.lvec = (rdVector3){ -sinYaw, cosYaw, 0.0f };
    pPlayer->orient.rvec = (rdVector3){ cosYaw, sinYaw, 0.0f };
    pPlayer->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    pPlayer->orient.dvec = (rdVector3){ 0.0f, 0.0f, 0.0f };
}

void sithModernStepTest_SetSlope(float angleDeg, float dirX, float dirY)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    float length = sqrtf(dirX * dirX + dirY * dirY);
    if ( length <= 0.0001f )
    {
        sithModernStepTest_slopeTan = 0.0f;
        sithModernStepTest_slopeGx  = 0.0f;
        sithModernStepTest_slopeGy  = 0.0f;
    }
    else
    {
        sithModernStepTest_slopeGx = dirX / length;
        sithModernStepTest_slopeGy = dirY / length;
        float sinSlope, cosSlope;
        stdMath_SinCos(angleDeg, &sinSlope, &cosSlope);
        sithModernStepTest_slopeTan = cosSlope > 0.0001f ? sinSlope / cosSlope : 0.0f;
    }

    for ( int i = 0; i < 4; ++i )
    {
        float x = sithModernStepTest_aVertices[i].x;
        float y = sithModernStepTest_aVertices[i].y;
        sithModernStepTest_aVertices[i].z = sithModernStepTest_slopeTan
            * (sithModernStepTest_slopeGx * x + sithModernStepTest_slopeGy * y);
    }

    float sinSlope, cosSlope;
    stdMath_SinCos(angleDeg, &sinSlope, &cosSlope);
    sithModernStepTest_aSurfaces[0].face.normal = (rdVector3){
        -sinSlope * sithModernStepTest_slopeGx,
        -sinSlope * sithModernStepTest_slopeGy,
        cosSlope };

    pPlayer->pos.z = 0.09f + sithModernStepTest_slopeTan
        * (sithModernStepTest_slopeGx * pPlayer->pos.x + sithModernStepTest_slopeGy * pPlayer->pos.y);
}

void sithModernStepTest_SetStepTime(float seconds)
{
    if ( seconds <= 0.0f )
    {
        return;
    }

    const float fps = 20.0f;
    int numFrames = (int)(seconds * fps + 0.5f);
    if ( numFrames <= 0 )
    {
        numFrames = 1;
    }

    sithModernStepTest_strafeKf.numFrames   = numFrames;
    sithModernStepTest_strafeKf.fps         = fps;
    sithModernStepTest_walkKf.numFrames     = numFrames;
    sithModernStepTest_walkKf.fps           = fps;
    sithModernStepTest_walkBackKf.numFrames = numFrames;
    sithModernStepTest_walkBackKf.fps       = fps;
}

void sithModernStepTest_MoveOnSlope(float dirX, float dirY, float dist3D)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    float length = sqrtf(dirX * dirX + dirY * dirY);
    if ( length <= 0.0001f )
    {
        return;
    }

    dirX /= length;
    dirY /= length;
    float gradDot = dirX * sithModernStepTest_slopeGx + dirY * sithModernStepTest_slopeGy;
    float denom = sqrtf(1.0f + sithModernStepTest_slopeTan * sithModernStepTest_slopeTan * gradDot * gradDot);
    float horiz = dist3D / denom;
    pPlayer->pos.x += dirX * horiz;
    pPlayer->pos.y += dirY * horiz;
    pPlayer->pos.z += sithModernStepTest_slopeTan * gradDot * horiz;
}

void sithModernStepTest_AdvanceTimedStep(float secDeltaTime)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    if ( !sithPlayerActions_IsTimedStepActive() )
    {
        return;
    }

    sithPlayerActions_UpdateTimedStep(pPlayer, secDeltaTime);
    if ( !sithPlayerActions_IsTimedStepActive() )
    {
        return;
    }

    rdVector3 moveNorm = pPlayer->moveInfo.physics.velocity;
    float moveDist = rdVector_Len3(&moveNorm) * secDeltaTime;
    if ( moveDist > 0.0f )
    {
        rdVector_Normalize3Acc(&moveNorm);
        if ( sithModernStepTest_slopeTan != 0.0f )
        {
            sithModernStepTest_MoveOnSlope(moveNorm.x, moveNorm.y, moveDist);
        }
        else
        {
            sithCollision_MoveThing(pPlayer, &moveNorm, moveDist, 0);
        }
    }
}

void sithModernStepTest_Frame(float secDeltaTime)
{
    SithThing* pPlayer = sithModernKeyboardTest_GetPlayer();
    sithModernControls_Update(pPlayer, secDeltaTime);
    sithModernStepTest_AdvanceTimedStep(secDeltaTime);
}
