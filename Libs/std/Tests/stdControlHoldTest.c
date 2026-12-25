// Added: stdControl's axis hold for the weapon wheel: every axis reader gives 0 for a held axis
// on both axes of every joystick slot, releasing returns the live value, and nothing held leaves
// every read unchanged. Runs on the Null column with the Null scripted device side.
#include <unity_fixture.h>

#include <stdint.h>

#include <std/General/stdUtil.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdPlatform.h>
#include <std/Null/stdControlNull.h>

#include "stdGeneralTest.h"

void stdControl_TestResetInputState(void);
static void stdControlHoldTest_OpenNullControls(void);

TEST_GROUP(stdControlHold);

TEST_SETUP(stdControlHold)
{
    StdGeneralTest_Startup();
    stdControl_Close();
    stdControl_Shutdown();
    // Clear the axis table so one case's registrations cannot leak into the next.
    stdControl_Startup(0);
    stdControl_Shutdown();
    stdControl_QueueKeyEvent(STDKEY_F15, 0);
    stdControl_TestResetInputState();
    stdControl_Reset();
    stdControl_EnableMouse(0);
    stdControl_EnableMouseSensitivity(0);
}

TEST_TEAR_DOWN(stdControlHold)
{
    stdControl_Close();
    stdControl_Shutdown();
    stdControl_QueueKeyEvent(STDKEY_F15, 0);
    stdControl_TestResetInputState();
    stdControl_Reset();
    stdControl_EnableMouse(0);
    stdControl_EnableMouseSensitivity(0);
    StdGeneralTest_Shutdown();
}

static void stdControlHoldTest_OpenNullControls(void)
{
    TEST_ASSERT_EQUAL_INT(0, stdControl_Startup(0));
    TEST_ASSERT_EQUAL_INT(0, stdControl_Open());
    TEST_ASSERT_TRUE(stdControl_IsOpen());
}

static void stdControlHoldTest_RegisterJoystickAxes(size_t joyNum, int min, int max)
{
    for ( size_t axisIndex = 0u; axisIndex < STDCONTROL_JOYSTICK_NUMAXES; ++axisIndex )
    {
        const size_t aid = STDCONTROL_GET_JOYSTICK_AXIS(joyNum, axisIndex);
        stdControl_RegisterAxis(aid, min, max, 0.0f);
        TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)aid));
    }
}

TEST(stdControlHold, HoldsBothAxesForEveryReadAndLeavesOtherAxes)
{
    stdControlHoldTest_OpenNullControls();
    for ( size_t joyNum = 0u; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        stdControlHoldTest_RegisterJoystickAxes(joyNum, -100, 100);
        stdControl_SetAxisState(STDCONTROL_GET_JOYSTICK_AXIS_X(joyNum), 80);
        stdControl_SetAxisState(STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum), -70);
        stdControl_SetAxisState(STDCONTROL_GET_JOYSTICK_AXIS_Z(joyNum), 60);
        stdControl_SetAxisState(STDCONTROL_GET_JOYSTICK_AXIS_RX(joyNum), 50);
        stdControl_SetAxisState(STDCONTROL_GET_JOYSTICK_AXIS_RY(joyNum), -40);
        stdControl_SetAxisState(STDCONTROL_GET_JOYSTICK_AXIS_RZ(joyNum), 30);
    }
    TEST_ASSERT_EQUAL_INT(0, stdControl_SetActivation(1));

    for ( size_t joyNum = 0u; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        stdControl_SetAxisHeld(STDCONTROL_GET_JOYSTICK_AXIS_X(joyNum), true);
        stdControl_SetAxisHeld(STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum), true);
    }

    for ( size_t joyNum = 0u; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(joyNum);
        const size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum);

        TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisX));
        TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisY));
        TEST_ASSERT_EQUAL_INT(0, stdControl_ReadAxisRaw(axisX));
        TEST_ASSERT_EQUAL_INT(0, stdControl_ReadAxisRaw(axisY));

        int pressed = 4;
        TEST_ASSERT_EQUAL_INT(0, stdControl_ReadAxisAsKey(
            axisX | STDCONTROL_AID_LOW_SENSITIVITY | STDCONTROL_AID_POSITIVE_AXIS,
            &pressed));
        TEST_ASSERT_EQUAL_INT(4, pressed);
        TEST_ASSERT_EQUAL_INT(0, stdControl_ReadAxisAsKeyEx(
            axisY | STDCONTROL_AID_NEGATIVE_AXIS, &pressed, 0.2f));
        TEST_ASSERT_EQUAL_INT(4, pressed);
        TEST_ASSERT_EQUAL_INT(0, stdControl_ReadAxisAsKey(axisX, &pressed));
        TEST_ASSERT_EQUAL_INT(4, pressed);

        // The other axes, including the camera's right stick, keep their live values.
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.6f,
            stdControl_ReadAxis(STDCONTROL_GET_JOYSTICK_AXIS_Z(joyNum)));
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f,
            stdControl_ReadAxis(STDCONTROL_GET_JOYSTICK_AXIS_RX(joyNum)));
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, -0.4f,
            stdControl_ReadAxis(STDCONTROL_GET_JOYSTICK_AXIS_RY(joyNum)));
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.3f,
            stdControl_ReadAxis(STDCONTROL_GET_JOYSTICK_AXIS_RZ(joyNum)));
        TEST_ASSERT_EQUAL_INT(50, stdControl_ReadAxisRaw(
            STDCONTROL_GET_JOYSTICK_AXIS_RX(joyNum)));
        TEST_ASSERT_EQUAL_INT(-40, stdControl_ReadAxisRaw(
            STDCONTROL_GET_JOYSTICK_AXIS_RY(joyNum)));
    }

    // Releasing X returns its live value while Y stays held.
    for ( size_t joyNum = 0u; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        stdControl_SetAxisHeld(STDCONTROL_GET_JOYSTICK_AXIS_X(joyNum), false);
    }
    for ( size_t joyNum = 0u; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(joyNum);
        const size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum);

        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));
        TEST_ASSERT_EQUAL_INT(80, stdControl_ReadAxisRaw(axisX));
        TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisY));

        int pressed = 0;
        TEST_ASSERT_EQUAL_INT(1, stdControl_ReadAxisAsKey(
            axisX | STDCONTROL_AID_LOW_SENSITIVITY | STDCONTROL_AID_POSITIVE_AXIS,
            &pressed));
        TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), pressed);
    }

    // Releasing Y returns its live value too.
    for ( size_t joyNum = 0u; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        stdControl_SetAxisHeld(STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum), false);
    }
    for ( size_t joyNum = 0u; joyNum < STDCONTROL_MAX_JOYSTICK_DEVICES; ++joyNum )
    {
        const size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(joyNum);
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, -0.7f, stdControl_ReadAxis(axisY));
        TEST_ASSERT_EQUAL_INT(-70, stdControl_ReadAxisRaw(axisY));

        int pressed = 0;
        TEST_ASSERT_EQUAL_INT(1, stdControl_ReadAxisAsKeyEx(
            axisY | STDCONTROL_AID_NEGATIVE_AXIS, &pressed, 0.2f));
        TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), pressed);
    }
}

TEST(stdControlHold, FlaggedAxisIdHoldsTheBaseAxis)
{
    stdControlHoldTest_OpenNullControls();
    const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0u);
    stdControl_RegisterAxis(axisX, -100, 100, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisX));
    TEST_ASSERT_EQUAL_INT(0, stdControl_SetActivation(1));
    stdControl_SetAxisState(axisX, 80);

    stdControl_SetAxisHeld(axisX | STDCONTROL_AID_LOW_SENSITIVITY
        | STDCONTROL_AID_POSITIVE_AXIS, true);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisX));
    TEST_ASSERT_EQUAL_INT(0, stdControl_ReadAxisRaw(axisX));

    stdControl_SetAxisHeld(axisX, false);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));
    TEST_ASSERT_EQUAL_INT(80, stdControl_ReadAxisRaw(axisX));
}

TEST(stdControlHold, NothingHeldAndSettingFalseLeaveEveryReadUnchanged)
{
    stdControlHoldTest_OpenNullControls();
    const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0u);
    const size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(0u);
    stdControl_RegisterAxis(axisX, -100, 100, 0.0f);
    stdControl_RegisterAxis(axisY, -100, 100, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisX));
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisY));
    TEST_ASSERT_EQUAL_INT(0, stdControl_SetActivation(1));
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_W, 1));
    stdControl_ReadControls();
    stdControl_SetAxisState(axisX, 80);
    stdControl_SetAxisState(axisY, -70);

    // Nothing held: every read gives exactly what it does today.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -0.7f, stdControl_ReadAxis(axisY));
    TEST_ASSERT_EQUAL_INT(80, stdControl_ReadAxisRaw(axisX));
    TEST_ASSERT_EQUAL_INT(-70, stdControl_ReadAxisRaw(axisY));
    int pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, stdControl_ReadAxisAsKey(axisX, &pressed));
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), pressed);
    TEST_ASSERT_EQUAL_INT(1, stdControl_ReadKey(STDKEY_W, NULL));

    // Setting false is the same as leaving it off.
    stdControl_SetAxisHeld(axisX, false);
    stdControl_SetAxisHeld(axisY, false);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -0.7f, stdControl_ReadAxis(axisY));
    TEST_ASSERT_EQUAL_INT(80, stdControl_ReadAxisRaw(axisX));
    TEST_ASSERT_EQUAL_INT(-70, stdControl_ReadAxisRaw(axisY));
    pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, stdControl_ReadAxisAsKey(axisX, &pressed));
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), pressed);
    TEST_ASSERT_EQUAL_INT(1, stdControl_ReadKey(STDKEY_W, NULL));
}

TEST(stdControlHold, HoldingStickLeavesKeyboardKeysUnchanged)
{
    stdControlHoldTest_OpenNullControls();
    const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0u);
    const size_t axisY = STDCONTROL_GET_JOYSTICK_AXIS_Y(0u);
    stdControl_RegisterAxis(axisX, -100, 100, 0.0f);
    stdControl_RegisterAxis(axisY, -100, 100, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisX));
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisY));
    TEST_ASSERT_EQUAL_INT(0, stdControl_SetActivation(1));
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_W, 1));
    stdControl_ReadControls();
    stdControl_SetAxisState(axisX, 80);
    stdControl_SetAxisState(axisY, -70);
    TEST_ASSERT_EQUAL_INT(1, stdControl_ReadKey(STDKEY_W, NULL));

    stdControl_SetAxisHeld(axisX, true);
    stdControl_SetAxisHeld(axisY, true);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisX));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisY));
    TEST_ASSERT_EQUAL_INT(1, stdControl_ReadKey(STDKEY_W, NULL));
}

TEST(stdControlHold, HoldIsClearedByOpenCloseAndReset)
{
    stdControlHoldTest_OpenNullControls();
    const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0u);
    stdControl_RegisterAxis(axisX, -100, 100, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisX));
    TEST_ASSERT_EQUAL_INT(0, stdControl_SetActivation(1));
    stdControl_SetAxisState(axisX, 80);

    // Opening clears a hold set before it.
    stdControl_SetAxisHeld(axisX, true);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisX));
    TEST_ASSERT_EQUAL_INT(0, stdControl_Open());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));
    TEST_ASSERT_EQUAL_INT(80, stdControl_ReadAxisRaw(axisX));

    // Reset clears the hold (and disables the axis, so enable it again).
    stdControl_SetAxisHeld(axisX, true);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisX));
    stdControl_Reset();
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisX));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));

    // Closing and reopening clears the hold.
    stdControl_SetAxisHeld(axisX, true);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, stdControl_ReadAxis(axisX));
    stdControl_Close();
    TEST_ASSERT_EQUAL_INT(0, stdControl_Open());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));
}

TEST(stdControlHold, OutOfRangeAxisIsIgnored)
{
    stdControlHoldTest_OpenNullControls();
    const size_t axisX = STDCONTROL_GET_JOYSTICK_AXIS_X(0u);
    stdControl_RegisterAxis(axisX, -100, 100, 0.0f);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableAxis((int)axisX));
    TEST_ASSERT_EQUAL_INT(0, stdControl_SetActivation(1));
    stdControl_SetAxisState(axisX, 80);

    stdControl_SetAxisHeld(STDCONTROL_MAX_AXES, true);
    stdControl_SetAxisHeld((size_t)-1, true);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.8f, stdControl_ReadAxis(axisX));
}

TEST_GROUP_RUNNER(stdControlHold)
{
    RUN_TEST_CASE(stdControlHold, HoldsBothAxesForEveryReadAndLeavesOtherAxes);
    RUN_TEST_CASE(stdControlHold, FlaggedAxisIdHoldsTheBaseAxis);
    RUN_TEST_CASE(stdControlHold, NothingHeldAndSettingFalseLeaveEveryReadUnchanged);
    RUN_TEST_CASE(stdControlHold, HoldingStickLeavesKeyboardKeysUnchanged);
    RUN_TEST_CASE(stdControlHold, HoldIsClearedByOpenCloseAndReset);
    RUN_TEST_CASE(stdControlHold, OutOfRangeAxisIsIgnored);
}
