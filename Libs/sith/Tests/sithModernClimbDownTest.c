// Added: the pure decisions of the Modern climb-down gestures and the running edge (ADR-0029).
#include <unity_fixture.h>

#include <sith/Gameplay/sithModernControls.h>

#include "sithModernControlsTestSupport.h"

TEST_GROUP(sithModernClimbDown);

TEST_SETUP(sithModernClimbDown)
{
    sithModernControlsTest_Startup();
}

TEST_TEAR_DOWN(sithModernClimbDown)
{
    sithModernControlsTest_Shutdown();
}

// Added: owner report 2026-11-29: the Modern climb-down gestures. Behind is the original
// Back-from-still semantics; a back quick-step uses the same check.
TEST(sithModernClimbDown, ClimbDownGestureBehindFromStill)
{
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_BEHIND,
        sithModernControls_ClimbDownGesture(136.0f, true, false, 0.0f));
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_BEHIND,
        sithModernControls_ClimbDownGesture(180.0f, true, false, 0.0f));
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_NONE,
        sithModernControls_ClimbDownGesture(134.0f, true, false, 0.0f));

    // Moving keeps the ordinary movement; only a stand at the edge climbs down.
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_NONE,
        sithModernControls_ClimbDownGesture(180.0f, false, false, 0.0f));

    // A back quick-step runs the same check whatever the heading.
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_BEHIND,
        sithModernControls_ClimbDownGesture(0.0f, true, true, 0.0f));
}

// Added: owner report 2026-11-29: a held push into the drop turns Indy and runs the edge check
// only after a quarter second, so a normal first step off an edge does not turn him around.
TEST(sithModernClimbDown, ClimbDownGestureAheadNeedsTheHold)
{
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_AHEAD,
        sithModernControls_ClimbDownGesture(0.0f, true, false, 0.25f));
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_AHEAD,
        sithModernControls_ClimbDownGesture(44.0f, true, false, 0.25f));
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_NONE,
        sithModernControls_ClimbDownGesture(0.0f, true, false, 0.2f));
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_NONE,
        sithModernControls_ClimbDownGesture(46.0f, true, false, 0.3f));
}

// Added: owner report 2026-11-29: a running push into the drop checks at once on the ground, so
// running off the edge never happens. Without a run (or in the air) the standing hold rule stays.
TEST(sithModernClimbDown, ClimbDownShouldCheckRunningEdge)
{
    // Running ahead within the 45 degree cone on the ground checks every frame.
    TEST_ASSERT_TRUE(sithModernControls_ShouldCheckRunningEdge(0.0f, true, true));
    TEST_ASSERT_TRUE(sithModernControls_ShouldCheckRunningEdge(45.0f, true, true));

    // Outside the cone running does not turn Indy toward the drop.
    TEST_ASSERT_FALSE(sithModernControls_ShouldCheckRunningEdge(46.0f, true, true));

    // Not running keeps the old hold rule: the standing push needs its quarter second.
    TEST_ASSERT_FALSE(sithModernControls_ShouldCheckRunningEdge(0.0f, false, true));
    TEST_ASSERT_EQUAL_INT(SITHMODERNCLIMBDOWN_NONE,
        sithModernControls_ClimbDownGesture(0.0f, true, false, 0.0f));

    // In the air there is no edge to grab.
    TEST_ASSERT_FALSE(sithModernControls_ShouldCheckRunningEdge(0.0f, true, false));
}

// Added: owner play-test 2026-11-29: the running edge's last stretch. A jump or leaving the ground
// cancels it so the original run jump or fall runs, and a ledge still one frame ahead keeps him
// running; the band ending climbs down.
TEST(sithModernClimbDown, RunEdgeStep)
{
    // A jump cancels at any time, so the original run handler still leaps.
    TEST_ASSERT_EQUAL_INT(SITHMODERNRUNEDGE_CANCEL,
        sithModernControls_RunEdgeStep(true, true, true, true));
    TEST_ASSERT_EQUAL_INT(SITHMODERNRUNEDGE_CANCEL,
        sithModernControls_RunEdgeStep(true, true, true, false));

    // Leaving the ground cancels.
    TEST_ASSERT_EQUAL_INT(SITHMODERNRUNEDGE_CANCEL,
        sithModernControls_RunEdgeStep(false, true, false, true));

    // No longer running ahead cancels.
    TEST_ASSERT_EQUAL_INT(SITHMODERNRUNEDGE_CANCEL,
        sithModernControls_RunEdgeStep(false, false, true, true));

    // A ledge still there next frame keeps him running.
    TEST_ASSERT_EQUAL_INT(SITHMODERNRUNEDGE_KEEP_RUNNING,
        sithModernControls_RunEdgeStep(false, true, true, true));

    // No ledge next frame means the band ends now.
    TEST_ASSERT_EQUAL_INT(SITHMODERNRUNEDGE_CLIMB,
        sithModernControls_RunEdgeStep(false, true, true, false));
}

TEST_GROUP_RUNNER(sithModernClimbDown)
{
    RUN_TEST_CASE(sithModernClimbDown, ClimbDownGestureBehindFromStill);
    RUN_TEST_CASE(sithModernClimbDown, ClimbDownGestureAheadNeedsTheHold);
    RUN_TEST_CASE(sithModernClimbDown, ClimbDownShouldCheckRunningEdge);
    RUN_TEST_CASE(sithModernClimbDown, RunEdgeStep);
}
