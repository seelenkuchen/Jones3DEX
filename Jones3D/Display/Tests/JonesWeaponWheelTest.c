// Added: the weapon wheel state machine's input/output, places, border hold, closing reasons,
// time jumps and reset. The module is pure, so the test drives every frame and clock directly.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesWeaponWheel.h>

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

TEST_GROUP(JonesWeaponWheel);

static const SithWeaponId JonesWeaponWheelTest_aPlaceWeapons[JONESWEAPONWHEEL_NUMPLACES] =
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

static void JonesWeaponWheelTest_FillInput(JonesWeaponWheelInput* pInput, uint32_t msecNow)
{
    memset(pInput, 0, sizeof(*pInput));
    pInput->msecNow    = msecNow;
    pInput->bFocused   = true;
    pInput->bAllowed   = true;
    pInput->weaponInHand = SITHWEAPON_NO_WEAPON;
    for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
    {
        pInput->aPlaces[i].weaponId = JonesWeaponWheelTest_aPlaceWeapons[i];
        pInput->aPlaces[i].bOwned    = true;
        pInput->aPlaces[i].bAvailable = true;
    }
}

static JonesWeaponWheelResult JonesWeaponWheelTest_Update(JonesWeaponWheelInput* pInput,
    JonesWeaponWheelOutput* pOutput)
{
    JonesWeaponWheelOutput output;
    const JonesWeaponWheelResult result = JonesWeaponWheel_Update(pInput, &output);
    if ( pOutput )
    {
        *pOutput = output;
    }
    return result;
}

static void JonesWeaponWheelTest_PointAtAngle(JonesWeaponWheelInput* pInput, float degrees)
{
    const float radians = degrees * 3.14159265358979323846f / 180.0f;
    pInput->stickX = sinf(radians);
    pInput->stickY = cosf(radians);
}

static void JonesWeaponWheelTest_ResetReady(uint32_t msecNow)
{
    JonesWeaponWheel_Reset();
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_FillInput(&input, msecNow);
    input.bButtonHeld = false;
    JonesWeaponWheelTest_Update(&input, NULL);
}

static void JonesWeaponWheelTest_OpenWithPointedPlace(JonesWeaponWheelInput* pInput,
    int place)
{
    JonesWeaponWheelTest_FillInput(pInput, 0u);
    pInput->bButtonHeld = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(pInput, NULL));

    pInput->msecNow = JONESWEAPONWHEEL_HOLD_MS;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(pInput, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());

    pInput->msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(pInput, (float)place * 30.0f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(pInput, NULL));
}

TEST_SETUP(JonesWeaponWheel)
{
    JonesWeaponWheelTest_ResetReady(0u);
}

TEST_TEAR_DOWN(JonesWeaponWheel)
{
    JonesWeaponWheel_Reset();
}

TEST(JonesWeaponWheel, TapTogglesOnReleaseInsideTwoHundredMilliseconds)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_FillInput(&input, 100u);

    input.bButtonHeld = true;
    input.msecNow     = 100u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    input.msecNow = 299u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));

    input.bButtonHeld = false;
    input.msecNow     = 299u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_TOGGLE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_TOGGLE, output.result);
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
}

TEST(JonesWeaponWheel, HoldOpensAtTwoHundredMillisecondsNotBefore)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bButtonHeld = true;

    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));

    input.msecNow = 199u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    input.msecNow = 200u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());

    const JonesWeaponWheelState* pState = JonesWeaponWheel_GetState();
    TEST_ASSERT_EQUAL_UINT32(200u, pState->msecOpenSince);
    TEST_ASSERT_EQUAL_INT(-1, pState->pointedPlace);
    TEST_ASSERT_FALSE(pState->bHasPointed);
}

TEST(JonesWeaponWheel, ReleaseBoundaryIsTapAtOneNinetyNineAndNoPickAtTwoHundred)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;

    // Released at 199 ms: a tap.
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bButtonHeld = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    input.bButtonHeld = false;
    input.msecNow     = 199u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_TOGGLE, JonesWeaponWheelTest_Update(&input, &output));

    // Released at exactly 200 ms with no held frame at 200: it never opened, so it neither taps
    // nor opens and picks in the same frame.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bButtonHeld = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    input.bButtonHeld = false;
    input.msecNow     = 200u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, output.weaponId);
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
}

TEST(JonesWeaponWheel, EveryPlaceSelectsItsWeaponByAngle)
{
    for ( int place = 0; place < JONESWEAPONWHEEL_NUMPLACES; ++place )
    {
        JonesWeaponWheelTest_ResetReady(0u);
        JonesWeaponWheelInput input;
        JonesWeaponWheelOutput output;
        JonesWeaponWheelTest_OpenWithPointedPlace(&input, place);

        const JonesWeaponWheelState* pState = JonesWeaponWheel_GetState();
        TEST_ASSERT_EQUAL_INT(place, pState->pointedPlace);
        TEST_ASSERT_TRUE(pState->bHasPointed);

        input.bButtonHeld = false;
        input.msecNow += 1u;
        char aMessage[64];
        snprintf(aMessage, sizeof(aMessage), "place %d", place);
        TEST_ASSERT_EQUAL_INT_MESSAGE(JONESWEAPONWHEEL_RESULT_SELECT,
            JonesWeaponWheelTest_Update(&input, &output), aMessage);
        TEST_ASSERT_EQUAL_INT_MESSAGE(JonesWeaponWheelTest_aPlaceWeapons[place],
            output.weaponId, aMessage);
    }
}

TEST(JonesWeaponWheel, BorderHoldKeepsTheCurrentPlaceThenSwitches)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 0);

    // 17.5 degrees is the neighbour by nearest angle, but within the current place's 18 degree
    // hold on either side.
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 17.5f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheel_GetState()->pointedPlace);

    JonesWeaponWheelTest_PointAtAngle(&input, -17.5f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheel_GetState()->pointedPlace);

    // Past 18 degrees the neighbour wins.
    JonesWeaponWheelTest_PointAtAngle(&input, 18.5f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheel_GetState()->pointedPlace);

    // Back through the top to place 0 for the counter-clockwise side.
    JonesWeaponWheelTest_PointAtAngle(&input, 0.0f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheel_GetState()->pointedPlace);

    JonesWeaponWheelTest_PointAtAngle(&input, -18.5f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_EQUAL_INT(11, JonesWeaponWheel_GetState()->pointedPlace);
}

TEST(JonesWeaponWheel, CentreKeepsTheLastPlace)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 5);

    input.msecNow += 1u;
    input.stickX = 0.1f;
    input.stickY = -0.1f;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_EQUAL_INT(5, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_SELECT, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JonesWeaponWheelTest_aPlaceWeapons[5], output.weaponId);
}

TEST(JonesWeaponWheel, ReleaseWithoutPointingSendsNothing)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bButtonHeld = true;
    input.weaponInHand = SITHWEAPON_PISTOL;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));

    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, output.weaponId);
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
}

TEST(JonesWeaponWheel, ReleaseRejectsEmptyUnavailableAndInHandPlaces)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;

    // Not owned.
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.aPlaces[2].bOwned = false;
    input.bButtonHeld = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 60.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(2, JonesWeaponWheel_GetState()->pointedPlace);
    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));

    // Not available.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.aPlaces[3].bAvailable = false;
    input.bButtonHeld = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 90.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheel_GetState()->pointedPlace);
    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));

    // Pointing at the weapon already in hand.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.weaponInHand = SITHWEAPON_PISTOL;
    input.bButtonHeld = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 30.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);
    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
}

static void JonesWeaponWheelTest_AssertClosedAndAwaitsRelease(JonesWeaponWheelInput* pInput)
{
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // Still held: stays shut.
    pInput->msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(pInput, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    // Released once: still nothing, but the latch clears.
    pInput->bButtonHeld = false;
    pInput->msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(pInput, NULL));

    // Next press inside 200 ms acts as a tap again.
    pInput->bButtonHeld = true;
    pInput->msecNow += 10u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(pInput, NULL));
    pInput->bButtonHeld = false;
    pInput->msecNow += 10u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_TOGGLE, JonesWeaponWheelTest_Update(pInput, NULL));
}

TEST(JonesWeaponWheel, LosingAllowedClosesWithoutPickAndAwaitsRelease)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 4);

    input.msecNow += 1u;
    input.bAllowed = false;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    input.bAllowed = true;
    JonesWeaponWheelTest_AssertClosedAndAwaitsRelease(&input);
}

TEST(JonesWeaponWheel, LosingFocusClosesWithoutPickAndAwaitsRelease)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 4);

    input.msecNow += 1u;
    input.bFocused = false;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    input.bFocused = true;
    JonesWeaponWheelTest_AssertClosedAndAwaitsRelease(&input);
}

TEST(JonesWeaponWheel, PressBeginningWhileNotAllowedDoesNothingOnRelease)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bAllowed    = false;
    input.bButtonHeld = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));

    input.msecNow = 100u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));

    // Allowed returns while the button is still held: still nothing.
    input.bAllowed = true;
    input.msecNow  = 220u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    // Release: no tap and no pick.
    input.bButtonHeld = false;
    input.msecNow     = 230u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
}

TEST(JonesWeaponWheel, ResetClosesAndAwaitsRelease)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 6);

    JonesWeaponWheel_Reset();
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);
    for ( int i = 0; i < JONESWEAPONWHEEL_NUMPLACES; ++i )
    {
        TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, JonesWeaponWheel_GetState()->aPlaces[i].weaponId);
    }

    JonesWeaponWheelTest_AssertClosedAndAwaitsRelease(&input);
}

TEST(JonesWeaponWheel, LongFrameNeverOpensAndPicksInOneFrame)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bButtonHeld = true;
    input.weaponInHand = SITHWEAPON_PISTOL;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));

    // A long frame that already released the button: no tap and no open-and-pick.
    input.bButtonHeld = false;
    input.msecNow     = 100000u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    // A long frame that is still held opens, still without producing an output.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bButtonHeld = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow = 100000u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, output.result);
}

TEST(JonesWeaponWheel, ClockGoingBackwardClosesWithoutPick)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 7);

    input.msecNow -= 10000u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, &output));
}

TEST(JonesWeaponWheel, ClockGoingBackwardDuringAPressDoesNotOpenOrTap)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_FillInput(&input, 1000u);
    input.bButtonHeld = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));

    input.msecNow = 500u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    input.msecNow = 510u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    input.bButtonHeld = false;
    input.msecNow     = 520u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, JonesWeaponWheelTest_Update(&input, NULL));
}


TEST(JonesWeaponWheel, OtherPageStopsWeaponPointingAndReleaseReturnsOtherPage)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 5);
    TEST_ASSERT_EQUAL_INT(5, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);

    // Moving the stick while the other page is shown never points at a weapon.
    input.msecNow += 1u;
    input.bOtherPage = true;
    JonesWeaponWheelTest_PointAtAngle(&input, 270.0f);
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // A normal release while the other page is shown reports OTHERPAGE, never SELECT or TOGGLE.
    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_OTHERPAGE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_OTHERPAGE, output.result);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, output.weaponId);
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
}

TEST(JonesWeaponWheel, OtherPageClearWithCentredStickStartsLikeOpening)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.weaponInHand = SITHWEAPON_PISTOL; // place 1
    input.bButtonHeld  = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());

    // Point at place 5 for a while, then hide the weapon page.
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 150.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(5, JonesWeaponWheel_GetState()->pointedPlace);

    input.msecNow += 1u;
    input.bOtherPage = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // Returning to the weapon page with a centred stick marks the weapon in hand and nothing
    // is picked until the stick points.
    input.msecNow += 1u;
    input.bOtherPage = false;
    input.stickX = 0.0f;
    input.stickY = 0.0f;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, output.weaponId);

    // Pointing again selects normally.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 5);
    input.weaponInHand = SITHWEAPON_PISTOL; // place 1
    input.msecNow += 1u;
    input.bOtherPage = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow += 1u;
    input.bOtherPage = false;
    input.stickX = 0.0f;
    input.stickY = 0.0f;
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 210.0f); // place 7
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(7, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_SELECT,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_BAZOOKA, output.weaponId);
}

TEST(JonesWeaponWheel, OtherPageClearWithPushedStickWaitsLikeOpening)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 5);

    input.msecNow += 1u;
    input.bOtherPage = true;
    JonesWeaponWheelTest_PointAtAngle(&input, 240.0f); // place 8
    JonesWeaponWheelTest_Update(&input, NULL);

    input.msecNow += 1u;
    input.bOtherPage = false;
    JonesWeaponWheelTest_Update(&input, &output);
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // Still pushed in the same direction: no point yet.
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 240.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);

    // A turn of more than 20 degrees points.
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 265.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_EQUAL_INT(9, JonesWeaponWheel_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);

    // Returning below the threshold and deflecting again also points.
    input.msecNow += 1u;
    input.bOtherPage = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    input.msecNow += 1u;
    input.bOtherPage = false;
    JonesWeaponWheelTest_PointAtAngle(&input, 120.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);
    input.msecNow += 1u;
    input.stickX = 0.1f;
    input.stickY = 0.1f;
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_FALSE(JonesWeaponWheel_GetState()->bHasPointed);
    input.msecNow += 1u;
    JonesWeaponWheelTest_PointAtAngle(&input, 120.0f);
    JonesWeaponWheelTest_Update(&input, NULL);
    TEST_ASSERT_TRUE(JonesWeaponWheel_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(4, JonesWeaponWheel_GetState()->pointedPlace);

    input.bButtonHeld = false;
    input.msecNow += 1u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_SELECT,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SIMONOV, output.weaponId);
}

TEST(JonesWeaponWheel, OtherPageRefusalsCloseWithNone)
{
    for ( int reason = 0; reason < 3; ++reason )
    {
        JonesWeaponWheelTest_ResetReady(0u);
        JonesWeaponWheelInput input;
        JonesWeaponWheelOutput output;
        JonesWeaponWheelTest_OpenWithPointedPlace(&input, 4);

        input.msecNow += 1u;
        input.bOtherPage = true;
        JonesWeaponWheelTest_Update(&input, NULL);
        TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());

        input.msecNow += 1u;
        if ( reason == 0 )
        {
            input.bAllowed = false;
        }
        else if ( reason == 1 )
        {
            input.bFocused = false;
        }
        else
        {
            input.msecNow -= 10000u;
        }
        TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
            JonesWeaponWheelTest_Update(&input, &output));
        TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, output.result);
        TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
    }

    // Reset while the other page is shown closes with no action on the next update too.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelInput input;
    JonesWeaponWheelTest_OpenWithPointedPlace(&input, 4);
    input.msecNow += 1u;
    input.bOtherPage = true;
    JonesWeaponWheelTest_Update(&input, NULL);
    JonesWeaponWheel_Reset();
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
    input.msecNow += 1u;
    input.bButtonHeld = false;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, NULL));
}

TEST(JonesWeaponWheel, UnopenedReleaseIsTapFlagAtAllElapsedTimes)
{
    const uint32_t aElapsed[] = { 199u, 200u, 1000u };
    for ( size_t i = 0; i < sizeof(aElapsed) / sizeof(aElapsed[0]); ++i )
    {
        for ( int flag = 0; flag < 2; ++flag )
        {
            JonesWeaponWheelTest_ResetReady(0u);
            JonesWeaponWheelInput input;
            JonesWeaponWheelOutput output;
            JonesWeaponWheelTest_FillInput(&input, 0u);
            input.bUnopenedReleaseIsTap = flag != 0;
            input.bButtonHeld           = true;
            TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
                JonesWeaponWheelTest_Update(&input, NULL));
            TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

            input.bButtonHeld = false;
            input.msecNow     = aElapsed[i];
            const JonesWeaponWheelResult expected =
                (flag != 0 || aElapsed[i] < JONESWEAPONWHEEL_HOLD_MS)
                    ? JONESWEAPONWHEEL_RESULT_TOGGLE
                    : JONESWEAPONWHEEL_RESULT_NONE;
            TEST_ASSERT_EQUAL_INT(expected,
                JonesWeaponWheelTest_Update(&input, &output));
            TEST_ASSERT_EQUAL_INT(expected, output.result);
            TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, output.weaponId);
            TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());
        }
    }
}

TEST(JonesWeaponWheel, UnopenedReleaseIsTapFlagKeepsGuards)
{
    JonesWeaponWheelInput input;
    JonesWeaponWheelOutput output;

    // A press that began while not allowed never taps, even with the flag set.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bAllowed              = false;
    input.bUnopenedReleaseIsTap = true;
    input.bButtonHeld           = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    input.bAllowed    = true;
    input.bButtonHeld = false;
    input.msecNow     = 1000u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, output.result);

    // A press that began while unfocused never taps, even with the flag set.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bFocused              = false;
    input.bUnopenedReleaseIsTap = true;
    input.bButtonHeld           = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    input.bFocused    = true;
    input.bButtonHeld = false;
    input.msecNow     = 1000u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, output.result);

    // Focus lost while held and released later, with the flag set, never taps.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bUnopenedReleaseIsTap = true;
    input.bButtonHeld           = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    input.msecNow   = 100u;
    input.bFocused  = false;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    input.msecNow     = 300u;
    input.bFocused    = true;
    input.bButtonHeld = false;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));

    // A clock going backwards never taps, even with the flag set.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 1000u);
    input.bUnopenedReleaseIsTap = true;
    input.bButtonHeld           = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    input.bButtonHeld = false;
    input.msecNow     = 500u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, output.result);

    // A release with the wheel open never taps, even with the flag set.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bUnopenedReleaseIsTap = true;
    input.bButtonHeld           = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    input.msecNow = JONESWEAPONWHEEL_HOLD_MS;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());
    input.bButtonHeld = false;
    input.msecNow     = 1000u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE, output.result);
    TEST_ASSERT_FALSE(JonesWeaponWheel_IsOpen());

    // A release on another page is still OTHERPAGE, never a tap.
    JonesWeaponWheelTest_ResetReady(0u);
    JonesWeaponWheelTest_FillInput(&input, 0u);
    input.bUnopenedReleaseIsTap = true;
    input.bButtonHeld           = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    input.msecNow     = JONESWEAPONWHEEL_HOLD_MS;
    input.bOtherPage  = true;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_NONE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_TRUE(JonesWeaponWheel_IsOpen());
    input.bButtonHeld = false;
    input.msecNow     = 1000u;
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_OTHERPAGE,
        JonesWeaponWheelTest_Update(&input, &output));
    TEST_ASSERT_EQUAL_INT(JONESWEAPONWHEEL_RESULT_OTHERPAGE, output.result);
}

TEST_GROUP_RUNNER(JonesWeaponWheel)
{
    RUN_TEST_CASE(JonesWeaponWheel, TapTogglesOnReleaseInsideTwoHundredMilliseconds);
    RUN_TEST_CASE(JonesWeaponWheel, HoldOpensAtTwoHundredMillisecondsNotBefore);
    RUN_TEST_CASE(JonesWeaponWheel, ReleaseBoundaryIsTapAtOneNinetyNineAndNoPickAtTwoHundred);
    RUN_TEST_CASE(JonesWeaponWheel, EveryPlaceSelectsItsWeaponByAngle);
    RUN_TEST_CASE(JonesWeaponWheel, BorderHoldKeepsTheCurrentPlaceThenSwitches);
    RUN_TEST_CASE(JonesWeaponWheel, CentreKeepsTheLastPlace);
    RUN_TEST_CASE(JonesWeaponWheel, ReleaseWithoutPointingSendsNothing);
    RUN_TEST_CASE(JonesWeaponWheel, ReleaseRejectsEmptyUnavailableAndInHandPlaces);
    RUN_TEST_CASE(JonesWeaponWheel, LosingAllowedClosesWithoutPickAndAwaitsRelease);
    RUN_TEST_CASE(JonesWeaponWheel, LosingFocusClosesWithoutPickAndAwaitsRelease);
    RUN_TEST_CASE(JonesWeaponWheel, PressBeginningWhileNotAllowedDoesNothingOnRelease);
    RUN_TEST_CASE(JonesWeaponWheel, ResetClosesAndAwaitsRelease);
    RUN_TEST_CASE(JonesWeaponWheel, LongFrameNeverOpensAndPicksInOneFrame);
    RUN_TEST_CASE(JonesWeaponWheel, ClockGoingBackwardClosesWithoutPick);
    RUN_TEST_CASE(JonesWeaponWheel, ClockGoingBackwardDuringAPressDoesNotOpenOrTap);
    RUN_TEST_CASE(JonesWeaponWheel,
        OtherPageStopsWeaponPointingAndReleaseReturnsOtherPage);
    RUN_TEST_CASE(JonesWeaponWheel, OtherPageClearWithCentredStickStartsLikeOpening);
    RUN_TEST_CASE(JonesWeaponWheel, OtherPageClearWithPushedStickWaitsLikeOpening);
    RUN_TEST_CASE(JonesWeaponWheel, OtherPageRefusalsCloseWithNone);
    RUN_TEST_CASE(JonesWeaponWheel, UnopenedReleaseIsTapFlagAtAllElapsedTimes);
    RUN_TEST_CASE(JonesWeaponWheel, UnopenedReleaseIsTapFlagKeepsGuards);
}

static void JonesWeaponWheelTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheel);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelTest_RunAllTests);
}
