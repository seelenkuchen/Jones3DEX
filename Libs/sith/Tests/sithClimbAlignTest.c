#include "sithClimbAlignTestSupport.h"

#include <sith/Gameplay/sithClimbAlign.h>
#include <std/General/stdMath.h>

TEST_GROUP(sithMoveAssist);

static void sithClimbAlignTest_StartDirect(SithClimbAlignKind kind)
{
    sithClimbAlign_Prepare(PLAYER, kind);
    if ( kind == SITHCLIMBALIGN_KIND_2M )
    {
        sithPlayerActions_ClimbOn2m(PLAYER);
    }
    else
    {
        sithPlayerActions_ClimbOn1m(PLAYER);
    }
    sithClimbAlign_Start(PLAYER, kind);
}

static void sithClimbAlignTest_UpdateSteps(int numSteps, float secDeltaTime)
{
    for ( int i = 0; i < numSteps; ++i )
    {
        sithClimbAlign_Update(PLAYER, secDeltaTime);
    }
}

static float sithClimbAlignTest_Yaw(const rdVector3* pLook)
{
    return STDMATH_TODEGREESF(atan2f(-pLook->x, pLook->y));
}

static float sithClimbAlignTest_AngleDeg(const rdVector3* pA, const rdVector3* pB)
{
    float dot = rdVector_Dot3(pA, pB);
    if ( dot > 1.0f )
    {
        dot = 1.0f;
    }
    else if ( dot < -1.0f )
    {
        dot = -1.0f;
    }
    return acosf(dot) * 57.29577951308232f;
}

static void sithClimbAlignTest_AssertSquare(const SithMoveAssistClimbGeometry* pGeometry)
{
    const float angle = sithClimbAlignTest_AngleDeg(&PLAYER->orient.lvec,
        &pGeometry->squareDir);
    TEST_ASSERT_TRUE(angle <= 0.01f);
}

static void sithClimbAlignTest_AssertStartAt(const rdVector3* pExpected)
{
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, pExpected->x, PLAYER->forceMoveStartPos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, pExpected->y, PLAYER->forceMoveStartPos.y);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, pExpected->z, PLAYER->forceMoveStartPos.z);
}

static void sithClimbAlignTest_AssertUnchanged(const rdMatrix34* pOrient,
    const rdVector3* pStartPos)
{
    TEST_ASSERT_EQUAL_FLOAT(pOrient->lvec.x, PLAYER->orient.lvec.x);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->lvec.y, PLAYER->orient.lvec.y);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->lvec.z, PLAYER->orient.lvec.z);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->rvec.x, PLAYER->orient.rvec.x);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->rvec.y, PLAYER->orient.rvec.y);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->rvec.z, PLAYER->orient.rvec.z);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->uvec.x, PLAYER->orient.uvec.x);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->uvec.y, PLAYER->orient.uvec.y);
    TEST_ASSERT_EQUAL_FLOAT(pOrient->uvec.z, PLAYER->orient.uvec.z);
    TEST_ASSERT_EQUAL_FLOAT(pStartPos->x, PLAYER->forceMoveStartPos.x);
    TEST_ASSERT_EQUAL_FLOAT(pStartPos->y, PLAYER->forceMoveStartPos.y);
    TEST_ASSERT_EQUAL_FLOAT(pStartPos->z, PLAYER->forceMoveStartPos.z);
}

static SithClimbAlignKind sithClimbAlignTest_Kind(SithMoveAssistClimbScene scene)
{
    return scene == CLIMBSCENE_2M_LEDGE
        ? SITHCLIMBALIGN_KIND_2M : SITHCLIMBALIGN_KIND_1M;
}

TEST(sithMoveAssist, ClimbAlignSquaresScenesAtAngles)
{
    if ( !SITHMOVEASSIST_TEST_SUPPORTED )
    {
        sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
        return;
    }

    const SithMoveAssistClimbScene aScenes[] = {
        CLIMBSCENE_1M_WORLD, CLIMBSCENE_1M_MODEL, CLIMBSCENE_2M_LEDGE
    };
    const float aAngles[] = { 0.0f, 20.0f, 35.0f, -35.0f };
    sithMoveAssist_SetEnabled(1);

    for ( size_t sceneNum = 0; sceneNum < STD_ARRAYLEN(aScenes); ++sceneNum )
    {
        const SithMoveAssistClimbScene scene = aScenes[sceneNum];
        for ( size_t angleNum = 0; angleNum < STD_ARRAYLEN(aAngles); ++angleNum )
        {
            const float angle = aAngles[angleNum];
            const SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimb(
                scene, angle, 0.044f, -0.2f, 0.2f, 25.0f);
            sithClimbAlignTest_StartDirect(sithClimbAlignTest_Kind(scene));

            const float startYaw = sithClimbAlignTest_Yaw(&PLAYER->orient.lvec);
            const float targetYaw = sithClimbAlignTest_Yaw(&geometry.squareDir);
            const float expectedDelta = stdMath_NormalizeAngleAcute(targetYaw - startYaw);
            float prevProgress = 0.0f;
            for ( int step = 0; step < 15; ++step )
            {
                sithClimbAlign_Update(PLAYER, 0.01f);
                const float progress = stdMath_NormalizeAngleAcute(
                    sithClimbAlignTest_Yaw(&PLAYER->orient.lvec) - startYaw);
                if ( expectedDelta > 0.001f )
                {
                    TEST_ASSERT_TRUE(progress >= prevProgress - 0.001f);
                    TEST_ASSERT_TRUE(progress <= expectedDelta + 0.001f);
                }
                else if ( expectedDelta < -0.001f )
                {
                    TEST_ASSERT_TRUE(progress <= prevProgress + 0.001f);
                    TEST_ASSERT_TRUE(progress >= expectedDelta - 0.001f);
                }
                prevProgress = progress;
            }

            sithClimbAlignTest_AssertSquare(&geometry);
            rdVector3 expectedStart = geometry.wallPoint;
            rdVector_MultAcc3(&expectedStart, &geometry.normal, 0.044f);
            sithClimbAlignTest_AssertStartAt(&expectedStart);

            // One large step reaches the same exact end without overshooting.
            sithMoveAssistTest_PrepareClimb(scene, angle, 0.044f, -0.2f, 0.2f, 25.0f);
            sithClimbAlignTest_StartDirect(sithClimbAlignTest_Kind(scene));
            sithClimbAlign_Update(PLAYER, 0.5f);
            sithClimbAlignTest_AssertSquare(&geometry);
            sithClimbAlignTest_AssertStartAt(&expectedStart);
        }
    }

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, ClimbAlignFixesFarStartAndKeepsNearStart)
{
    if ( !SITHMOVEASSIST_TEST_SUPPORTED )
    {
        sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
        return;
    }

    const SithMoveAssistClimbScene aScenes[] = {
        CLIMBSCENE_1M_WORLD, CLIMBSCENE_2M_LEDGE
    };
    sithMoveAssist_SetEnabled(1);

    for ( size_t sceneNum = 0; sceneNum < STD_ARRAYLEN(aScenes); ++sceneNum )
    {
        const SithMoveAssistClimbScene scene = aScenes[sceneNum];
        const SithClimbAlignKind kind = sithClimbAlignTest_Kind(scene);
        const float wantedDistance = 0.04f + 0.004f;

        // Far start: 0.057 from the wall closes to movesize + 0.004.
        SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimb(
            scene, 0.0f, 0.057f, -0.2f, 0.2f, 0.0f);
        sithClimbAlignTest_StartDirect(kind);
        float prevDistance = rdVector_Dot3(&PLAYER->forceMoveStartPos,
            &geometry.normal);
        prevDistance -= rdVector_Dot3(&geometry.wallPoint, &geometry.normal);
        for ( int step = 0; step < 15; ++step )
        {
            sithClimbAlign_Update(PLAYER, 0.01f);
            float distance = rdVector_Dot3(&PLAYER->forceMoveStartPos, &geometry.normal)
                - rdVector_Dot3(&geometry.wallPoint, &geometry.normal);
            TEST_ASSERT_TRUE(distance <= prevDistance + 0.00001f);
            TEST_ASSERT_TRUE(distance >= wantedDistance - 0.0002f);
            prevDistance = distance;
        }
        float finalDistance = rdVector_Dot3(&PLAYER->forceMoveStartPos, &geometry.normal)
            - rdVector_Dot3(&geometry.wallPoint, &geometry.normal);
        TEST_ASSERT_FLOAT_WITHIN(0.0002f, wantedDistance, finalDistance);

        // Near start at an angle keeps its distance and only turns square.
        geometry = sithMoveAssistTest_PrepareClimb(scene, 35.0f, 0.042f, -0.2f, 0.2f,
            0.0f);
        const rdVector3 initialPos = PLAYER->pos;
        sithClimbAlignTest_StartDirect(kind);
        sithClimbAlign_Update(PLAYER, 0.5f);
        sithClimbAlignTest_AssertSquare(&geometry);
        TEST_ASSERT_EQUAL_FLOAT(initialPos.x, PLAYER->forceMoveStartPos.x);
        TEST_ASSERT_EQUAL_FLOAT(initialPos.y, PLAYER->forceMoveStartPos.y);
        TEST_ASSERT_EQUAL_FLOAT(initialPos.z, PLAYER->forceMoveStartPos.z);
    }

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, ClimbAlignHandsEdgesNarrowAndBlockedWays)
{
    if ( !SITHMOVEASSIST_TEST_SUPPORTED )
    {
        sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
        return;
    }

    sithMoveAssist_SetEnabled(1);

    // Edge: the left hand has no wall at the centre, so Indy shifts to +0.01.
    SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimb(
        CLIMBSCENE_1M_WORLD, 0.0f, 0.044f, -0.005f, 0.2f, 0.0f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertSquare(&geometry);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.01f, PLAYER->forceMoveStartPos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.08f - 0.044f, PLAYER->forceMoveStartPos.y);

    // Narrow block: no side has both hands, so the middle stays.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 0.0f, 0.044f,
        -0.005f, 0.005f, 0.0f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertSquare(&geometry);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, PLAYER->forceMoveStartPos.x);

    // The side way towards the edge is blocked, so the first good middle stays.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 0.0f, 0.044f,
        -0.005f, 0.2f, 0.0f);
    sithMoveAssistTest_AddClimbBlocker(0.065f, 0.03f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertSquare(&geometry);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, PLAYER->forceMoveStartPos.x);

    // Every candidate rejected means no alignment at all.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 35.0f, 0.044f,
        0.025f, 0.2f, 0.0f);
    sithMoveAssistTest_AddClimbBlocker(0.065f, 0.03f);
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_CanClimbOn1m(PLAYER));
    const rdMatrix34 beforeOrient = PLAYER->orient;
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    const rdMatrix34 startedOrient = PLAYER->orient;
    const rdVector3 startedStart = PLAYER->forceMoveStartPos;
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&startedOrient, &startedStart);
    TEST_ASSERT_EQUAL_FLOAT(beforeOrient.lvec.x, PLAYER->orient.lvec.x);

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, ClimbAlignRefusesNoNormalNullFaceAndBadFacing)
{
    sithMoveAssist_SetEnabled(1);

    // The 2 m crate is climbable but has no face to align to.
    SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimb(
        CLIMBSCENE_2M_CRATE_NOFACE, 35.0f, 0.044f, -0.2f, 0.2f, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_CanClimbOn2m(PLAYER));
    SithPlayerActionsClimbProbe probe;
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_CanClimbOn2mEx(PLAYER, &PLAYER->pos,
        PLAYER->pInSector, &PLAYER->orient.lvec, &probe));
    TEST_ASSERT_EQUAL_INT(0, probe.bHasNormal);
    const rdMatrix34 crateOrient = PLAYER->orient;
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_2M);
    const rdMatrix34 crateStartOrient = PLAYER->orient;
    const rdVector3 crateStartPos = PLAYER->forceMoveStartPos;
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&crateStartOrient, &crateStartPos);
    TEST_ASSERT_TRUE(sithClimbAlignTest_AngleDeg(&PLAYER->orient.lvec,
        &geometry.squareDir) > 30.0f);
    TEST_ASSERT_EQUAL_FLOAT(crateOrient.lvec.x, PLAYER->orient.lvec.x);

    // A 1 m thing with no face stays refused by the original test.
    sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_NULLFACE, 0.0f, 0.044f, -0.2f, 0.2f,
        0.0f);
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_CanClimbOn1m(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_CanClimbOn1mEx(PLAYER, &PLAYER->pos,
        PLAYER->pInSector, &PLAYER->orient.lvec, &probe));
    TEST_ASSERT_EQUAL_FLOAT(-1.0f, probe.distance);

    // Facing 65 degrees off the wall is climbable but past the 0.5 facing dot.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 65.0f, 0.02f,
        -0.2f, 0.2f, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_CanClimbOn1m(PLAYER));
    const rdVector3 facingBefore = PLAYER->orient.lvec;
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    const rdMatrix34 badStartOrient = PLAYER->orient;
    const rdVector3 badStartPos = PLAYER->forceMoveStartPos;
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&badStartOrient, &badStartPos);
    TEST_ASSERT_EQUAL_FLOAT(facingBefore.x, PLAYER->orient.lvec.x);

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, ClimbAlignOffMatchesPlainClimbOn)
{
    const SithMoveAssistClimbScene aScenes[] = {
        CLIMBSCENE_1M_WORLD, CLIMBSCENE_1M_MODEL, CLIMBSCENE_2M_LEDGE
    };
    for ( size_t sceneNum = 0; sceneNum < STD_ARRAYLEN(aScenes); ++sceneNum )
    {
        const SithMoveAssistClimbScene scene = aScenes[sceneNum];
        const SithClimbAlignKind kind = sithClimbAlignTest_Kind(scene);
        const rdVector3 velocity = { 0.1f, -0.2f, 0.3f };

        sithMoveAssist_SetEnabled(0);
        sithMoveAssistTest_PrepareClimb(scene, 35.0f, 0.044f, -0.2f, 0.2f, 25.0f);
        PLAYER->moveInfo.physics.velocity = velocity;
        if ( kind == SITHCLIMBALIGN_KIND_2M )
        {
            sithPlayerActions_ClimbOn2m(PLAYER);
        }
        else
        {
            sithPlayerActions_ClimbOn1m(PLAYER);
        }
        const rdMatrix34 plainOrient = PLAYER->orient;
        const rdVector3 plainPos = PLAYER->pos;
        const rdVector3 plainStart = PLAYER->forceMoveStartPos;
        const rdVector3 plainVelocity = PLAYER->moveInfo.physics.velocity;
        const float plainMovesize = PLAYER->collide.movesize;
        const SithThingMoveStatus plainStatus = PLAYER->moveStatus;

        sithMoveAssistTest_PrepareClimb(scene, 35.0f, 0.044f, -0.2f, 0.2f, 25.0f);
        PLAYER->moveInfo.physics.velocity = velocity;
        sithClimbAlignTest_StartDirect(kind);
        sithClimbAlign_Update(PLAYER, 0.5f);

        TEST_ASSERT_EQUAL_FLOAT(plainOrient.lvec.x, PLAYER->orient.lvec.x);
        TEST_ASSERT_EQUAL_FLOAT(plainOrient.lvec.y, PLAYER->orient.lvec.y);
        TEST_ASSERT_EQUAL_FLOAT(plainOrient.rvec.x, PLAYER->orient.rvec.x);
        TEST_ASSERT_EQUAL_FLOAT(plainOrient.rvec.y, PLAYER->orient.rvec.y);
        TEST_ASSERT_EQUAL_FLOAT(plainOrient.uvec.x, PLAYER->orient.uvec.x);
        TEST_ASSERT_EQUAL_FLOAT(plainOrient.uvec.y, PLAYER->orient.uvec.y);
        TEST_ASSERT_EQUAL_FLOAT(plainPos.x, PLAYER->pos.x);
        TEST_ASSERT_EQUAL_FLOAT(plainPos.y, PLAYER->pos.y);
        TEST_ASSERT_EQUAL_FLOAT(plainStart.x, PLAYER->forceMoveStartPos.x);
        TEST_ASSERT_EQUAL_FLOAT(plainStart.y, PLAYER->forceMoveStartPos.y);
        TEST_ASSERT_EQUAL_FLOAT(plainVelocity.x, PLAYER->moveInfo.physics.velocity.x);
        TEST_ASSERT_EQUAL_FLOAT(plainVelocity.y, PLAYER->moveInfo.physics.velocity.y);
        TEST_ASSERT_EQUAL_FLOAT(plainVelocity.z, PLAYER->moveInfo.physics.velocity.z);
        TEST_ASSERT_EQUAL_FLOAT(plainMovesize, PLAYER->collide.movesize);
        TEST_ASSERT_EQUAL_INT(plainStatus, PLAYER->moveStatus);

        // Without the alignment the 35 degree facing and its sideways drift stay put;
        // this is what the on test above would fail if the alignment were removed.
        SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimb(scene,
            35.0f, 0.044f, -0.2f, 0.2f, 25.0f);
        TEST_ASSERT_TRUE(sithClimbAlignTest_AngleDeg(&PLAYER->orient.lvec,
            &geometry.squareDir) > 30.0f);
    }

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, ClimbAlignStopsOnEndResetOrOtherThing)
{
    sithMoveAssist_SetEnabled(1);

    // Force move ends early.
    SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimb(
        CLIMBSCENE_1M_WORLD, 35.0f, 0.044f, -0.2f, 0.2f, 0.0f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    const rdMatrix34 orient = PLAYER->orient;
    const rdVector3 startPos = PLAYER->forceMoveStartPos;
    PLAYER->thingInfo.actorInfo.bForceMovePlay = 0;
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&orient, &startPos);
    PLAYER->thingInfo.actorInfo.bForceMovePlay = 1;
    PLAYER->moveStatus = SITHPLAYERMOVE_PULLINGUP_1M;
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&orient, &startPos);

    // Reset drops the alignment.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 35.0f, 0.044f,
        -0.2f, 0.2f, 0.0f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    const rdMatrix34 resetOrient = PLAYER->orient;
    const rdVector3 resetStart = PLAYER->forceMoveStartPos;
    sithClimbAlign_Reset();
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&resetOrient, &resetStart);

    // An update for another thing leaves that thing untouched and the alignment running.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 35.0f, 0.042f,
        -0.2f, 0.2f, 0.0f);
    const rdVector3 initialStart = PLAYER->pos;
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.05f);
    const SithThing ledgeBefore = *LEDGE;
    sithClimbAlign_Update(LEDGE, 0.5f);
    TEST_ASSERT_EQUAL_INT(0, memcmp(&ledgeBefore, LEDGE, sizeof(*LEDGE)));
    if ( SITHMOVEASSIST_TEST_SUPPORTED )
    {
        sithClimbAlignTest_UpdateSteps(10, 0.01f);
        sithClimbAlignTest_AssertSquare(&geometry);
        TEST_ASSERT_EQUAL_FLOAT(initialStart.x, PLAYER->forceMoveStartPos.x);
        TEST_ASSERT_EQUAL_FLOAT(initialStart.y, PLAYER->forceMoveStartPos.y);
        TEST_ASSERT_EQUAL_FLOAT(initialStart.z, PLAYER->forceMoveStartPos.z);
    }

    // A changed signature stops it too.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 35.0f, 0.044f,
        -0.2f, 0.2f, 0.0f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    const rdMatrix34 sigOrient = PLAYER->orient;
    const rdVector3 sigStart = PLAYER->forceMoveStartPos;
    PLAYER->signature += 1;
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&sigOrient, &sigStart);

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}


TEST(sithMoveAssist, ClimbAlignTreatsSplitWallAsOneBlock)
{
    if ( !SITHMOVEASSIST_TEST_SUPPORTED )
    {
        sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
        return;
    }
    sithMoveAssist_SetEnabled(1);

    // A wall split into two coplanar surfaces still needs no sideways shift.
    SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimbWalls(0.0f,
        0.044f, 0.08f, -0.2f, 0.005f, 0.08f, 0.005f, 0.2f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertSquare(&geometry);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, PLAYER->forceMoveStartPos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.036f, PLAYER->forceMoveStartPos.y);

    // Starting 0.0402 from the split wall at 35 degrees still aligns square.
    geometry = sithMoveAssistTest_PrepareClimbWalls(35.0f, 0.0402f, 0.08f, -0.2f,
        0.005f, 0.08f, 0.005f, 0.2f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertSquare(&geometry);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, PLAYER->forceMoveStartPos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.08f - 0.0402f, PLAYER->forceMoveStartPos.y);

    // A neighbor set back by 0.02 is not the block, so it cannot satisfy a hand.
    geometry = sithMoveAssistTest_PrepareClimbWalls(0.0f, 0.03f, 0.08f, 0.005f, 0.2f,
        0.10f, -0.2f, 0.005f);
    sithClimbAlignTest_StartDirect(SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertSquare(&geometry);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.02f, PLAYER->forceMoveStartPos.x);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.05f, PLAYER->forceMoveStartPos.y);

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, ClimbAlignStartRequiresPendingAndForceMove)
{
    if ( !SITHMOVEASSIST_TEST_SUPPORTED )
    {
        sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
        return;
    }
    sithMoveAssist_SetEnabled(1);

    // Start without a pending target does nothing.
    SithMoveAssistClimbGeometry geometry = sithMoveAssistTest_PrepareClimb(
        CLIMBSCENE_1M_WORLD, 35.0f, 0.042f, -0.2f, 0.2f, 0.0f);
    sithClimbAlign_Reset();
    sithPlayerActions_ClimbOn1m(PLAYER);
    const rdMatrix34 noPendingOrient = PLAYER->orient;
    const rdVector3 noPendingStart = PLAYER->forceMoveStartPos;
    sithClimbAlign_Start(PLAYER, SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&noPendingOrient, &noPendingStart);

    // Start does nothing when the thing is not in the matching force move.
    geometry = sithMoveAssistTest_PrepareClimb(CLIMBSCENE_1M_WORLD, 35.0f, 0.042f,
        -0.2f, 0.2f, 0.0f);
    sithClimbAlign_Prepare(PLAYER, SITHCLIMBALIGN_KIND_1M);
    const rdMatrix34 wrongMoveOrient = PLAYER->orient;
    const rdVector3 wrongMoveStart = PLAYER->forceMoveStartPos;
    sithClimbAlign_Start(PLAYER, SITHCLIMBALIGN_KIND_1M);
    sithClimbAlign_Update(PLAYER, 0.5f);
    sithClimbAlignTest_AssertUnchanged(&wrongMoveOrient, &wrongMoveStart);

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, ClimbAlignOriginalTestsAndPromptStayInStep)
{
    const SithMoveAssistClimbScene aScenes[] = {
        CLIMBSCENE_1M_WORLD, CLIMBSCENE_1M_MODEL, CLIMBSCENE_2M_LEDGE
    };
    const float aAngles[] = { 0.0f, 20.0f, 35.0f, -35.0f };
    sithMoveAssist_SetEnabled(1);

    for ( size_t sceneNum = 0; sceneNum < STD_ARRAYLEN(aScenes); ++sceneNum )
    {
        const SithMoveAssistClimbScene scene = aScenes[sceneNum];
        for ( size_t angleNum = 0; angleNum < STD_ARRAYLEN(aAngles); ++angleNum )
        {
            const float angle = aAngles[angleNum];
            sithMoveAssistTest_PrepareClimb(scene, angle, 0.044f, -0.2f, 0.2f, 25.0f);
            const int expected1m = scene != CLIMBSCENE_2M_LEDGE;
            const int expected2m = scene == CLIMBSCENE_2M_LEDGE;
            const int can1m = sithPlayerActions_CanClimbOn1m(PLAYER) == 1;
            const int can2m = sithPlayerActions_CanClimbOn2m(PLAYER) == 1;
            TEST_ASSERT_EQUAL_INT(expected1m, can1m);
            TEST_ASSERT_EQUAL_INT(expected2m, can2m);

            SithPlayerActionsClimbProbe probe;
            const int can1mEx = sithPlayerActions_CanClimbOn1mEx(PLAYER, &PLAYER->pos,
                PLAYER->pInSector, &PLAYER->orient.lvec, &probe) == 1;
            TEST_ASSERT_EQUAL_INT(can1m, can1mEx);
            const int can2mEx = sithPlayerActions_CanClimbOn2mEx(PLAYER, &PLAYER->pos,
                PLAYER->pInSector, &PLAYER->orient.lvec, &probe) == 1;
            TEST_ASSERT_EQUAL_INT(can2m, can2mEx);

            // The Jump prompt and the real standing press agree.
            sithMoveAssistTest_PrepareClimb(scene, angle, 0.044f, -0.2f, 0.2f, 25.0f);
            const int query = sithMoveAssistTest_QueryJumpClimb();
            sithMoveAssistTest_PrepareClimb(scene, angle, 0.044f, -0.2f, 0.2f, 25.0f);
            const int press = sithMoveAssistTest_PressJumpClimb();
            TEST_ASSERT_EQUAL_INT(query, press);
            TEST_ASSERT_EQUAL_INT(1, press);
            if ( expected2m )
            {
                TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PULLINGUP, PLAYER->moveStatus);
            }
            else
            {
                TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_PULLINGUP_1M, PLAYER->moveStatus);
            }
        }
    }

    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

