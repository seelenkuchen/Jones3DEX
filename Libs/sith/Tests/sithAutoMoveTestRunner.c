// Added: entry point of the Auto-grab ladders and Keep pushing blocks test suite.
#include <unity_fixture.h>

#include <stdio.h>

void TEST_sithLadderGrab_GROUP_RUNNER(void);
void TEST_sithPushChain_GROUP_RUNNER(void);
void TEST_sithPushCutShort_GROUP_RUNNER(void);

#ifndef J3D_TEST_RUNNER_ENTRY
#define J3D_TEST_RUNNER_ENTRY main
#endif

static void sithAutoMoveTest_RunAll(void)
{
    RUN_TEST_GROUP(sithLadderGrab);
    RUN_TEST_GROUP(sithLadderClimbUp);
    RUN_TEST_GROUP(sithPushChain);
    RUN_TEST_GROUP(sithPushCutShort);
}

int J3D_TEST_RUNNER_ENTRY(int argc, const char* argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    return UnityMain(argc, argv, sithAutoMoveTest_RunAll);
}
