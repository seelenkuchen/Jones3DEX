// Added: the weapon wheel's virtual mouse pointer: reset, mouse units (160 to length 1), Y up
// positive, clamping to the unit circle, a big swing then a small reverse following from the
// clamped point, and ignoring NaN and infinity.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesWeaponWheelPointer.h>

#include <math.h>

TEST_GROUP(JonesWeaponWheelPointer);

static void JonesWeaponWheelPointerTest_AssertNear(double expected, double actual)
{
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)expected, (float)actual);
}

TEST_SETUP(JonesWeaponWheelPointer)
{
}

TEST_TEAR_DOWN(JonesWeaponWheelPointer)
{
}

TEST(JonesWeaponWheelPointer, ResetCentresAndAddScalesMouseUnits)
{
    JonesWeaponWheelPointer pointer = { 0.25, -0.25 };
    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetY(&pointer));

    // 160 mouse units are length 1; 80 are the 0.5 pointing threshold.
    JonesWeaponWheelPointer_Add(&pointer, 160.0, 0.0);
    JonesWeaponWheelPointerTest_AssertNear(1.0, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetY(&pointer));

    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 80.0, 0.0);
    JonesWeaponWheelPointerTest_AssertNear(0.5, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetY(&pointer));

    // Y up is positive.
    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 0.0, 160.0);
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(1.0, JonesWeaponWheelPointer_GetY(&pointer));

    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 0.0, -160.0);
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(-1.0, JonesWeaponWheelPointer_GetY(&pointer));
}

TEST(JonesWeaponWheelPointer, LengthIsClampedToOne)
{
    JonesWeaponWheelPointer pointer;
    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 10000.0, 0.0);
    JonesWeaponWheelPointerTest_AssertNear(1.0, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetY(&pointer));

    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 1000.0, 1000.0);
    const double x = JonesWeaponWheelPointer_GetX(&pointer);
    const double y = JonesWeaponWheelPointer_GetY(&pointer);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)sqrt(0.5), (float)x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)sqrt(0.5), (float)y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, (float)hypot(x, y));

    // Inside the circle nothing is rescaled.
    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 80.0, 80.0);
    JonesWeaponWheelPointerTest_AssertNear(0.5, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(0.5, JonesWeaponWheelPointer_GetY(&pointer));
}

TEST(JonesWeaponWheelPointer, BigSwingThenSmallReverseFollowsFromTheLimit)
{
    JonesWeaponWheelPointer pointer;
    JonesWeaponWheelPointer_Reset(&pointer);

    JonesWeaponWheelPointer_Add(&pointer, 16000.0, 0.0);
    JonesWeaponWheelPointerTest_AssertNear(1.0, JonesWeaponWheelPointer_GetX(&pointer));

    // The small reverse moves from the clamped edge, not from the huge unclamped total.
    JonesWeaponWheelPointer_Add(&pointer, -16.0, 0.0);
    JonesWeaponWheelPointerTest_AssertNear(0.9, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetY(&pointer));

    // A huge diagonal swing clamps to length 1 along its direction.
    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 16000.0, 16000.0);
    const double x = JonesWeaponWheelPointer_GetX(&pointer);
    const double y = JonesWeaponWheelPointer_GetY(&pointer);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)sqrt(0.5), (float)x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)sqrt(0.5), (float)y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, (float)hypot(x, y));
}

TEST(JonesWeaponWheelPointer, NaNAndInfinityAreIgnored)
{
    JonesWeaponWheelPointer pointer;
    JonesWeaponWheelPointer_Reset(&pointer);
    JonesWeaponWheelPointer_Add(&pointer, 0.0, 160.0);

    JonesWeaponWheelPointer_Add(&pointer, NAN, 0.0);
    JonesWeaponWheelPointer_Add(&pointer, 0.0, NAN);
    JonesWeaponWheelPointer_Add(&pointer, INFINITY, 0.0);
    JonesWeaponWheelPointer_Add(&pointer, -INFINITY, 0.0);
    JonesWeaponWheelPointer_Add(&pointer, 0.0, -INFINITY);
    JonesWeaponWheelPointer_Add(&pointer, NAN, INFINITY);

    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetX(&pointer));
    JonesWeaponWheelPointerTest_AssertNear(1.0, JonesWeaponWheelPointer_GetY(&pointer));
}

TEST(JonesWeaponWheelPointer, NullPointerIsSafe)
{
    JonesWeaponWheelPointer_Reset(NULL);
    JonesWeaponWheelPointer_Add(NULL, 160.0, 0.0);
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetX(NULL));
    JonesWeaponWheelPointerTest_AssertNear(0.0, JonesWeaponWheelPointer_GetY(NULL));
}

TEST_GROUP_RUNNER(JonesWeaponWheelPointer)
{
    RUN_TEST_CASE(JonesWeaponWheelPointer, ResetCentresAndAddScalesMouseUnits);
    RUN_TEST_CASE(JonesWeaponWheelPointer, LengthIsClampedToOne);
    RUN_TEST_CASE(JonesWeaponWheelPointer, BigSwingThenSmallReverseFollowsFromTheLimit);
    RUN_TEST_CASE(JonesWeaponWheelPointer, NaNAndInfinityAreIgnored);
    RUN_TEST_CASE(JonesWeaponWheelPointer, NullPointerIsSafe);
}

static void JonesWeaponWheelPointerTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelPointer);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelPointerTest_RunAllTests);
}
