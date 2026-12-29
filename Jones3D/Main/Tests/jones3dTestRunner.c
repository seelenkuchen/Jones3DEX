#include <unity_fixture.h>

void TEST_JonesMain_GROUP_RUNNER(void);
void TEST_JonesFixedTick_GROUP_RUNNER(void);
#ifdef JONES3D_CONTROL_SCHEMES_TEST
void TEST_JonesControlSchemes_GROUP_RUNNER(void);
#endif
#ifdef JONES3D_CONTROL_INVERT_TEST
void TEST_JonesControlInvert_GROUP_RUNNER(void);
#endif
#ifdef JONES3D_CONTROL_DEFAULTRUN_TEST
void TEST_JonesControlDefaultRun_GROUP_RUNNER(void);
#endif
#ifdef JONES3D_QUICKWHIP_KEYBOARD_TEST
void TEST_JonesQuickWhipKeyboard_GROUP_RUNNER(void);
#endif
#ifdef JONES3D_DEVICE_LOST_TEST
void TEST_JonesDeviceLostGame_GROUP_RUNNER(void);
#endif

// Altered: the JonesCapture group runs in its own executable (jonesCaptureTests, JonesCaptureTestRunner.c).
static void Jones3DTest_RunAllTests(void)
{
    TEST_JonesMain_GROUP_RUNNER();
    TEST_JonesFixedTick_GROUP_RUNNER();
#ifdef JONES3D_CONTROL_SCHEMES_TEST
    TEST_JonesControlSchemes_GROUP_RUNNER();
#endif
#ifdef JONES3D_CONTROL_INVERT_TEST
    TEST_JonesControlInvert_GROUP_RUNNER();
#endif
#ifdef JONES3D_CONTROL_DEFAULTRUN_TEST
    TEST_JonesControlDefaultRun_GROUP_RUNNER();
#endif
#ifdef JONES3D_QUICKWHIP_KEYBOARD_TEST
    TEST_JonesQuickWhipKeyboard_GROUP_RUNNER();
#endif
#ifdef JONES3D_DEVICE_LOST_TEST
    TEST_JonesDeviceLostGame_GROUP_RUNNER();
#endif
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, Jones3DTest_RunAllTests);
}
