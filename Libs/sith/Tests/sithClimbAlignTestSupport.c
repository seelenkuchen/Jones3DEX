#include "sithClimbAlignTestSupport.h"

#include <sith/Gameplay/sithClimbAlign.h>

static rdVector3 sithClimbAlignTestSupport_climbRight;

static void sithClimbAlignTestSupport_SetPlayerLook(const rdVector3* pLook)
{
    PLAYER->orient.lvec = *pLook;
    rdVector_Cross3(&PLAYER->orient.rvec, &PLAYER->orient.lvec, &rdroid_g_zVector3);
    rdVector_Normalize3Acc(&PLAYER->orient.rvec);
    rdVector_Cross3(&PLAYER->orient.uvec, &PLAYER->orient.rvec, &PLAYER->orient.lvec);
    PLAYER->orient.dvec = rdroid_g_zeroVector3;
}

static void sithClimbAlignTestSupport_SetPlayer(const SithMoveAssistClimbGeometry* pGeometry,
    float angleDeg, float wallDistance)
{
    sithClimbAlignTestSupport_climbRight = pGeometry->right;

    float sinAngle, cosAngle;
    stdMath_SinCos(angleDeg, &sinAngle, &cosAngle);
    rdVector3 facing = pGeometry->squareDir;
    rdVector_Scale3Acc(&facing, cosAngle);
    rdVector_MultAcc3(&facing, &pGeometry->right, sinAngle);
    rdVector_Normalize3Acc(&facing);
    sithClimbAlignTestSupport_SetPlayerLook(&facing);

    PLAYER->pos = pGeometry->wallPoint;
    rdVector_MultAcc3(&PLAYER->pos, &pGeometry->normal, wallDistance);

    PLAYER->collide.type     = SITH_COLLIDE_SPHERE;
    PLAYER->collide.size     = 0.04f;
    PLAYER->collide.movesize = 0.04f;
    PLAYER->moveStatus       = SITHPLAYERMOVE_STILL;
    PLAYER->attach.flags     = 0;
    PLAYER->moveInfo.physics.height = 0.090000004f;
    PLAYER->moveInfo.physics.velocity = rdroid_g_zeroVector3;
    PLAYER->moveInfo.physics.angularVelocity = rdroid_g_zeroVector3;
    PLAYER->moveInfo.physics.thrust = rdroid_g_zeroVector3;
    PLAYER->moveInfo.physics.flags = 0;
    PLAYER->thingInfo.actorInfo.bForceMovePlay = 0;
    PLAYER->thingInfo.actorInfo.bControlsDisabled = 0;
}

SithMoveAssistClimbGeometry sithMoveAssistTest_PrepareClimb(SithMoveAssistClimbScene scene,
    float angleDeg, float wallDistance, float xMin, float xMax, float modelYawDeg)
{
    SithMoveAssistClimbGeometry geometry;
    STD_ZEROMEM(&geometry, sizeof(geometry));

    sithMoveAssistTest_ResetScene();
    sithClimbAlign_Reset();

    const float zTop = scene == CLIMBSCENE_2M_LEDGE ? 0.15f : 0.07f;
    if ( scene == CLIMBSCENE_1M_WORLD || scene == CLIMBSCENE_2M_LEDGE )
    {
        SithSurfaceFlag flags = SITH_SURFACE_COLLISION;
        if ( scene == CLIMBSCENE_2M_LEDGE )
        {
            flags = (SithSurfaceFlag)(flags | SITH_SURFACE_LEDGE);
        }
        sithMoveAssistTest_AddWall(0.08f, xMin, xMax, -0.5f, zTop, flags);
        geometry.wallPoint = (rdVector3){ 0.0f, 0.08f, 0.0f };
        geometry.normal    = (rdVector3){ 0.0f, -1.0f, 0.0f };
        geometry.squareDir = (rdVector3){ 0.0f, 1.0f, 0.0f };
        geometry.right     = (rdVector3){ 1.0f, 0.0f, 0.0f };
    }
    else if ( scene == CLIMBSCENE_1M_MODEL )
    {
        const rdVector3 thingPos = { 0.0f, 0.0f, 0.0f };
        sithMoveAssistTest_SetUpModelLedge(&thingPos, 0.08f, xMin, xMax, -0.5f, zTop);
        LEDGE->flags = SITH_TF_STANDON | SITH_TF_MOUNTABLE;

        rdVector3 pyr = { 0.0f, modelYawDeg, 0.0f };
        rdMatrix_BuildRotate34(&LEDGE->orient, &pyr);

        const rdVector3 localWall   = { 0.0f, 0.08f, 0.0f };
        const rdVector3 localNormal = { 0.0f, -1.0f, 0.0f };
        rdMatrix_TransformPoint34(&geometry.wallPoint, &localWall, &LEDGE->orient);
        rdMatrix_TransformVector34(&geometry.normal, &localNormal, &LEDGE->orient);
        rdVector_Normalize3Acc(&geometry.normal);
        geometry.squareDir = RDVECTOR_NEG3(geometry.normal);
        rdVector_Cross3(&geometry.right, &geometry.squareDir, &rdroid_g_zVector3);
        rdVector_Normalize3Acc(&geometry.right);
    }
    else
    {
        geometry.wallPoint = (rdVector3){ 0.0f, 0.08f, 0.0f };
        geometry.normal    = (rdVector3){ 0.0f, -1.0f, 0.0f };
        geometry.squareDir = (rdVector3){ 0.0f, 1.0f, 0.0f };
        geometry.right     = (rdVector3){ 1.0f, 0.0f, 0.0f };

        LEDGE->type = SITH_THING_COG;
        LEDGE->pos  = geometry.wallPoint;
        LEDGE->pos.z = scene == CLIMBSCENE_2M_CRATE_NOFACE ? 0.06f : 0.008f;
        LEDGE->flags = scene == CLIMBSCENE_2M_CRATE_NOFACE
            ? SITH_TF_CLIMBCRATE : SITH_TF_UNKNOWN_1000;
        LEDGE->collide.type     = SITH_COLLIDE_SPHERE;
        LEDGE->collide.size     = 0.01f;
        LEDGE->collide.movesize = 0.01f;
        LEDGE->pInSector        = &sithMoveAssistTest_sector;
        LEDGE->pNextThingInSector = NULL;
        sithMoveAssistTest_sector.pFirstThingInSector = LEDGE;
    }

    sithMoveAssistTest_FinalizeScene();
    sithClimbAlignTestSupport_SetPlayer(&geometry, angleDeg, wallDistance);
    return geometry;
}

SithMoveAssistClimbGeometry sithMoveAssistTest_PrepareClimbWalls(float angleDeg,
    float wallDistance, float y1, float xMin1, float xMax1, float y2, float xMin2,
    float xMax2)
{
    SithMoveAssistClimbGeometry geometry;
    STD_ZEROMEM(&geometry, sizeof(geometry));

    sithMoveAssistTest_ResetScene();
    sithClimbAlign_Reset();

    sithMoveAssistTest_AddWall(y1, xMin1, xMax1, -0.5f, 0.07f, SITH_SURFACE_COLLISION);
    sithMoveAssistTest_AddWall(y2, xMin2, xMax2, -0.5f, 0.07f, SITH_SURFACE_COLLISION);
    geometry.wallPoint = (rdVector3){ 0.0f, y1, 0.0f };
    geometry.normal    = (rdVector3){ 0.0f, -1.0f, 0.0f };
    geometry.squareDir = (rdVector3){ 0.0f, 1.0f, 0.0f };
    geometry.right     = (rdVector3){ 1.0f, 0.0f, 0.0f };

    sithMoveAssistTest_FinalizeScene();
    sithClimbAlignTestSupport_SetPlayer(&geometry, angleDeg, wallDistance);
    return geometry;
}

void sithMoveAssistTest_AddClimbBlocker(float alongRight, float size)
{
    rdVector3 pos = PLAYER->pos;
    rdVector_MultAcc3(&pos, &sithClimbAlignTestSupport_climbRight, alongRight);

    BLOCKER->type = SITH_THING_COG;
    BLOCKER->pos  = pos;
    BLOCKER->flags = (SithThingFlag)0;
    BLOCKER->collide.type     = SITH_COLLIDE_SPHERE;
    BLOCKER->collide.size     = size;
    BLOCKER->collide.movesize = size;
    BLOCKER->pInSector        = &sithMoveAssistTest_sector;
    BLOCKER->pNextThingInSector = sithMoveAssistTest_sector.pFirstThingInSector;
    sithMoveAssistTest_sector.pFirstThingInSector = BLOCKER;
}

int sithMoveAssistTest_QueryJumpClimb(void)
{
    SithPlayerInteraction interaction;
    if ( !sithPlayerControls_QueryInteraction(PLAYER, &interaction) )
    {
        return 0;
    }

    return interaction.kind == SITHPLAYERINTERACTION_CLIMB_UP
        && interaction.control == SITHCONTROL_JUMP;
}

int sithMoveAssistTest_PressJumpClimb(void)
{
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_JUMP, 1, 1.0f);
    sithPlayerControls_ProcessStillMoveForTest(PLAYER, 0.0f, 1.0f, false);
    sithControl_ClearKeyOverrides();
    return PLAYER->thingInfo.actorInfo.bForceMovePlay != 0;
}
