#include <unity_fixture.h>

#include <stdio.h>

void TEST_sithModernCameraHold_GROUP_RUNNER(void);

static void SithModernCameraHoldTest_RunAllTests(void)
{
    TEST_sithModernCameraHold_GROUP_RUNNER();
}

int main(int argc, const char* argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    return UnityMain(argc, argv, SithModernCameraHoldTest_RunAllTests);
}
