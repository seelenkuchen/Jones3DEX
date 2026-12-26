#include <unity_fixture.h>

void TEST_JonesGamesaveStep_GROUP_RUNNER(void);

static void JonesGamesaveStepTest_RunAllTests(void)
{
    TEST_JonesGamesaveStep_GROUP_RUNNER();
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesGamesaveStepTest_RunAllTests);
}
