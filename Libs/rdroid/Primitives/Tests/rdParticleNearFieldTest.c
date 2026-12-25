#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Primitives/rdParticleNearField.h>
#include <std/General/stdUtil.h>

TEST_GROUP(rdParticleNearField);

TEST_SETUP(rdParticleNearField)
{
}

TEST_TEAR_DOWN(rdParticleNearField)
{
}

static void rdParticleNearFieldTest_AssertVec(const rdVector3* pVec, float x, float y, float z)
{
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, x, pVec->x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, y, pVec->y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, z, pVec->z);
}

TEST(rdParticleNearField, WrapsEachAxisAroundTheCameraBothSigns)
{
    const rdVector3 cameraPos = { 10.0f, 20.0f, 30.0f };
    const rdVector3 cloudCentre = cameraPos;
    rdVector3 out = { -999.0f, -999.0f, -999.0f };

    // Inside the box: unchanged.
    const rdVector3 inside = { 10.5f, 19.25f, 30.75f };
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&inside, &cloudCentre, 20.0f,
        &cameraPos, 2.0f, &out));
    rdParticleNearFieldTest_AssertVec(&out, 10.5f, 19.25f, 30.75f);

    // Just past each positive and negative half-box edge: folded back by one box.
    const rdVector3 above = { 11.25f, 21.5f, 28.75f };
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&above, &cloudCentre, 20.0f,
        &cameraPos, 2.0f, &out));
    rdParticleNearFieldTest_AssertVec(&out, 9.25f, 19.5f, 30.75f);

    // At the exact positive edge the formula takes floor(1.0) and wraps to the negative edge.
    const rdVector3 atPositiveEdge = { 11.0f, 20.0f, 30.0f };
    TEST_ASSERT_TRUE(rdParticleNearField_Wrap(&atPositiveEdge, &cloudCentre, 20.0f,
        &cameraPos, 2.0f, &out) >= 0.0f);
    rdParticleNearFieldTest_AssertVec(&out, 9.0f, 20.0f, 30.0f);

    // More than one box away folds repeatedly.
    const rdVector3 farAway = { 15.1f, -10.2f, 30.0f };
    TEST_ASSERT_TRUE(rdParticleNearField_Wrap(&farAway, &cloudCentre, 50.0f,
        &cameraPos, 2.0f, &out) >= 0.0f);
    rdParticleNearFieldTest_AssertVec(&out, 9.1f, 19.8f, 30.0f);
}

TEST(rdParticleNearField, FadesAtTheBoxEdgeAndRejectsOutsideCloudRadius)
{
    const rdVector3 cloudCentre = { 0.0f, 0.0f, 0.0f };
    const rdVector3 cameraPos = { 0.0f, 0.0f, 0.0f };
    rdVector3 out;

    // Centre: edge 0, alpha clamps to 1.
    const rdVector3 centre = { 0.0f, 0.0f, 0.0f };
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&centre, &cloudCentre, 5.0f,
        &cameraPos, 2.0f, &out));

    // Quarter of the half-box: edge 0.25, (1 - 0.25) * 4 = 3, clamped to 1.
    const rdVector3 quarter = { 0.25f, 0.0f, 0.0f };
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&quarter, &cloudCentre, 5.0f,
        &cameraPos, 2.0f, &out));

    // Three quarters of the half-box: edge 0.75, alpha exactly 1.
    const rdVector3 threeQuarters = { -0.75f, 0.0f, 0.0f };
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&threeQuarters, &cloudCentre, 5.0f,
        &cameraPos, 2.0f, &out));

    // Edge 0.8: alpha 0.8. The largest axis decides the edge.
    const rdVector3 edgePoint = { -0.8f, 0.5f, 0.25f };
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.8f, rdParticleNearField_Wrap(&edgePoint, &cloudCentre, 5.0f,
        &cameraPos, 2.0f, &out));
    rdParticleNearFieldTest_AssertVec(&out, -0.8f, 0.5f, 0.25f);

    // At the box edge alpha is 0.
    const rdVector3 atEdge = { 1.0f, 0.0f, 0.0f };
    TEST_ASSERT_EQUAL_FLOAT(0.0f, rdParticleNearField_Wrap(&atEdge, &cloudCentre, 5.0f,
        &cameraPos, 2.0f, &out));
    rdParticleNearFieldTest_AssertVec(&out, -1.0f, 0.0f, 0.0f);

    // Drawn position farther than cloudRadius from the cloud centre: alpha 0, position still written.
    const rdVector3 farCamera = { 10.0f, 0.0f, 0.0f };
    const rdVector3 atCamera = { 10.2f, 0.0f, 0.0f };
    TEST_ASSERT_EQUAL_FLOAT(0.0f, rdParticleNearField_Wrap(&atCamera, &cloudCentre, 5.0f,
        &farCamera, 2.0f, &out));
    rdParticleNearFieldTest_AssertVec(&out, 10.2f, 0.0f, 0.0f);

    // Just inside cloudRadius is accepted; alpha depends on the box edge.
    TEST_ASSERT_TRUE(rdParticleNearField_Wrap(&atCamera, &cloudCentre, 10.3f,
        &farCamera, 2.0f, &out) > 0.0f);
}

TEST(rdParticleNearField, OffOrNonFiniteInputKeepsPositionAndAlphaOne)
{
    const rdVector3 flake = { 3.0f, 4.0f, 5.0f };
    const rdVector3 centre = { 0.0f, 0.0f, 0.0f };
    const rdVector3 camera = { 10.0f, 0.0f, 0.0f };
    const rdVector3 sentinel = { 91.0f, 92.0f, 93.0f };
    rdVector3 out;

    const float aBadSizes[] = { 0.0f, -2.0f, NAN, INFINITY, -INFINITY };
    for ( size_t i = 0; i < STD_ARRAYLEN(aBadSizes); ++i )
    {
        out = sentinel;
        TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&flake, &centre, 100.0f,
            &camera, aBadSizes[i], &out));
        rdParticleNearFieldTest_AssertVec(&out, flake.x, flake.y, flake.z);
    }

    const float aBadRadii[] = { NAN, INFINITY, -INFINITY };
    for ( size_t i = 0; i < STD_ARRAYLEN(aBadRadii); ++i )
    {
        out = sentinel;
        TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&flake, &centre, aBadRadii[i],
            &camera, 2.0f, &out));
        rdParticleNearFieldTest_AssertVec(&out, flake.x, flake.y, flake.z);
    }

    const rdVector3 aBadVectors[] = {
        { NAN, 4.0f, 5.0f }, { 3.0f, INFINITY, 5.0f }, { 3.0f, 4.0f, -INFINITY },
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aBadVectors); ++i )
    {
        out = sentinel;
        TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&aBadVectors[i], &centre, 100.0f,
            &camera, 2.0f, &out));
        TEST_ASSERT_EQUAL_MEMORY(&aBadVectors[i], &out, sizeof(out));

        out = sentinel;
        TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&flake, &aBadVectors[i], 100.0f,
            &camera, 2.0f, &out));
        rdParticleNearFieldTest_AssertVec(&out, flake.x, flake.y, flake.z);

        out = sentinel;
        TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&flake, &centre, 100.0f,
            &aBadVectors[i], 2.0f, &out));
        rdParticleNearFieldTest_AssertVec(&out, flake.x, flake.y, flake.z);
    }
}

TEST(rdParticleNearField, NullPointersAreSafe)
{
    const rdVector3 flake = { 3.0f, 4.0f, 5.0f };
    const rdVector3 centre = { 0.0f, 0.0f, 0.0f };
    const rdVector3 camera = { 10.0f, 0.0f, 0.0f };
    const rdVector3 sentinel = { 91.0f, 92.0f, 93.0f };
    rdVector3 out;

    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&flake, &centre, 100.0f,
        &camera, 2.0f, NULL));

    out = sentinel;
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(NULL, &centre, 100.0f,
        &camera, 2.0f, &out));
    TEST_ASSERT_EQUAL_MEMORY(&sentinel, &out, sizeof(out));

    out = sentinel;
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&flake, NULL, 100.0f,
        &camera, 2.0f, &out));
    rdParticleNearFieldTest_AssertVec(&out, flake.x, flake.y, flake.z);

    out = sentinel;
    TEST_ASSERT_EQUAL_FLOAT(1.0f, rdParticleNearField_Wrap(&flake, &centre, 100.0f,
        NULL, 2.0f, &out));
    rdParticleNearFieldTest_AssertVec(&out, flake.x, flake.y, flake.z);
}

TEST(rdParticleNearField, CameraMoveInsideTheCellLeavesDrawnWorldPositionFixed)
{
    const rdVector3 cloudCentre = { 0.0f, 0.0f, 0.0f };
    const rdVector3 flake = { 1.2f, 0.4f, -0.7f };
    rdVector3 first, second;
    const rdVector3 cameraA = { 0.0f, 0.0f, 0.0f };
    const rdVector3 cameraB = { 0.05f, 0.0f, 0.0f };

    const float alphaA = rdParticleNearField_Wrap(&flake, &cloudCentre, 5.0f,
        &cameraA, 2.0f, &first);
    const float alphaB = rdParticleNearField_Wrap(&flake, &cloudCentre, 5.0f,
        &cameraB, 2.0f, &second);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.8f, alphaA);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, alphaB);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, first.x, second.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, first.y, second.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, first.z, second.z);
}

TEST_GROUP_RUNNER(rdParticleNearField)
{
    RUN_TEST_CASE(rdParticleNearField, WrapsEachAxisAroundTheCameraBothSigns);
    RUN_TEST_CASE(rdParticleNearField, FadesAtTheBoxEdgeAndRejectsOutsideCloudRadius);
    RUN_TEST_CASE(rdParticleNearField, OffOrNonFiniteInputKeepsPositionAndAlphaOne);
    RUN_TEST_CASE(rdParticleNearField, NullPointersAreSafe);
    RUN_TEST_CASE(rdParticleNearField, CameraMoveInsideTheCellLeavesDrawnWorldPositionFixed);
}

static void rdParticleNearFieldTest_RunAll(void)
{
    RUN_TEST_GROUP(rdParticleNearField);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, rdParticleNearFieldTest_RunAll);
}
