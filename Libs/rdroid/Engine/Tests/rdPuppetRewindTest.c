// Added: tests of a puppet track that plays backward, which a playback speed below zero asks for.
#include <unity_fixture.h>

#include <j3dcore/Tests/j3dTest.h>
#include <rdroid/Math/Tests/rdMathTestHost.h>

#include <rdroid/Engine/rdPuppet.h>

#include <string.h>

static rdPuppet rdPuppetRewindTest_puppet;
static rdThing rdPuppetRewindTest_thing;
static rdModel3 rdPuppetRewindTest_model;
static rdKeyframe rdPuppetRewindTest_keyframe;
static int rdPuppetRewindTest_numMarkers;
static int rdPuppetRewindTest_numEnds;

static void J3DAPI rdPuppetRewindTest_Callback(struct sSithThing* pThing, int32_t track, rdKeyMarkerType markerType)
{
    (void)pThing;
    (void)track;
    if ( markerType == 0 )
    {
        ++rdPuppetRewindTest_numEnds;
    }
    else
    {
        ++rdPuppetRewindTest_numMarkers;
    }
}

TEST_GROUP(rdPuppetRewind);

TEST_SETUP(rdPuppetRewind)
{
    memset(&rdPuppetRewindTest_puppet, 0, sizeof(rdPuppetRewindTest_puppet));
    memset(&rdPuppetRewindTest_thing, 0, sizeof(rdPuppetRewindTest_thing));
    memset(&rdPuppetRewindTest_model, 0, sizeof(rdPuppetRewindTest_model));
    memset(&rdPuppetRewindTest_keyframe, 0, sizeof(rdPuppetRewindTest_keyframe));
    rdPuppetRewindTest_model.numHNodes             = 1;
    rdPuppetRewindTest_thing.data.pModel3          = &rdPuppetRewindTest_model;
    rdPuppetRewindTest_puppet.pThing               = &rdPuppetRewindTest_thing;
    rdPuppetRewindTest_keyframe.fps                = 30.0f;
    rdPuppetRewindTest_keyframe.numFrames          = 20;
    rdPuppetRewindTest_keyframe.numMarkers         = 1;
    rdPuppetRewindTest_keyframe.aMarkerFrames[0]   = 4.0f;
    rdPuppetRewindTest_keyframe.aMarkerTypes[0]    = RDKEYMARKER_CRAWL;
    rdPuppetRewindTest_numMarkers                  = 0;
    rdPuppetRewindTest_numEnds                     = 0;

    TEST_ASSERT_EQUAL_INT(0, rdPuppet_AddTrack(&rdPuppetRewindTest_puppet, &rdPuppetRewindTest_keyframe, 1, 2));
    rdPuppet_SetCallback(&rdPuppetRewindTest_puppet, 0, rdPuppetRewindTest_Callback);
    rdPuppet_PlayTrack(&rdPuppetRewindTest_puppet, 0);
    rdPuppet_UpdateTracks(&rdPuppetRewindTest_puppet, 0.3f); // to frame 9, past the marker
}

TEST_TEAR_DOWN(rdPuppetRewind)
{
}

TEST(rdPuppetRewind, ATrackPlaysBackFromItsFrameWithoutMarkers)
{
    rdPuppetTrack* pTrack = &rdPuppetRewindTest_puppet.aTracks[0];
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 9.0f, pTrack->curFrame);
    TEST_ASSERT_EQUAL_INT(1, rdPuppetRewindTest_numMarkers);

    // The cached node entries only go forward, so they start over.
    pTrack->aCurKfNodeEntryNums[0] = 3;
    rdPuppet_SetPlaybackSpeed(&rdPuppetRewindTest_puppet, 0, -2.0f);
    TEST_ASSERT_EQUAL_INT(1, rdPuppet_UpdateTracks(&rdPuppetRewindTest_puppet, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, pTrack->curFrame);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, pTrack->prevFrame);
    TEST_ASSERT_EQUAL_INT(0, (int)pTrack->aCurKfNodeEntryNums[0]);
    TEST_ASSERT_EQUAL_INT(1, rdPuppetRewindTest_numMarkers);
    TEST_ASSERT_EQUAL_INT(0, rdPuppetRewindTest_numEnds);

    // Forward again from there.
    rdPuppet_SetPlaybackSpeed(&rdPuppetRewindTest_puppet, 0, 1.0f);
    rdPuppet_UpdateTracks(&rdPuppetRewindTest_puppet, 0.1f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 6.0f, pTrack->curFrame);
    TEST_ASSERT_EQUAL_INT(2, rdPuppetRewindTest_numMarkers);
}

TEST(rdPuppetRewind, AtTheFirstFrameTheTrackEndsOnce)
{
    rdPuppet_SetPlaybackSpeed(&rdPuppetRewindTest_puppet, 0, -1.0f);
    rdPuppet_UpdateTracks(&rdPuppetRewindTest_puppet, 0.5f);
    TEST_ASSERT_EQUAL_INT(1, rdPuppetRewindTest_numEnds);
    TEST_ASSERT_EQUAL_INT(0, rdPuppetRewindTest_puppet.aTracks[0].status);
    TEST_ASSERT_NULL(rdPuppetRewindTest_puppet.aTracks[0].pKFTrack);

    rdPuppet_UpdateTracks(&rdPuppetRewindTest_puppet, 0.5f);
    TEST_ASSERT_EQUAL_INT(1, rdPuppetRewindTest_numEnds);
}

TEST(rdPuppetRewind, APausedTrackStays)
{
    rdPuppet_SetPlaybackSpeed(&rdPuppetRewindTest_puppet, 0, -1.0f);
    rdPuppet_SetStatus(&rdPuppetRewindTest_puppet, 0, RDPUPPET_TRACK_PAUSED);
    rdPuppet_UpdateTracks(&rdPuppetRewindTest_puppet, 0.1f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 9.0f, rdPuppetRewindTest_puppet.aTracks[0].curFrame);
}

TEST_GROUP_RUNNER(rdPuppetRewind)
{
    RUN_TEST_CASE(rdPuppetRewind, ATrackPlaysBackFromItsFrameWithoutMarkers);
    RUN_TEST_CASE(rdPuppetRewind, AtTheFirstFrameTheTrackEndsOnce);
    RUN_TEST_CASE(rdPuppetRewind, APausedTrackStays);
}
