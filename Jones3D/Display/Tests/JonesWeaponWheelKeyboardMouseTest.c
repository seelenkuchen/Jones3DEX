// Added: the mouse actions beside the keyboard weapon wheel and the reset mutes: the right
// button sets and unsets the healing item only on the healing page, the mouse TARGETLOCK binding
// is muted while the wheel is open and until the button is released, a button held before the
// wheel opened keeps the running lock, F is not muted, a pad-opened wheel ignores mouse wheel
// and right-button input, and every reset clears every mute.
#include <unity_fixture.h>

#include "JonesWeaponWheelKeyboardTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithHealthChoice.h>

#include <math.h>
#include <string.h>

#define MOUSE_TEST_PI 3.14159265358979323846f

TEST_GROUP(JonesWeaponWheelKeyboardMouse);

static void MouseTest_Setup(void)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    sithHealthChoice_Reset();
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_ClearRecording();
}

static void MouseTest_OpenWithQ(uint32_t msecOpen)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen - JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
}

static void MouseTest_OpenWithHealth(uint32_t msecOpen)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen - JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
}

static void MouseTest_ReleaseHealth(uint32_t msecNow)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecNow;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = false;
    JonesWeaponWheelKeyboardTest_StepAll();
}

static void MouseTest_PointAtHealingPlace(int place)
{
    const float radians = (float)place * (360.0f / (float)JONESHEALTHPAGE_NUMPLACES)
        * MOUSE_TEST_PI / 180.0f;
    JonesWeaponWheelKeyboardTest_mouseDeltaX = sinf(radians) * 160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = cosf(radians) * 160.0;
}

static void MouseTest_SetButton(bool bDown, uint32_t msecNow)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecNow;
    JonesWeaponWheelKeyboardTest_bSetButtonHeld = bDown;
    JonesWeaponWheelKeyboardTest_StepAll();
}

static bool MouseTest_AnyMuteLeft(void)
{
    for ( size_t key = 0; key < SITHCONTROL_MAXFUNCTIONS; ++key )
    {
        if ( JonesWeaponWheelKeyboardTest_aMuted[key] )
        {
            return true;
        }
        for ( size_t device = 0; device < SITHCONTROL_DEVICE_COUNT; ++device )
        {
            if ( JonesWeaponWheelKeyboardTest_aDeviceMuted[device][key] )
            {
                return true;
            }
        }
    }
    return false;
}

TEST_SETUP(JonesWeaponWheelKeyboardMouse)
{
    JonesWeaponWheelKeyboardTest_bConfigStarted    = false;
    JonesWeaponWheelKeyboardTest_bConfigEnabled    = true;
    JonesWeaponWheelKeyboardTest_bConfigSlowMotion = true;
}

TEST_TEAR_DOWN(JonesWeaponWheelKeyboardMouse)
{
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    sithHealthChoice_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesWeaponWheelKeyboardMouse, RightClickSetsUnsetsAndDoesNothingOnTheWeaponPage)
{
    MouseTest_Setup();
    MouseTest_OpenWithHealth(1200u);
    MouseTest_PointAtHealingPlace(1); // 49 small health pack
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_EQUAL_INT(1, JonesHealthChoiceGame_GetSnapshot()->pointedPlace);

    MouseTest_SetButton(true, 1220u);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    MouseTest_SetButton(false, 1225u);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());

    // A second click on the already set item returns to automatic.
    MouseTest_SetButton(true, 1230u);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    MouseTest_SetButton(false, 1235u);

    // Set once more, then release the Health key: the set suppresses the use.
    MouseTest_SetButton(true, 1240u);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_Get());
    MouseTest_SetButton(false, 1245u);
    MouseTest_ReleaseHealth(1250u);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // On the weapon page the right button sets nothing and shows no page.
    MouseTest_Setup();
    MouseTest_OpenWithQ(1200u);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    MouseTest_SetButton(true, 1210u);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_TARGETLOCK]);
    MouseTest_SetButton(false, 1215u);
    JonesWeaponWheelKeyboardTest_bQHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

TEST(JonesWeaponWheelKeyboardMouse, TargetLockMuteOutlivesTheWheelAndHeldBeforeKeepsIt)
{
    MouseTest_Setup();
    MouseTest_OpenWithHealth(1200u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_TARGETLOCK]);

    // The right button is still held when the wheel closes: mute stays until released.
    MouseTest_SetButton(true, 1210u);
    MouseTest_ReleaseHealth(1220u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);
    MouseTest_SetButton(false, 1230u);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);

    // A button already held when the wheel opens keeps the running target lock (no mute until
    // it was released once).
    MouseTest_Setup();
    MouseTest_SetButton(true, 1000u);
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);
    MouseTest_SetButton(false, 1210u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);
}

TEST(JonesWeaponWheelKeyboardMouse, PadWheelIgnoresMouseWheelAndRightButton)
{
    MouseTest_Setup();
    JonesWeaponWheelKeyboardTest_bModernGamepad = true;
    JonesWeaponWheelKeyboardTest_numJoysticks = 1;
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_ClearRecording();

    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bPadHeld = true;
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsOpenedByPad());
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());

    JonesWeaponWheelKeyboardTest_pageSteps = 4;
    JonesWeaponWheelKeyboardTest_bSetButtonHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsOpenedByPad());
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_Get());
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);

    JonesWeaponWheelKeyboardTest_bSetButtonHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_bPadHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
}

TEST(JonesWeaponWheelKeyboardMouse, ResetInEveryStateClearsEveryMute)
{
    for ( int scenario = 0; scenario < 4; ++scenario )
    {
        MouseTest_Setup();

        if ( scenario == 0 )
        {
            MouseTest_OpenWithQ(1200u);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
                SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
                SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);
        }
        else if ( scenario == 1 )
        {
            MouseTest_OpenWithHealth(1200u);
            MouseTest_SetButton(true, 1210u);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
                SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
                SITHCONTROL_DEVICE_MOUSE][SITHCONTROL_TARGETLOCK]);
        }
        else if ( scenario == 2 )
        {
            JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
            JonesWeaponWheelKeyboardTest_msecNow = 1000u;
            JonesWeaponWheelKeyboardTest_StepAll();
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
                SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
        }
        else
        {
            JonesWeaponWheelKeyboardTest_bModernGamepad = true;
            JonesWeaponWheelKeyboardTest_numJoysticks = 1;
            JonesWeaponWheelKeyboardTest_msecNow = 1010u;
            JonesWeaponWheelKeyboardTest_StepAll();
            JonesWeaponWheelKeyboardTest_msecNow = 1020u;
            JonesWeaponWheelKeyboardTest_bPadHeld = true;
            JonesWeaponWheelKeyboardTest_StepAll();
            JonesWeaponWheelKeyboardTest_msecNow = 1220u;
            JonesWeaponWheelKeyboardTest_StepAll();
            TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_HEALTH]);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_LIGHTERTOGGLE]);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_PREVWEAPON]);
            TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_NEXTWEAPON]);
        }

        JonesWeaponWheelGame_Reset();
        TEST_ASSERT_FALSE(MouseTest_AnyMuteLeft());
    }
}

#else

TEST(JonesWeaponWheelKeyboardMouse, NonQolBuildLeavesEveryMuteOff)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    JonesWeaponWheelKeyboardTest_bSetButtonHeld = true;
    JonesWeaponWheelKeyboardTest_pageSteps = 2;
    JonesWeaponWheelKeyboardTest_StepAll();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_StepAll();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_FALSE(MouseTest_AnyMuteLeft());
    JonesWeaponWheelGame_Reset();
    TEST_ASSERT_FALSE(MouseTest_AnyMuteLeft());
}

#endif

TEST_GROUP_RUNNER(JonesWeaponWheelKeyboardMouse)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesWeaponWheelKeyboardMouse,
        RightClickSetsUnsetsAndDoesNothingOnTheWeaponPage);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardMouse,
        TargetLockMuteOutlivesTheWheelAndHeldBeforeKeepsIt);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardMouse, PadWheelIgnoresMouseWheelAndRightButton);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardMouse, ResetInEveryStateClearsEveryMute);
#else
    RUN_TEST_CASE(JonesWeaponWheelKeyboardMouse, NonQolBuildLeavesEveryMuteOff);
#endif
}

static void JonesWeaponWheelKeyboardMouseTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelKeyboardMouse);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelKeyboardMouseTest_RunAllTests);
}
