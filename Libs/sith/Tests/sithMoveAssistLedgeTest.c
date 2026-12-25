#include "sithMoveAssistTestSupport.h"

TEST_GROUP(sithMoveAssist);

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
        if ( SITHMOVEASSIST_TEST_SUPPORTED )
        {
            TEST_ASSERT_NULL(outcome.pMemSurf);
            TEST_ASSERT_NULL(outcome.pMemFace);
            TEST_ASSERT_NULL(outcome.pMemModel);
        }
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
