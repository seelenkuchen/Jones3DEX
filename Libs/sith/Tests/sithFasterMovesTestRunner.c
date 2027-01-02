// Added: entry point of the Faster moves test suite.
#include <unity_fixture.h>

#include <stdio.h>

#ifndef J3D_TEST_RUNNER_ENTRY
#define J3D_TEST_RUNNER_ENTRY main
#endif

static void sithFasterMovesTest_RunAll(void)
{
    RUN_TEST_GROUP(sithFastMount);
    RUN_TEST_GROUP(sithCrouchTurn);
    RUN_TEST_GROUP(sithLedgeStep);
}

int J3D_TEST_RUNNER_ENTRY(int argc, const char* argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    return UnityMain(argc, argv, sithFasterMovesTest_RunAll);
}
