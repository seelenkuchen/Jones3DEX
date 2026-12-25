// Added: entry point of the HUD quick-select getter suite (sithQuickSelectTest.c).
#include <unity_fixture.h>

#include <stdio.h>

void TEST_sithQuickSelect_GROUP_RUNNER(void);

static void SithQuickSelectTest_RunAllTests(void)
{
    TEST_sithQuickSelect_GROUP_RUNNER();
}

int main(int argc, const char* argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    return UnityMain(argc, argv, SithQuickSelectTest_RunAllTests);
}
