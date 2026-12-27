// Added: the Modern keyboard slow-walk decision table (ADR-0029, amendment 2026-12-27).
#include <unity_fixture.h>

#include <sith/Gameplay/sithModernSlowWalk.h>

TEST_GROUP(sithModernSlowWalk);

static SithModernSlowWalkInput sithModernSlowWalkTest_BaseInput(void)
{
    SithModernSlowWalkInput in = { 0 };
    in.bModernKeyboard         = true;
    in.bGroundedCameraRelative = true;
    in.bFromKeys               = true;
    in.bWalking                = true;
    return in;
}

static SithModernSlowWalk sithModernSlowWalkTest_Decide(bool bForward, bool bBack, bool bLeft,
    bool bRight)
{
    SithModernSlowWalkInput in = sithModernSlowWalkTest_BaseInput();
    in.bForward = bForward;
    in.bBack    = bBack;
    in.bLeft    = bLeft;
    in.bRight   = bRight;
    return sithModernSlowWalk_Decide(&in);
}

TEST_SETUP(sithModernSlowWalk)
{
}

TEST_TEAR_DOWN(sithModernSlowWalk)
{
}

TEST(sithModernSlowWalk, DecideEveryKeyCombination)
{
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalkTest_Decide(false, false, false, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_FORWARD, sithModernSlowWalkTest_Decide(true, false, false, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_SIDEWAYS_LEFT, sithModernSlowWalkTest_Decide(false, false, true, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_BACK, sithModernSlowWalkTest_Decide(false, true, false, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_SIDEWAYS_RIGHT, sithModernSlowWalkTest_Decide(false, false, false, true));

    // Any forward part keeps today's camera-relative walk.
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_FORWARD, sithModernSlowWalkTest_Decide(true, false, true, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_FORWARD, sithModernSlowWalkTest_Decide(true, false, false, true));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_FORWARD, sithModernSlowWalkTest_Decide(true, false, true, true));

    // Any back part walks backwards, including the diagonals.
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_BACK, sithModernSlowWalkTest_Decide(false, true, true, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_BACK, sithModernSlowWalkTest_Decide(false, true, false, true));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_BACK, sithModernSlowWalkTest_Decide(false, true, true, true));

    // Opposing keys cancel the axis they share.
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalkTest_Decide(true, true, false, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalkTest_Decide(false, false, true, true));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalkTest_Decide(true, true, true, true));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_SIDEWAYS_LEFT,
        sithModernSlowWalkTest_Decide(true, true, true, false));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_SIDEWAYS_RIGHT,
        sithModernSlowWalkTest_Decide(true, true, false, true));
}

TEST(sithModernSlowWalk, DecideRejectsEachGuard)
{
    // Classic keyboard style.
    SithModernSlowWalkInput in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bModernKeyboard = false;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // Not a grounded camera-relative state.
    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bGroundedCameraRelative = false;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // A stick direction instead of keys.
    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bFromKeys = false;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // Keys resolve to running, not walking.
    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bWalking = false;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // Target lock owns the movement.
    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bLocked = true;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // The quick-step modifier owns the movement.
    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bQuickStepHeld = true;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // Swimming and crawling keep their moves.
    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bSwimming = true;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bCrawling = true;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // Vehicles keep the original controls.
    in = sithModernSlowWalkTest_BaseInput();
    in.bBack = true;
    in.bVehicle = true;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(&in));

    // A null input is safe.
    TEST_ASSERT_EQUAL_INT(SITHMODERNSLOWWALK_NONE, sithModernSlowWalk_Decide(NULL));
}

TEST_GROUP_RUNNER(sithModernSlowWalk)
{
    RUN_TEST_CASE(sithModernSlowWalk, DecideEveryKeyCombination);
    RUN_TEST_CASE(sithModernSlowWalk, DecideRejectsEachGuard);
}
