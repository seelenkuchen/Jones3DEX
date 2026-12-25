// Added: the easier-moves tests. They build a small synthetic world with the real collision and
// player code, and drive both the direct ledge finder and the real standing/falling move calls.
#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithIntersect.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithMoveAssist.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdControl.h>
#include <std/General/stdMath.h>
#include <std/Null/stdControlNull.h>

TEST_GROUP(sithMoveAssist);

TEST_GROUP_RUNNER(sithMoveAssist)
{
    RUN_TEST_CASE(sithMoveAssist, PushPullWidensAnglesAndPromptMatchesPress);
    RUN_TEST_CASE(sithMoveAssist, PushPullUsesSnappedDirectionForTheLastDot);
    RUN_TEST_CASE(sithMoveAssist, PushPullWeaponInHandStaysOff);
    RUN_TEST_CASE(sithMoveAssist, LedgeAnglesDifferByGeometryAndOption);
    RUN_TEST_CASE(sithMoveAssist, LedgeMiddleMissesFindEitherSide);
    RUN_TEST_CASE(sithMoveAssist, LedgeBothSideProbesMissingRefuses);
    RUN_TEST_CASE(sithMoveAssist, LedgeBlockedSideWayRefusesAndChangesNothing);
    RUN_TEST_CASE(sithMoveAssist, LedgeEndOfSquareReachRefuses);
    RUN_TEST_CASE(sithMoveAssist, LedgeGroundTooCloseRefusesAndRemembersLikeOriginal);
    RUN_TEST_CASE(sithMoveAssist, LedgeSameLedgeTwiceInOneFallIsSkipped);
    RUN_TEST_CASE(sithMoveAssist, LedgeWeaponInHandRefuses);
    RUN_TEST_CASE(sithMoveAssist, LedgeSquareFailureContinuesToASideProbe);
    RUN_TEST_CASE(sithMoveAssist, LedgeBlockedLeftContinuesToTheRightLedge);
    RUN_TEST_CASE(sithMoveAssist, SideProbeAcrossAdjoinUsesTheNeighbourSector);
    RUN_TEST_CASE(sithMoveAssist, LedgeTooFastIsIgnored);
    RUN_TEST_CASE(sithMoveAssist, FallingCallGrabsThroughTheHelpAndStopsOnlyOnGrab);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignSquaresScenesAtAngles);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignFixesFarStartAndKeepsNearStart);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignHandsEdgesNarrowAndBlockedWays);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignRefusesNoNormalNullFaceAndBadFacing);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignOffMatchesPlainClimbOn);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignStopsOnEndResetOrOtherThing);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignTreatsSplitWallAsOneBlock);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignStartRequiresPendingAndForceMove);
    RUN_TEST_CASE(sithMoveAssist, ClimbAlignOriginalTestsAndPromptStayInStep);
}
