// Added: the pure Modern step hold timing and latch (ADR-0029, amendment 2026-12-27).
#include <unity_fixture.h>

#include <sith/Gameplay/sithModernStepHold.h>

TEST_GROUP(sithModernStepHold);

TEST_SETUP(sithModernStepHold)
{
}

TEST_TEAR_DOWN(sithModernStepHold)
{
}

TEST(sithModernStepHold, FirstPushStartsAtOnceAndTapDoesNotRepeat)
{
    SithModernStepHold state = { 0 };
    SithModernStepHoldInput in = { SITHMODERNSTEP_FORWARD, false, 0.01f };

    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_FIRST, sithModernStepHold_Update(&state, &in));
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_FORWARD, /*bStarted=*/true);
    TEST_ASSERT_TRUE(state.bLatched);
    TEST_ASSERT_TRUE(state.bRepeating);
    TEST_ASSERT_FALSE(state.bBlocked);

    // A short tap is released before the hold time: the running step finishes, no second step.
    in.bStepRunning = true;
    in.secDeltaTime = 0.39f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));
    sithModernStepHold_Clear(&state);
    in.bStepRunning = false;
    in.secDeltaTime = 0.01f;
    in.step = SITHMODERNSTEP_NONE;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));
}

TEST(sithModernStepHold, HeldPushRepeatsOnlyAfterHoldAndFinishedStep)
{
    SithModernStepHold state = { 0 };
    SithModernStepHoldInput in = { SITHMODERNSTEP_BACK, false, 0.01f };

    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_FIRST, sithModernStepHold_Update(&state, &in));
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_BACK, /*bStarted=*/true);

    // While the step runs, nothing new starts even after the hold time.
    in.bStepRunning = true;
    in.secDeltaTime = 0.5f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));

    // The step ended at 0.4 s: the next one starts at once and again while the push stays held.
    in.bStepRunning = false;
    in.secDeltaTime = 0.01f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_REPEAT, sithModernStepHold_Update(&state, &in));
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_BACK, /*bStarted=*/true);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_REPEAT, sithModernStepHold_Update(&state, &in));
}

TEST(sithModernStepHold, HoldStartsCountingWhenThePushBegins)
{
    SithModernStepHold state = { 0 };
    SithModernStepHoldInput in = { SITHMODERNSTEP_FORWARD, false, 0.2f };

    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_FIRST, sithModernStepHold_Update(&state, &in));
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_FORWARD, true);

    // The step ends early (locked, 0.2 s) but the hold is only 0.2 s: wait until 0.4 s total.
    in.bStepRunning = false;
    in.secDeltaTime = 0.19f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));
    in.secDeltaTime = 0.01f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_REPEAT, sithModernStepHold_Update(&state, &in));
}

TEST(sithModernStepHold, DirectionChangeWhileHeldUsesTheNewDirection)
{
    SithModernStepHold state = { 0 };
    SithModernStepHoldInput in = { SITHMODERNSTEP_FORWARD, false, 0.01f };
    sithModernStepHold_Update(&state, &in);
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_FORWARD, true);

    in.step = SITHMODERNSTEP_RIGHT;
    in.bStepRunning = true;
    in.secDeltaTime = 0.4f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));
    in.bStepRunning = false;
    in.secDeltaTime = 0.01f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_REPEAT, sithModernStepHold_Update(&state, &in));
}

TEST(sithModernStepHold, RefusedAndBlockedStepsDoNotRetry)
{
    SithModernStepHold state = { 0 };
    SithModernStepHoldInput in = { SITHMODERNSTEP_FORWARD, false, 0.01f };

    // Refused first step: latched and blocked, so holding does not retry every frame.
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_FIRST, sithModernStepHold_Update(&state, &in));
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_FORWARD, /*bStarted=*/false);
    TEST_ASSERT_TRUE(state.bBlocked);
    TEST_ASSERT_FALSE(state.bRepeating);
    in.secDeltaTime = 0.5f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));

    // A different direction clears the block and may step once the hold is long enough.
    in.step = SITHMODERNSTEP_LEFT;
    in.secDeltaTime = 0.01f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_REPEAT, sithModernStepHold_Update(&state, &in));
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_LEFT, true);

    // A running step that ends blocked stops repeating.
    sithModernStepHold_NoteBlocked(&state);
    in.bStepRunning = false;
    in.secDeltaTime = 0.5f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));
}

TEST(sithModernStepHold, InterruptEndsRepeatButKeepsLatch)
{
    SithModernStepHold state = { 0 };
    SithModernStepHoldInput in = { SITHMODERNSTEP_FORWARD, false, 0.01f };
    sithModernStepHold_Update(&state, &in);
    sithModernStepHold_NoteAttempt(&state, SITHMODERNSTEP_FORWARD, true);

    sithModernStepHold_Interrupt(&state);
    TEST_ASSERT_TRUE(state.bLatched);
    TEST_ASSERT_FALSE(state.bRepeating);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, state.secHeld);

    in.secDeltaTime = 0.5f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));

    // Releasing clears the latch, so the next push is a fresh first step.
    sithModernStepHold_Clear(&state);
    in.secDeltaTime = 0.01f;
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_START_FIRST, sithModernStepHold_Update(&state, &in));
}

TEST(sithModernStepHold, UpdateIgnoresNoDirectionAndNull)
{
    SithModernStepHold state = { 0 };
    SithModernStepHoldInput in = { SITHMODERNSTEP_NONE, false, 0.5f };
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, &in));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, state.secHeld);
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(NULL, &in));
    TEST_ASSERT_EQUAL_INT(SITHMODERNSTEPHOLD_NONE, sithModernStepHold_Update(&state, NULL));
    sithModernStepHold_Clear(NULL);
    sithModernStepHold_Interrupt(NULL);
    sithModernStepHold_NoteAttempt(NULL, SITHMODERNSTEP_FORWARD, true);
    sithModernStepHold_NoteBlocked(NULL);
}

TEST_GROUP_RUNNER(sithModernStepHold)
{
    RUN_TEST_CASE(sithModernStepHold, FirstPushStartsAtOnceAndTapDoesNotRepeat);
    RUN_TEST_CASE(sithModernStepHold, HeldPushRepeatsOnlyAfterHoldAndFinishedStep);
    RUN_TEST_CASE(sithModernStepHold, HoldStartsCountingWhenThePushBegins);
    RUN_TEST_CASE(sithModernStepHold, DirectionChangeWhileHeldUsesTheNewDirection);
    RUN_TEST_CASE(sithModernStepHold, RefusedAndBlockedStepsDoNotRetry);
    RUN_TEST_CASE(sithModernStepHold, InterruptEndsRepeatButKeepsLatch);
    RUN_TEST_CASE(sithModernStepHold, UpdateIgnoresNoDirectionAndNull);
}
