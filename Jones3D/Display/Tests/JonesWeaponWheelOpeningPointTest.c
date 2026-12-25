// Added: the weapon wheel's pointing rule for a stick that is already pushed when the wheel opens.
// The module is pure, so the test drives the opening frame and every turn or return to the
// centre directly.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesWeaponWheel.h>

#include <math.h>
#include <string.h>

TEST_GROUP(JonesWeaponWheelOpeningPoint);

static const SithWeaponId JonesWeaponWheelOpeningPointTest_aPlaceWeapons[JONESWEAPONWHEEL_NUMPLACES] =
{
    SITHWEAPON_WHIP,
    SITHWEAPON_PISTOL,
    SITHWEAPON_TOKAREV,
    SITHWEAPON_MAUSER,
    SITHWEAPON_SIMONOV,
    SITHWEAPON_SUBMACHINE,
    SITHWEAPON_SHOTGUN,
    SITHWEAPON_BAZOOKA,
    SITHWEAPON_GRENADE,
    SITHWEAPON_SATCHEL,
    SITHWEAPON_MACHETE,
    SITHWEAPON_FISTS,
};

static void JonesWeaponWheelOpeningPointTest_FillInput(JonesWeaponWheelInput* pInput,
    uint32_t msecNow)
{
    memset(pInput, 0, sizeof(*pInput));
    pInput->msecNow    = msecNow;
    pInput->bFocused   = true;
    pInput->bAllowed   = true;
    pInput->weaponInHand = SITHWEAPON_NO_WEAPON;
    for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
    {
        pInput->aPlaces[i].weaponId  = JonesWeaponWheelOpeningPointTest_aPlaceWeapons[i];
        pInput->aPlaces[i].bOwned    = true;
        pInput->aPlaces[i].bAvailable = true;
    }
}

static void JonesWeaponWheelOpeningPointTest_PointAtAngle(JonesWeaponWheelInput* pInput,
    float degrees, float length)
{
    const float radians = degrees * 3.14159265358979323846f / 180.0f;
    pInput->stickX = sinf(radians) * length;
    pInput->stickY = cosf(radians) * length;
}

static void JonesWeaponWheelOpeningPointTest_OpenWithStick(JonesWeaponWheelInput* pInput,
    float degrees, float length)
{
    JonesWeaponWheelOpeningPointTest_FillInput(pInput, 0u);
    pInput->bButtonHeld = true;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(pInput, degrees, length);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(pInput, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    pInput->msecNow = JONESWEAPONWHEEL_HOLD_MS;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(pInput, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());
}

TEST_SETUP(JonesWeaponWheelOpeningPoint)
{
    JonesWeaponWheel_Reset();
    JonesWeaponWheelInput input;
    JonesWeaponWheelOpeningPointTest_FillInput(&input, 0u);
    JonesWeaponWheel_Update(&input, NULL);
}

TEST_TEAR_DOWN(JonesWeaponWheelOpeningPoint)
{
    JonesWeaponWheel_Reset();
}

TEST(JonesWeaponWheelOpeningPoint, PushedStickDoesNotPointAndReleaseDoesNothing)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelOpeningPointTest_FillInput(&input, 0u);
    input.weaponInHand = SITHWEAPON_PISTOL; // place 1
    input.bButtonHeld  = true;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 60.0f, 1.0f);
    JonesWeaponWheel_Update(&input, NULL);

    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());

    // The weapon in hand stays marked and the stick does not point yet.
    const JonesWeaponWheelState* pState = JonesWeaponWheel_GetState();
    TEST_ASSERT_EQUAL_INT(1, pState->pointedPlace);
    TEST_ASSERT_FALSE(pState->bHasPointed);

    // Releasing while the stick is still pushed picks nothing.
    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, output.weaponId);
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
}

TEST(JonesWeaponWheelOpeningPoint, ReturningBelowThresholdThenPointingWorks)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelOpeningPointTest_OpenWithStick(&input, 60.0f, 1.0f);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // Below 0.5 once starts pointing; this frame itself does not point.
    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 60.0f, 0.49f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // Any later deflection points normally.
    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 120.0f, 1.0f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(4, JonesWeaponWheel_GetState()->pointedPlace);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_SELECT, JonesWeaponWheel_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SIMONOV, output.weaponId);
}

TEST(JonesWeaponWheelOpeningPoint, TurningMoreThanTwentyDegreesPoints)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelOpeningPointTest_OpenWithStick(&input, 60.0f, 1.0f);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 85.0f, 1.0f); // 25 degrees
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheel_GetState()->pointedPlace);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_SELECT, JonesWeaponWheel_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER, output.weaponId);
}

TEST(JonesWeaponWheelOpeningPoint, TurningFifteenOrTwentyDegreesDoesNotPoint)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelOpeningPointTest_FillInput(&input, 0u);
    input.weaponInHand = SITHWEAPON_PISTOL;
    input.bButtonHeld  = true;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 60.0f, 1.0f);
    JonesWeaponWheel_Update(&input, NULL);
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheel_Update(&input, NULL);
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());

    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 75.0f, 1.0f); // 15 degrees
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheel_GetState()->pointedPlace);

    // Still under 20 degrees: it keeps waiting.
    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 79.0f, 1.0f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheel_GetState()->pointedPlace);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, output.weaponId);
}

TEST(JonesWeaponWheelOpeningPoint, OpeningDirectionTurnWrapsPastNorth)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOpeningPointTest_OpenWithStick(&input, 350.0f, 1.0f);

    // 350 to 5 is 15 degrees, not enough.
    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 5.0f, 1.0f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // 350 to 11 is 21 degrees, so it points.
    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 11.0f, 1.0f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheel_Update(&input, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheel_GetState()->pointedPlace);
}

static void JonesWeaponWheelOpeningPointTest_ResetReady(uint32_t msecNow)
{
    JonesWeaponWheel_Reset();
    JonesWeaponWheelInput input;
    JonesWeaponWheelOpeningPointTest_FillInput(&input, msecNow);
    JonesWeaponWheel_Update(&input, NULL);
}

TEST(JonesWeaponWheelOpeningPoint, CentredOrBelowThresholdOpeningPointsNormally)
{
    JonesWeaponWheelInput input;

    // A centred opening points on the first deflection.
    JonesWeaponWheelOpeningPointTest_ResetReady(0u);
    JonesWeaponWheelOpeningPointTest_FillInput(&input, 0u);
    input.bButtonHeld = true;
    JonesWeaponWheel_Update(&input, NULL);
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheel_Update(&input, NULL);
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());
    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 120.0f, 1.0f);
    JonesWeaponWheel_Update(&input, NULL);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(4, JonesWeaponWheel_GetState()->pointedPlace);

    // A stick below the threshold at opening was not pushed, so it points on deflection too.
    JonesWeaponWheelOpeningPointTest_ResetReady(0u);
    JonesWeaponWheelOpeningPointTest_FillInput(&input, 0u);
    input.bButtonHeld = true;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 60.0f, 0.4f);
    JonesWeaponWheel_Update(&input, NULL);
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheel_Update(&input, NULL);
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());
    input.msecNow += 1u;
    JonesWeaponWheelOpeningPointTest_PointAtAngle(&input, 120.0f, 1.0f);
    JonesWeaponWheel_Update(&input, NULL);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(4, JonesWeaponWheel_GetState()->pointedPlace);
}

TEST_GROUP_RUNNER(JonesWeaponWheelOpeningPoint)
{
    RUN_TEST_CASE(JonesWeaponWheelOpeningPoint, PushedStickDoesNotPointAndReleaseDoesNothing);
    RUN_TEST_CASE(JonesWeaponWheelOpeningPoint, ReturningBelowThresholdThenPointingWorks);
    RUN_TEST_CASE(JonesWeaponWheelOpeningPoint, TurningMoreThanTwentyDegreesPoints);
    RUN_TEST_CASE(JonesWeaponWheelOpeningPoint, TurningFifteenOrTwentyDegreesDoesNotPoint);
    RUN_TEST_CASE(JonesWeaponWheelOpeningPoint, OpeningDirectionTurnWrapsPastNorth);
    RUN_TEST_CASE(JonesWeaponWheelOpeningPoint, CentredOrBelowThresholdOpeningPointsNormally);
}

static void JonesWeaponWheelOpeningPointTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelOpeningPoint);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelOpeningPointTest_RunAllTests);
}
