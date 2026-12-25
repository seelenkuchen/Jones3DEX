// Added: entry point of the easier-moves test suite (sithMoveAssistTest.c).
#include <unity_fixture.h>

#include <stdio.h>

void TEST_sithMoveAssist_GROUP_RUNNER(void);

#ifndef J3D_TEST_RUNNER_ENTRY
#define J3D_TEST_RUNNER_ENTRY main
#endif

int J3D_TEST_RUNNER_ENTRY(int argc, const char* argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    return UnityMain(argc, argv, TEST_sithMoveAssist_GROUP_RUNNER);
}
