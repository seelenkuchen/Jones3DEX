// Added: JonesGamesaveStep ends the fixed-tick draw pose, processes the pending save or restore
// and re-captures the snapshots, in that order. The test compiles the module with the three calls
// renamed to recording stubs, so it checks the exact call order and that the process result is
// passed through on both success and failure.
#include <unity_fixture.h>

#include <Jones3D/Main/JonesGamesaveStep.h>

#include <std/General/std.h>
#include <std/General/stdUtil.h>

#include <stddef.h>

TEST_GROUP(JonesGamesaveStep);

enum
{
    JonesGamesaveStepTest_Call_EndDraw,
    JonesGamesaveStepTest_Call_Process,
    JonesGamesaveStepTest_Call_SyncToSimulation,
};

static size_t JonesGamesaveStepTest_aCalls[4];
static size_t JonesGamesaveStepTest_numCalls;
static int JonesGamesaveStepTest_processResult;

void JonesGamesaveStepTest_EndDraw(void);
void JonesGamesaveStepTest_SyncToSimulation(void);
int JonesGamesaveStepTest_Process(void);

static void JonesGamesaveStepTest_LogCall(size_t call)
{
    TEST_ASSERT_TRUE(JonesGamesaveStepTest_numCalls < STD_ARRAYLEN(JonesGamesaveStepTest_aCalls));
    JonesGamesaveStepTest_aCalls[JonesGamesaveStepTest_numCalls++] = call;
}

void JonesGamesaveStepTest_EndDraw(void)
{
    JonesGamesaveStepTest_LogCall(JonesGamesaveStepTest_Call_EndDraw);
}

void JonesGamesaveStepTest_SyncToSimulation(void)
{
    JonesGamesaveStepTest_LogCall(JonesGamesaveStepTest_Call_SyncToSimulation);
}

int JonesGamesaveStepTest_Process(void)
{
    JonesGamesaveStepTest_LogCall(JonesGamesaveStepTest_Call_Process);
    return JonesGamesaveStepTest_processResult;
}

TEST_SETUP(JonesGamesaveStep)
{
    JonesGamesaveStepTest_numCalls      = 0;
    JonesGamesaveStepTest_processResult = 0;
}

TEST_TEAR_DOWN(JonesGamesaveStep)
{
}

TEST(JonesGamesaveStep, ProcessSaveEndsDrawThenProcessesThenSyncs)
{
    TEST_ASSERT_EQUAL_INT(0, JonesGamesaveStep_ProcessSave());

    TEST_ASSERT_EQUAL_size_t(3, JonesGamesaveStepTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesGamesaveStepTest_Call_EndDraw, JonesGamesaveStepTest_aCalls[0]);
    TEST_ASSERT_EQUAL_size_t(JonesGamesaveStepTest_Call_Process, JonesGamesaveStepTest_aCalls[1]);
    TEST_ASSERT_EQUAL_size_t(JonesGamesaveStepTest_Call_SyncToSimulation, JonesGamesaveStepTest_aCalls[2]);
}

TEST(JonesGamesaveStep, ProcessFailureIsPassedThroughAndStillSyncs)
{
    JonesGamesaveStepTest_processResult = 1;

    TEST_ASSERT_EQUAL_INT(1, JonesGamesaveStep_ProcessSave());

    TEST_ASSERT_EQUAL_size_t(3, JonesGamesaveStepTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(JonesGamesaveStepTest_Call_EndDraw, JonesGamesaveStepTest_aCalls[0]);
    TEST_ASSERT_EQUAL_size_t(JonesGamesaveStepTest_Call_Process, JonesGamesaveStepTest_aCalls[1]);
    TEST_ASSERT_EQUAL_size_t(JonesGamesaveStepTest_Call_SyncToSimulation, JonesGamesaveStepTest_aCalls[2]);
}

TEST_GROUP_RUNNER(JonesGamesaveStep)
{
    RUN_TEST_CASE(JonesGamesaveStep, ProcessSaveEndsDrawThenProcessesThenSyncs);
    RUN_TEST_CASE(JonesGamesaveStep, ProcessFailureIsPassedThroughAndStillSyncs);
}
