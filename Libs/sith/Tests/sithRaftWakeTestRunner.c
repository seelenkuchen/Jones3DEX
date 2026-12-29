// Added: entry point of the raft wake sprite suite (sithRaftWakeTest.c).
#include <unity_fixture.h>

#include <stdio.h>

void TEST_sithRaftWake_GROUP_RUNNER(void);

static void sithRaftWakeTest_RunAllTests(void)
{
    TEST_sithRaftWake_GROUP_RUNNER();
}

int main(int argc, const char* argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    return UnityMain(argc, argv, sithRaftWakeTest_RunAllTests);
}
