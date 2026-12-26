#include <unity_fixture.h>

void TEST_JonesGamesaveStepFixedTick_GROUP_RUNNER(void);

static void JonesGamesaveStepFixedTickTest_RunAllTests(void)
{
    TEST_JonesGamesaveStepFixedTick_GROUP_RUNNER();
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesGamesaveStepFixedTickTest_RunAllTests);
}
