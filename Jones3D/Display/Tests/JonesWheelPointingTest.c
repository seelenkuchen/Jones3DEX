// Added: the shared wheel pointing rule: 12 and 5 place rings, every border's 3 degree hold,
// awaiting sticks, wrapping and NaN as the centre. The module is pure, so the test drives every
// begin and update directly.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesWheelPointing.h>

#include <math.h>
#include <string.h>

#include <std/General/stdUtil.h>

TEST_GROUP(JonesWheelPointing);

static void JonesWheelPointingTest_PointAtAngle(JonesWheelPointing* pState, float degrees,
    float length, int numPlaces)
{
    const float radians = degrees * 3.14159265358979323846f / 180.0f;
    JonesWheelPointing_Update(pState, sinf(radians) * length, cosf(radians) * length,
        numPlaces);
}

static float JonesWheelPointingTest_Normalize(float degrees)
{
    degrees = fmodf(degrees, 360.0f);
    if ( degrees < 0.0f )
    {
        degrees += 360.0f;
    }
    return degrees;
}

TEST_SETUP(JonesWheelPointing)
{
}

TEST_TEAR_DOWN(JonesWheelPointing)
{
}

TEST(JonesWheelPointing, EveryPlacePointsAtItsCentreForTwelveAndFivePlaces)
{
    static const int aCounts[] = { 12, 5 };
    for ( size_t c = 0; c < STD_ARRAYLEN(aCounts); ++c )
    {
        const int numPlaces = aCounts[c];
        const float step = 360.0f / (float)numPlaces;
        for ( int place = 0; place < numPlaces; ++place )
        {
            JonesWheelPointing pointing;
            memset(&pointing, 0, sizeof(pointing));
            JonesWheelPointing_Begin(&pointing, 0.0f, 0.0f, -1);

            JonesWheelPointingTest_PointAtAngle(&pointing, (float)place * step, 1.0f,
                numPlaces);
            TEST_ASSERT_TRUE(pointing.bHasPointed);
            TEST_ASSERT_EQUAL_INT(place, pointing.pointedPlace);
        }
    }
}

TEST(JonesWheelPointing, EveryBorderKeepsTheHoldThenSwitchesForTwelveAndFivePlaces)
{
    static const int aCounts[] = { 12, 5 };
    const float epsilon = 0.01f;
    for ( size_t c = 0; c < STD_ARRAYLEN(aCounts); ++c )
    {
        const int numPlaces = aCounts[c];
        const float step = 360.0f / (float)numPlaces;
        const float hold = step * 0.5f + JONESWHEELPOINTING_BORDER_HOLD_DEGREES;

        for ( int place = 0; place < numPlaces; ++place )
        {
            const float center = (float)place * step;
            const int next = (place + 1) % numPlaces;
            const int previous = (place + numPlaces - 1) % numPlaces;

            // Clockwise: inside the hold stays, just past it moves to the next place.
            JonesWheelPointing pointing;
            memset(&pointing, 0, sizeof(pointing));
            JonesWheelPointing_Begin(&pointing, 0.0f, 0.0f, -1);
            JonesWheelPointingTest_PointAtAngle(&pointing, center, 1.0f, numPlaces);
            TEST_ASSERT_EQUAL_INT(place, pointing.pointedPlace);

            JonesWheelPointingTest_PointAtAngle(&pointing,
                JonesWheelPointingTest_Normalize(center + hold - epsilon), 1.0f, numPlaces);
            TEST_ASSERT_EQUAL_INT(place, pointing.pointedPlace);

            JonesWheelPointingTest_PointAtAngle(&pointing,
                JonesWheelPointingTest_Normalize(center + hold + epsilon), 1.0f, numPlaces);
            TEST_ASSERT_EQUAL_INT(next, pointing.pointedPlace);

            // Counter-clockwise: the other side of the border holds too.
            memset(&pointing, 0, sizeof(pointing));
            JonesWheelPointing_Begin(&pointing, 0.0f, 0.0f, -1);
            JonesWheelPointingTest_PointAtAngle(&pointing, center, 1.0f, numPlaces);
            TEST_ASSERT_EQUAL_INT(place, pointing.pointedPlace);

            JonesWheelPointingTest_PointAtAngle(&pointing,
                JonesWheelPointingTest_Normalize(center - hold + epsilon), 1.0f, numPlaces);
            TEST_ASSERT_EQUAL_INT(place, pointing.pointedPlace);

            JonesWheelPointingTest_PointAtAngle(&pointing,
                JonesWheelPointingTest_Normalize(center - hold - epsilon), 1.0f, numPlaces);
            TEST_ASSERT_EQUAL_INT(previous, pointing.pointedPlace);
        }
    }
}

TEST(JonesWheelPointing, PushedStickWaitsForTheCentreOrATurnOverTwentyDegrees)
{
    JonesWheelPointing pointing;
    memset(&pointing, 0, sizeof(pointing));
    JonesWheelPointing_Begin(&pointing, 0.0f, 1.0f, 3);
    TEST_ASSERT_TRUE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_EQUAL_INT(3, pointing.pointedPlace);
    TEST_ASSERT_FALSE(pointing.bHasPointed);

    // Still pushed in the opening direction: no pick yet.
    JonesWheelPointing_Update(&pointing, 0.0f, 1.0f, 12);
    TEST_ASSERT_TRUE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_FALSE(pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(3, pointing.pointedPlace);

    // Fifteen and just under twenty degrees are not more than twenty.
    JonesWheelPointingTest_PointAtAngle(&pointing, 15.0f, 1.0f, 12);
    TEST_ASSERT_TRUE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_FALSE(pointing.bHasPointed);

    JonesWheelPointingTest_PointAtAngle(&pointing, 19.5f, 1.0f, 12);
    TEST_ASSERT_TRUE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_FALSE(pointing.bHasPointed);

    // More than twenty degrees starts pointing while still pushed.
    JonesWheelPointingTest_PointAtAngle(&pointing, 20.5f, 1.0f, 12);
    TEST_ASSERT_FALSE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_TRUE(pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(1, pointing.pointedPlace);
}

TEST(JonesWheelPointing, ReturningBelowThresholdFirstThenPointingWorks)
{
    JonesWheelPointing pointing;
    memset(&pointing, 0, sizeof(pointing));
    JonesWheelPointing_Begin(&pointing, 0.0f, 1.0f, -1);

    // Below 0.5 once clears the wait but does not point on that frame.
    JonesWheelPointingTest_PointAtAngle(&pointing, 60.0f, 0.49f, 12);
    TEST_ASSERT_FALSE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_FALSE(pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(-1, pointing.pointedPlace);

    // A later deflection points normally.
    JonesWheelPointingTest_PointAtAngle(&pointing, 120.0f, 1.0f, 12);
    TEST_ASSERT_TRUE(pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(4, pointing.pointedPlace);
}

TEST(JonesWheelPointing, BelowThresholdAtBeginPointsNormallyAndTurnWrapsPastNorth)
{
    JonesWheelPointing pointing;
    memset(&pointing, 0, sizeof(pointing));
    JonesWheelPointingTest_PointAtAngle(&pointing, 60.0f, 0.4f, 12);
    JonesWheelPointing_Update(&pointing, 0.0f, 0.0f, 12);

    JonesWheelPointing pointing2;
    memset(&pointing2, 0, sizeof(pointing2));
    const float radians = 60.0f * 3.14159265358979323846f / 180.0f;
    JonesWheelPointing_Begin(&pointing2, sinf(radians) * 0.4f, cosf(radians) * 0.4f, -1);
    TEST_ASSERT_FALSE(pointing2.bPointAwaitNeutral);
    JonesWheelPointingTest_PointAtAngle(&pointing2, 120.0f, 1.0f, 12);
    TEST_ASSERT_TRUE(pointing2.bHasPointed);
    TEST_ASSERT_EQUAL_INT(4, pointing2.pointedPlace);

    // A turn from 350 to 11 degrees is 21 degrees across north.
    memset(&pointing, 0, sizeof(pointing));
    JonesWheelPointingTest_PointAtAngle(&pointing, 350.0f, 1.0f, 12);
    JonesWheelPointing_Begin(&pointing, sinf(350.0f * 3.14159265358979323846f / 180.0f),
        cosf(350.0f * 3.14159265358979323846f / 180.0f), -1);
    JonesWheelPointingTest_PointAtAngle(&pointing, 5.0f, 1.0f, 12);
    TEST_ASSERT_TRUE(pointing.bPointAwaitNeutral);
    JonesWheelPointingTest_PointAtAngle(&pointing, 11.0f, 1.0f, 12);
    TEST_ASSERT_FALSE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_TRUE(pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(0, pointing.pointedPlace);
}

TEST(JonesWheelPointing, NaNCountsAsTheCentre)
{
    JonesWheelPointing pointing;
    memset(&pointing, 0, sizeof(pointing));
    JonesWheelPointing_Begin(&pointing, NAN, NAN, 2);
    TEST_ASSERT_FALSE(pointing.bPointAwaitNeutral);
    TEST_ASSERT_FALSE(pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(2, pointing.pointedPlace);

    JonesWheelPointing_Update(&pointing, NAN, NAN, 12);
    TEST_ASSERT_FALSE(pointing.bHasPointed);
    TEST_ASSERT_EQUAL_INT(2, pointing.pointedPlace);

    // Once marked, NaN keeps the last place like the centre does.
    JonesWheelPointingTest_PointAtAngle(&pointing, 90.0f, 1.0f, 12);
    TEST_ASSERT_EQUAL_INT(3, pointing.pointedPlace);
    TEST_ASSERT_TRUE(pointing.bHasPointed);

    JonesWheelPointing_Update(&pointing, NAN, NAN, 12);
    TEST_ASSERT_EQUAL_INT(3, pointing.pointedPlace);
    TEST_ASSERT_TRUE(pointing.bHasPointed);

    JonesWheelPointing_Update(&pointing, 0.0f, NAN, 12);
    TEST_ASSERT_EQUAL_INT(3, pointing.pointedPlace);
    TEST_ASSERT_TRUE(pointing.bHasPointed);
}

TEST_GROUP_RUNNER(JonesWheelPointing)
{
    RUN_TEST_CASE(JonesWheelPointing, EveryPlacePointsAtItsCentreForTwelveAndFivePlaces);
    RUN_TEST_CASE(JonesWheelPointing,
        EveryBorderKeepsTheHoldThenSwitchesForTwelveAndFivePlaces);
    RUN_TEST_CASE(JonesWheelPointing,
        PushedStickWaitsForTheCentreOrATurnOverTwentyDegrees);
    RUN_TEST_CASE(JonesWheelPointing, ReturningBelowThresholdFirstThenPointingWorks);
    RUN_TEST_CASE(JonesWheelPointing,
        BelowThresholdAtBeginPointsNormallyAndTurnWrapsPastNorth);
    RUN_TEST_CASE(JonesWheelPointing, NaNCountsAsTheCentre);
}

static void JonesWheelPointingTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWheelPointing);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWheelPointingTest_RunAllTests);
}
