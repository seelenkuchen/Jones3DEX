// Added: the timed step behind the Modern quick-step and locked backpedal (ADR-0029), moved through a
// small world with a floor edge.
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithModernControls.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdKeys.h>

#include <rdroid/Math/rdVector.h>

#include "sithModernControlsTestSupport.h"

TEST_GROUP(sithModernTimedStep);

// Added: a small flat sector for the timed-step travel and ledge cases. The player sits at the
// origin, and the floor's +Y edge can be moved to model a ledge.
#define SITHMODERNCONTROLS_TEST_STEP_EDGE 0.06f

static SithWorld sithModernTimedStepTest_stepWorld;
static SithThing sithModernTimedStepTest_stepThings[1];
static SithSector sithModernTimedStepTest_stepSector;
static SithSurface sithModernTimedStepTest_stepFloor;
static rdVector3 sithModernTimedStepTest_stepVertices[4];
static int sithModernTimedStepTest_stepFaceVerts[4] = { 0, 1, 2, 3 };
static rdPuppet sithModernTimedStepTest_stepPuppet;
static rdThing sithModernTimedStepTest_stepRdThing;
static rdModel3 sithModernTimedStepTest_stepModel;
static SithPlayer sithModernTimedStepTest_stepPlayer;
static SithPuppetState sithModernTimedStepTest_stepPuppetState;
static SithPuppetClass sithModernTimedStepTest_stepPuppetClass;
static rdKeyframe sithModernTimedStepTest_stepStrafeKf;
static rdKeyframe sithModernTimedStepTest_stepWalkKf;
static rdKeyframe sithModernTimedStepTest_stepWalkBackKf;
static rdKeyframe sithModernTimedStepTest_stepStandKf;
static rdKeyframe sithModernTimedStepTest_stepHopBackKf;
static bool sithModernTimedStepTest_bStepWorldInit;

static void sithModernTimedStepTest_CleanupStepWorld(void)
{
    if ( !sithModernTimedStepTest_bStepWorldInit )
    {
        return;
    }

    SithThing* pThing = &sithModernTimedStepTest_stepThings[0];
    if ( pThing->pPuppetState && pThing->renderData.pPuppet )
    {
        sithPuppet_RemoveAllTracks(pThing);
    }

    sithPlayerActions_CancelTimedStep();
    sithPlayer_g_pLocalPlayerThing = NULL;
    sithWorld_g_pCurrentWorld      = NULL;
    sithModernTimedStepTest_bStepWorldInit = false;
}

static SithThing* sithModernTimedStepTest_InitStepWorld(float floorEdgeY)
{
    if ( !sithModernTimedStepTest_bStepWorldInit )
    {
        sithCollision_Startup();
    }

    memset(&sithModernTimedStepTest_stepWorld, 0, sizeof(sithModernTimedStepTest_stepWorld));
    memset(&sithModernTimedStepTest_stepThings, 0, sizeof(sithModernTimedStepTest_stepThings));
    memset(&sithModernTimedStepTest_stepSector, 0, sizeof(sithModernTimedStepTest_stepSector));
    memset(&sithModernTimedStepTest_stepFloor, 0, sizeof(sithModernTimedStepTest_stepFloor));
    memset(&sithModernTimedStepTest_stepPuppet, 0, sizeof(sithModernTimedStepTest_stepPuppet));
    memset(&sithModernTimedStepTest_stepRdThing, 0, sizeof(sithModernTimedStepTest_stepRdThing));
    memset(&sithModernTimedStepTest_stepModel, 0, sizeof(sithModernTimedStepTest_stepModel));
    memset(&sithModernTimedStepTest_stepPlayer, 0, sizeof(sithModernTimedStepTest_stepPlayer));
    memset(&sithModernTimedStepTest_stepPuppetState, 0, sizeof(sithModernTimedStepTest_stepPuppetState));
    memset(&sithModernTimedStepTest_stepPuppetClass, 0, sizeof(sithModernTimedStepTest_stepPuppetClass));
    memset(&sithModernTimedStepTest_stepStrafeKf, 0, sizeof(sithModernTimedStepTest_stepStrafeKf));
    memset(&sithModernTimedStepTest_stepWalkKf, 0, sizeof(sithModernTimedStepTest_stepWalkKf));
    memset(&sithModernTimedStepTest_stepWalkBackKf, 0, sizeof(sithModernTimedStepTest_stepWalkBackKf));
    memset(&sithModernTimedStepTest_stepStandKf, 0, sizeof(sithModernTimedStepTest_stepStandKf));
    memset(&sithModernTimedStepTest_stepHopBackKf, 0, sizeof(sithModernTimedStepTest_stepHopBackKf));

    sithModernTimedStepTest_stepVertices[0] = (rdVector3){ -1.0f, -1.0f, 0.0f };
    sithModernTimedStepTest_stepVertices[1] = (rdVector3){ 1.0f, -1.0f, 0.0f };
    sithModernTimedStepTest_stepVertices[2] = (rdVector3){ 1.0f, floorEdgeY, 0.0f };
    sithModernTimedStepTest_stepVertices[3] = (rdVector3){ -1.0f, floorEdgeY, 0.0f };

    sithModernTimedStepTest_stepFloor.pSector       = &sithModernTimedStepTest_stepSector;
    sithModernTimedStepTest_stepFloor.flags         = SITH_SURFACE_ISFLOOR | SITH_SURFACE_COLLISION;
    sithModernTimedStepTest_stepFloor.face.numVertices = 4;
    sithModernTimedStepTest_stepFloor.face.aVertices   = sithModernTimedStepTest_stepFaceVerts;
    sithModernTimedStepTest_stepFloor.face.normal      = (rdVector3){ 0.0f, 0.0f, 1.0f };

    // Added: no collide box, so the surface search always checks the floor face (a collide box
    // makes the search skip surfaces for points inside it).
    sithModernTimedStepTest_stepSector.flags         = 0;
    sithModernTimedStepTest_stepSector.collideBox.v0 = (rdVector3){ -10.0f, -10.0f, -1.0f };
    sithModernTimedStepTest_stepSector.collideBox.v1 = (rdVector3){ 10.0f, 10.0f, 1.0f };
    sithModernTimedStepTest_stepSector.numSurfaces   = 1;
    sithModernTimedStepTest_stepSector.pFirstSurface = &sithModernTimedStepTest_stepFloor;
    sithModernTimedStepTest_stepSector.radius        = 10.0f;

    sithModernTimedStepTest_stepWorld.numVertices = 4;
    sithModernTimedStepTest_stepWorld.aVertices   = sithModernTimedStepTest_stepVertices;
    sithModernTimedStepTest_stepWorld.numSectors  = 1;
    sithModernTimedStepTest_stepWorld.aSectors    = &sithModernTimedStepTest_stepSector;
    sithModernTimedStepTest_stepWorld.numSurfaces = 1;
    sithModernTimedStepTest_stepWorld.aSurfaces   = &sithModernTimedStepTest_stepFloor;
    sithModernTimedStepTest_stepWorld.numThings   = 1;
    sithModernTimedStepTest_stepWorld.aThings     = sithModernTimedStepTest_stepThings;
    sithModernTimedStepTest_stepWorld.gravity     = 0.5f;

    SithThing* pThing = &sithModernTimedStepTest_stepThings[0];
    pThing->type         = SITH_THING_PLAYER;
    pThing->moveType     = SITH_MT_PHYSICS;
    pThing->moveStatus   = SITHPLAYERMOVE_STILL;
    pThing->idx          = 0;
    pThing->pInSector    = &sithModernTimedStepTest_stepSector;
    pThing->pos          = (rdVector3){ 0.0f, 0.0f, 0.09f };
    pThing->collide.movesize = 0.04f;
    pThing->moveInfo.physics.height = 0.09f;
    pThing->moveInfo.physics.flags  = SITH_PF_USETHRUST | SITH_PF_ALIGNUP;
    pThing->moveInfo.physics.surfDrag = 2.0f;
    pThing->thingInfo.actorInfo.maxThrust = 1.0f;
    sithModernTimedStepTest_stepPlayer.curWeaponID = SITHWEAPON_NO_WEAPON;
    pThing->thingInfo.actorInfo.pPlayer = &sithModernTimedStepTest_stepPlayer;
    pThing->orient.lvec = (rdVector3){ 0.0f, 1.0f, 0.0f };
    pThing->orient.rvec = (rdVector3){ 1.0f, 0.0f, 0.0f };
    pThing->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    pThing->attach.flags = SITH_ATTACH_SURFACE;
    pThing->attach.pFace = &sithModernTimedStepTest_stepFloor.face;
    pThing->attach.attachedToStructure.pSurfaceAttached = &sithModernTimedStepTest_stepFloor;

    // Added: 10 frames at 25 fps is a 0.4 s sidestep in this fixture.
    sithModernTimedStepTest_stepStrafeKf.numFrames = 10;
    sithModernTimedStepTest_stepStrafeKf.fps       = 25.0f;
    sithModernTimedStepTest_stepWalkKf.numFrames   = 20;
    sithModernTimedStepTest_stepWalkKf.fps         = 25.0f;
    sithModernTimedStepTest_stepWalkKf.flags       = RDKEYFRAME_PUPPET_CONTROLLED | RDKEYFRAME_DISABLE_FADEIN;
    sithModernTimedStepTest_stepWalkBackKf.numFrames = 20;
    sithModernTimedStepTest_stepWalkBackKf.fps       = 25.0f;
    sithModernTimedStepTest_stepWalkBackKf.flags     = RDKEYFRAME_PUPPET_CONTROLLED | RDKEYFRAME_DISABLE_FADEIN;
    sithModernTimedStepTest_stepStandKf.numFrames  = 20;
    sithModernTimedStepTest_stepStandKf.fps        = 25.0f;
    sithModernTimedStepTest_stepHopBackKf.numFrames = 20;
    sithModernTimedStepTest_stepHopBackKf.fps       = 25.0f;

    sithModernTimedStepTest_stepPuppetClass.aModes[0][SITHPUPPETSUBMODE_STRAFELEFT].pKeyframe = &sithModernTimedStepTest_stepStrafeKf;
    sithModernTimedStepTest_stepPuppetClass.aModes[0][SITHPUPPETSUBMODE_WALK].pKeyframe        = &sithModernTimedStepTest_stepWalkKf;
    sithModernTimedStepTest_stepPuppetClass.aModes[0][SITHPUPPETSUBMODE_WALK].flags            = sithModernTimedStepTest_stepWalkKf.flags;
    sithModernTimedStepTest_stepPuppetClass.aModes[0][SITHPUPPETSUBMODE_WALKBACK].pKeyframe    = &sithModernTimedStepTest_stepWalkBackKf;
    sithModernTimedStepTest_stepPuppetClass.aModes[0][SITHPUPPETSUBMODE_WALKBACK].flags        = sithModernTimedStepTest_stepWalkBackKf.flags;
    sithModernTimedStepTest_stepPuppetClass.aModes[0][SITHPUPPETSUBMODE_STAND].pKeyframe       = &sithModernTimedStepTest_stepStandKf;
    sithModernTimedStepTest_stepPuppetClass.aModes[0][SITHPUPPETSUBMODE_HOPBACK].pKeyframe     = &sithModernTimedStepTest_stepHopBackKf;

    sithModernTimedStepTest_stepRdThing.data.pModel3 = &sithModernTimedStepTest_stepModel;
    sithModernTimedStepTest_stepRdThing.pThing       = pThing;
    sithModernTimedStepTest_stepPuppet.pThing        = &sithModernTimedStepTest_stepRdThing;

    pThing->pPuppetClass     = &sithModernTimedStepTest_stepPuppetClass;
    pThing->pPuppetState     = &sithModernTimedStepTest_stepPuppetState;
    pThing->renderData.pPuppet = &sithModernTimedStepTest_stepPuppet;

    sithWorld_g_pCurrentWorld      = &sithModernTimedStepTest_stepWorld;
    sithPlayer_g_pLocalPlayerThing = pThing;
    sithControl_SetModernControlStyle(true);
    sithModernControls_ResetLock();
    sithPlayerActions_CancelTimedStep();
    sithModernTimedStepTest_bStepWorldInit = true;

    return pThing;
}

// Added: drive the step and move the thing exactly as the physics step would after it. The
// collision move keeps the walking ledge checks and any world collision.
static int sithModernTimedStepTest_AdvanceStep(SithThing* pThing, float secDeltaTime, int maxFrames)
{
    int frames = 0;
    while ( sithPlayerActions_IsTimedStepActive() && frames < maxFrames )
    {
        sithPlayerActions_UpdateTimedStep(pThing, secDeltaTime);
        if ( !sithPlayerActions_IsTimedStepActive() )
        {
            break;
        }

        rdVector3 moveNorm = pThing->moveInfo.physics.velocity;
        float moveDist     = rdVector_Len3(&moveNorm) * secDeltaTime;
        if ( moveDist > 0.0f )
        {
            rdVector_Normalize3Acc(&moveNorm);
            sithCollision_MoveThing(pThing, &moveNorm, moveDist, 0);
        }

        ++frames;
    }

    return frames;
}

TEST_SETUP(sithModernTimedStep)
{
    sithModernControlsTest_Startup();
}

TEST_TEAR_DOWN(sithModernTimedStep)
{
    sithModernTimedStepTest_CleanupStepWorld();
    sithModernControlsTest_Shutdown();
}

TEST(sithModernTimedStep, QuickStepBackStartsTheTimedStep)
{
    SithThing thing;
    memset(&thing, 0, sizeof(thing));
    SithSurface surface;
    memset(&surface, 0, sizeof(surface));
    thing.type         = SITH_THING_PLAYER;
    thing.moveType     = SITH_MT_PHYSICS;
    thing.moveStatus   = SITHPLAYERMOVE_STILL;
    thing.attach.flags = SITH_ATTACH_SURFACE;
    thing.attach.attachedToStructure.pSurfaceAttached = &surface;
    thing.orient.lvec  = (rdVector3){ { 0.0f }, { 1.0f }, { 0.0f } };

    sithPlayerActions_StartTimedStep(&thing, /*bBackward=*/true);

    // The step uses the walking state, stays on the ground and never becomes the back hop.
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, thing.moveStatus);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITH_ATTACH_SURFACE, thing.attach.flags);
    TEST_ASSERT_TRUE(rdVector_IsZero3(&thing.moveInfo.physics.velocity));

    sithPlayerActions_StopTimedStep(&thing);

    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, thing.moveStatus);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
}

#ifdef J3D_QOL_IMPROVEMENTS
TEST(sithModernTimedStep, TimedStepTimeAndSpeedComeFromTheStrafeAnimation)
{
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(10.0f);

    // The fixture's StrafeLeft animation is 10 frames at 25 fps.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.4f, sithPlayerActions_GetSidestepTime(pThing));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.25f, sithPlayerActions_GetTimedStepSpeed(pThing));

    // Under the lock the animation, and therefore the step, runs at twice the rate.
    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(pThing, 0.01f);
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f, sithPlayerActions_GetTimedStepSpeed(pThing));

    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(pThing, 0.01f);
    sithModernTimedStepTest_CleanupStepWorld();
}

TEST(sithModernTimedStep, TimedStepForwardTravelsTheSidestepDistanceInSeveralFrames)
{
    const float secDeltaTime = 1.0f / 30.0f;
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(10.0f);

    sithPlayerActions_StartTimedStep(pThing, /*bBackward=*/false);

    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pThing->moveStatus);
    TEST_ASSERT_TRUE(sithPuppet_IsModeOnTrack(pThing, SITHPUPPETSUBMODE_WALK));

    int frames = sithModernTimedStepTest_AdvanceStep(pThing, secDeltaTime, 200);

    TEST_ASSERT_GREATER_THAN_INT(1, frames);
    TEST_ASSERT_FLOAT_WITHIN(secDeltaTime, 0.4f, (float)frames * secDeltaTime);
    TEST_ASSERT_FLOAT_WITHIN(0.005f, 0.1f, pThing->pos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pThing->pos.x);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pThing->moveStatus);
    TEST_ASSERT_FALSE(sithPuppet_IsModeOnTrack(pThing, SITHPUPPETSUBMODE_WALK));

    sithModernTimedStepTest_CleanupStepWorld();
}

TEST(sithModernTimedStep, TimedStepBackTravelsTheSidestepDistanceInSeveralFrames)
{
    const float secDeltaTime = 1.0f / 30.0f;
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(10.0f);

    sithPlayerActions_StartTimedStep(pThing, /*bBackward=*/true);

    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_TRUE(sithPuppet_IsModeOnTrack(pThing, SITHPUPPETSUBMODE_WALKBACK));
    TEST_ASSERT_FALSE(sithPuppet_IsModeOnTrack(pThing, SITHPUPPETSUBMODE_HOPBACK));

    int frames = sithModernTimedStepTest_AdvanceStep(pThing, secDeltaTime, 200);

    TEST_ASSERT_GREATER_THAN_INT(1, frames);
    TEST_ASSERT_FLOAT_WITHIN(secDeltaTime, 0.4f, (float)frames * secDeltaTime);
    TEST_ASSERT_FLOAT_WITHIN(0.005f, -0.1f, pThing->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pThing->moveStatus);

    sithModernTimedStepTest_CleanupStepWorld();
}

TEST(sithModernTimedStep, TimedStepStopsAtALedge)
{
    const float secDeltaTime = 1.0f / 30.0f;
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(SITHMODERNCONTROLS_TEST_STEP_EDGE);

    sithPlayerActions_StartTimedStep(pThing, /*bBackward=*/false);
    sithModernTimedStepTest_AdvanceStep(pThing, secDeltaTime, 200);

    // The walking ledge check stops Indy before the floor ends, so he never takes the full step.
    TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, pThing->pos.y);
    TEST_ASSERT_LESS_THAN_FLOAT(SITHMODERNCONTROLS_TEST_STEP_EDGE, pThing->pos.y);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pThing->moveStatus);

    sithModernTimedStepTest_CleanupStepWorld();
}

TEST(sithModernTimedStep, TimedStepBlocksOtherMoves)
{
    const float secDeltaTime = 1.0f / 30.0f;
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(10.0f);

    sithPlayerActions_StartTimedStep(pThing, /*bBackward=*/false);
    sithModernTimedStepTest_AdvanceStep(pThing, secDeltaTime, 2);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());

    // A step key during the step must not start another move; the step's state is untouched.
    sithModernControlsTest_ReadKey(STDKEY_Q, 1);
    sithModernControls_Update(pThing, secDeltaTime);
    TEST_ASSERT_TRUE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_WALKING, pThing->moveStatus);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));

    sithModernControlsTest_ReadKey(STDKEY_Q, 0);
    sithPlayerActions_StopTimedStep(pThing);
    sithModernTimedStepTest_CleanupStepWorld();
}

// A save calls StopTimedStep(NULL) before writing things: it must end any running step and give
// the controls back, or the saved player would load with its controls disabled.
TEST(sithModernTimedStep, StopTimedStepWithoutThingEndsTheRunningStep)
{
    const float secDeltaTime = 1.0f / 30.0f;
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(10.0f);

    sithPlayerActions_StartBackpedal(pThing);
    sithModernTimedStepTest_AdvanceStep(pThing, secDeltaTime, 2);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(1, pThing->thingInfo.actorInfo.bControlsDisabled);

    sithPlayerActions_StopTimedStep(NULL);

    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(0, pThing->thingInfo.actorInfo.bControlsDisabled);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pThing->moveStatus);

    sithModernTimedStepTest_CleanupStepWorld();
}

TEST(sithModernTimedStep, LockedBackpedalUsesTheLockedSidestepSpeed)
{
    const float secDeltaTime = 1.0f / 30.0f;
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(10.0f);

    // Hold the lock, then start the continuous backpedal the locked stick would start.
    sithModernControlsTest_ReadKey(STDKEY_F, 1);
    sithModernControls_Update(pThing, 0.01f);
    TEST_ASSERT_TRUE(sithModernControls_IsLockActive());

    sithPlayerActions_StartBackpedal(pThing);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_TRUE(sithPuppet_IsModeOnTrack(pThing, SITHPUPPETSUBMODE_WALKBACK));
    TEST_ASSERT_FALSE(sithPuppet_IsModeOnTrack(pThing, SITHPUPPETSUBMODE_HOPBACK));

    float expectedSpeed = sithPlayerActions_GetTimedStepSpeed(pThing);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f, expectedSpeed);

    const int numFrames = 10;
    int frames = sithModernTimedStepTest_AdvanceStep(pThing, secDeltaTime, numFrames);
    TEST_ASSERT_EQUAL_INT(numFrames, frames);

    float measuredSpeed = fabsf(pThing->pos.y) / ((float)numFrames * secDeltaTime);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, expectedSpeed, measuredSpeed);
    TEST_ASSERT_TRUE(sithPlayerActions_IsBackpedalActive());

    // Releasing the lock ends the continuous walk at once.
    sithModernControlsTest_ReadKey(STDKEY_F, 0);
    sithModernControls_Update(pThing, secDeltaTime);
    TEST_ASSERT_FALSE(sithPlayerActions_IsBackpedalActive());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_STILL, pThing->moveStatus);
    TEST_ASSERT_FALSE(sithPuppet_IsModeOnTrack(pThing, SITHPUPPETSUBMODE_WALKBACK));

    sithModernTimedStepTest_CleanupStepWorld();
}

TEST(sithModernTimedStep, QuickStepLeftAndRightStayOriginalSidesteps)
{
    SithThing* pThing = sithModernTimedStepTest_InitStepWorld(10.0f);

    sithModernControlsTest_ReadKey(STDKEY_LMENU, 1);
    sithModernControlsTest_ReadKey(STDKEY_LEFT, 1);
    sithModernControls_Update(pThing, 0.01f);

    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));

    // The original sidestep is a force move; end it before checking the other side.
    pThing->thingInfo.actorInfo.bForceMovePlay = 0;
    sithPuppet_RemoveAllTracks(pThing);
    pThing->moveStatus = SITHPLAYERMOVE_STILL;

    sithModernControlsTest_ReadKey(STDKEY_LEFT, 0);
    sithModernControls_Update(pThing, 0.01f); // re-arm the press edge

    sithModernControlsTest_ReadKey(STDKEY_RIGHT, 1);
    sithModernControls_Update(pThing, 0.01f);
    TEST_ASSERT_FALSE(sithPlayerActions_IsTimedStepActive());
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_STPRIGHT, NULL));

    sithModernControlsTest_ReadKey(STDKEY_RIGHT, 0);
    sithModernControlsTest_ReadKey(STDKEY_LMENU, 0);
    sithModernControls_Update(pThing, 0.01f);
    sithModernTimedStepTest_CleanupStepWorld();
}
#endif

TEST_GROUP_RUNNER(sithModernTimedStep)
{
    RUN_TEST_CASE(sithModernTimedStep, QuickStepBackStartsTheTimedStep);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithModernTimedStep, TimedStepTimeAndSpeedComeFromTheStrafeAnimation);
    RUN_TEST_CASE(sithModernTimedStep, TimedStepForwardTravelsTheSidestepDistanceInSeveralFrames);
    RUN_TEST_CASE(sithModernTimedStep, TimedStepBackTravelsTheSidestepDistanceInSeveralFrames);
    RUN_TEST_CASE(sithModernTimedStep, TimedStepStopsAtALedge);
    RUN_TEST_CASE(sithModernTimedStep, TimedStepBlocksOtherMoves);
    RUN_TEST_CASE(sithModernTimedStep, StopTimedStepWithoutThingEndsTheRunningStep);
    RUN_TEST_CASE(sithModernTimedStep, LockedBackpedalUsesTheLockedSidestepSpeed);
    RUN_TEST_CASE(sithModernTimedStep, QuickStepLeftAndRightStayOriginalSidesteps);
#endif
}
