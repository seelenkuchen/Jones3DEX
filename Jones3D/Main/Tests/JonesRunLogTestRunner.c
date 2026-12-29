#include <unity_fixture.h>

void TEST_JonesRunLog_GROUP_RUNNER(void);
void TEST_JonesRunLogFilter_GROUP_RUNNER(void);

static void JonesRunLogTest_RunAllTests(void)
{
    TEST_JonesRunLogFilter_GROUP_RUNNER();
    TEST_JonesRunLog_GROUP_RUNNER();
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesRunLogTest_RunAllTests);
}
