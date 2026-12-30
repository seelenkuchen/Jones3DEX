// Added: the Modern control style's virtual key layer (ADR-0029). The real bindings come from
// the shared Null stdControl, whose scripted device lets a case hold a bound key while the
// override and suppression paths are checked.
#include <unity_fixture.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <sith/Devices/sithControl.h>
#include <sith/Main/sithMain.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/Null/stdControlNull.h>

TEST_GROUP(sithControl);

static tHostServices sithControlTest_hostServices;
static size_t sithControlTest_assertCount;

static int J3DAPI sithControlTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithControlTest_Assert(const char* pCondition, const char* pFile, int line)
{
    (void)pCondition;
    (void)pFile;
    (void)line;
    ++sithControlTest_assertCount;
}

static void* J3DAPI sithControlTest_Malloc(size_t size)
{
    return malloc(size ? size : 1u);
}

static void J3DAPI sithControlTest_Free(void* pMemory)
{
    free(pMemory);
}

static void sithControlTest_ReadKey(SithControlFunction key, int keyDown)
{
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(key, keyDown));
    sithControl_ReadControls();
}

TEST_SETUP(sithControl)
{
    memset(&sithControlTest_hostServices, 0, sizeof(sithControlTest_hostServices));
    sithControlTest_hostServices.pAssert       = sithControlTest_Assert;
    sithControlTest_hostServices.pStatusPrint  = sithControlTest_Print;
    sithControlTest_hostServices.pMessagePrint = sithControlTest_Print;
    sithControlTest_hostServices.pWarningPrint = sithControlTest_Print;
    sithControlTest_hostServices.pErrorPrint   = sithControlTest_Print;
    sithControlTest_hostServices.pDebugPrint   = sithControlTest_Print;
    sithControlTest_hostServices.pMalloc       = sithControlTest_Malloc;
    sithControlTest_hostServices.pFree         = sithControlTest_Free;
    sith_g_pHS  = &sithControlTest_hostServices;
    std_g_pHS   = &sithControlTest_hostServices;
    sithControlTest_assertCount = 0;

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();

    TEST_ASSERT_EQUAL_INT(0, sithControl_Startup(0));

    // JonesControl_Startup registers every function as an axis as well as a key, so the movement
    // functions accept GetKeyAsAxis. PITCH stays axis-only for the rejection case.
    sithControl_RegisterAxisFunction(SITHCONTROL_FORWARD, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_BACK, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_TURNLEFT, SITHCONTROLFUNCTION_KEY);
    sithControl_RegisterAxisFunction(SITHCONTROL_TURNRIGHT, SITHCONTROLFUNCTION_KEY);

    TEST_ASSERT_EQUAL_INT(1, sithControl_Open());
    sithControl_BindControl(SITHCONTROL_FORWARD, STDKEY_UP, (SithControlBindFlag)0);
}

TEST_TEAR_DOWN(sithControl)
{
    sithControl_ClearKeyOverrides();

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();
    sithControl_SetModernControlStyle(J3D_QOL_VALUE(true, false));

    sith_g_pHS = NULL;
    std_g_pHS  = NULL;
}

TEST(sithControl, OverrideReportsPressEdgesAndAxes)
{
    int pressed = -1;

    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 1, 0.75f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);
    TEST_ASSERT_EQUAL_FLOAT(0.75f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_FLOAT(0.75f, sithControl_GetKeyAsAxis(SITHCONTROL_FORWARD));

    // Held over the next frame: still down, but no new press.
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 1, 0.75f);
    pressed = -1;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 0, 0.75f);
    pressed = -1;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sithControl_GetKeyAsAxis(SITHCONTROL_FORWARD));

    // Released again: the next press is a new edge.
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 1, 0.5f);
    pressed = -1;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);
    TEST_ASSERT_EQUAL_FLOAT(0.5f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
}

TEST(sithControl, OverrideWinsOverARealBinding)
{
    int pressed = 0;

    sithControlTest_ReadKey(STDKEY_UP, 1);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));

    // A released override hides a physically held real key.
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 0, 0.0f);
    pressed = 0;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    // A pressed override supplies the amount, independent of the real key.
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 1, 0.25f);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_FLOAT(0.25f, sithControl_GetKeyAsAxis(SITHCONTROL_FORWARD));

    // Clear restores the binding, and the real key is still held.
    sithControl_ClearKeyOverrides();
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));

    sithControlTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithControl, SuppressionHidesABoundPressedKey)
{
    int pressed = 0;

    sithControlTest_ReadKey(STDKEY_UP, 1);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));

    sithControl_ClearKeyOverrides();
    sithControl_SuppressKey(SITHCONTROL_FORWARD);
    pressed = 5;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sithControl_GetKeyAsAxisNormalized(SITHCONTROL_FORWARD));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sithControl_GetKeyAsAxis(SITHCONTROL_FORWARD));

    // The suppression lasts one frame; Clear brings the binding back while the key is held.
    sithControl_ClearKeyOverrides();
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));

    sithControlTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithControl, SuppressionDoesNotHideAnOverride)
{
    int pressed = 0;

    // The Modern layer suppresses the real movement keys while it drives them through overrides.
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 1, 0.6f);
    sithControl_SuppressKey(SITHCONTROL_FORWARD);

    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, &pressed));
    TEST_ASSERT_EQUAL_FLOAT(0.6f, sithControl_GetKeyAsAxis(SITHCONTROL_FORWARD));
}

TEST(sithControl, ClearDropsEveryOverrideAndSuppression)
{
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_FORWARD, 1, 1.0f);
    sithControl_SetKeyOverride(SITHCONTROL_TURNLEFT, 1, 1.0f);
    sithControl_SuppressKey(SITHCONTROL_BACK);
    sithControl_SuppressKey(SITHCONTROL_TURNRIGHT);

    sithControl_ClearKeyOverrides();

    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNLEFT, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));
}

TEST(sithControl, OutOfRangeAndAxisOnlyIdsAreIgnored)
{
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride((SithControlFunction)-1, 1, 1.0f);
    sithControl_SetKeyOverride((SithControlFunction)SITHCONTROL_MAXFUNCTIONS, 1, 1.0f);
    sithControl_SuppressKey((SithControlFunction)-1);
    sithControl_SuppressKey((SithControlFunction)SITHCONTROL_MAXFUNCTIONS);

    // An axis-only function has no key meaning, so its override is rejected.
    sithControl_SetKeyOverride(SITHCONTROL_PITCH, 1, 1.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sithControl_GetKeyAsAxis(SITHCONTROL_PITCH));
}

TEST(sithControl, ControlStyleIsPerDeviceAndModernInQolBuildsOnly)
{
#ifdef J3D_QOL_IMPROVEMENTS
    // Added: the Enhanced defaults are keyboard and mouse Modern and gamepad Modern (owner
    // decision 2026-12-26, ADR-0029). The movement translator is on in every QOL build, whatever
    // the two styles say.
    TEST_ASSERT_TRUE(sithControl_IsModernKeyboardStyle());
    TEST_ASSERT_TRUE(sithControl_IsModernGamepadStyle());
    TEST_ASSERT_TRUE(sithControl_IsModernControlStyle());
    TEST_ASSERT_TRUE(sithControl_IsModernMovementEnabled());

    sithControl_SetModernKeyboardStyle(true);
    TEST_ASSERT_TRUE(sithControl_IsModernKeyboardStyle());
    TEST_ASSERT_TRUE(sithControl_IsModernControlStyle());
    sithControl_SetModernGamepadStyle(false);
    TEST_ASSERT_FALSE(sithControl_IsModernGamepadStyle());
    TEST_ASSERT_TRUE(sithControl_IsModernControlStyle());

    sithControl_SetModernKeyboardStyle(false);
    TEST_ASSERT_FALSE(sithControl_IsModernControlStyle());
    // Both styles Classic still keeps the Enhanced translator; only Retail turns it off.
    TEST_ASSERT_TRUE(sithControl_IsModernMovementEnabled());

    // The old call sets both devices and the movement layer, for the tests and the non-QOL fallback.
    sithControl_SetModernControlStyle(true);
    TEST_ASSERT_TRUE(sithControl_IsModernKeyboardStyle());
    TEST_ASSERT_TRUE(sithControl_IsModernGamepadStyle());
    TEST_ASSERT_TRUE(sithControl_IsModernMovementEnabled());
    sithControl_SetModernControlStyle(false);
    TEST_ASSERT_FALSE(sithControl_IsModernKeyboardStyle());
    TEST_ASSERT_FALSE(sithControl_IsModernGamepadStyle());
    TEST_ASSERT_FALSE(sithControl_IsModernMovementEnabled());
#else
    TEST_ASSERT_FALSE(sithControl_IsModernKeyboardStyle());
    TEST_ASSERT_FALSE(sithControl_IsModernGamepadStyle());
    TEST_ASSERT_FALSE(sithControl_IsModernControlStyle());
    TEST_ASSERT_FALSE(sithControl_IsModernMovementEnabled());

    sithControl_SetModernKeyboardStyle(true);
    sithControl_SetModernGamepadStyle(true);
    sithControl_SetModernMovementEnabled(true);
    TEST_ASSERT_FALSE(sithControl_IsModernKeyboardStyle());
    TEST_ASSERT_FALSE(sithControl_IsModernGamepadStyle());
    TEST_ASSERT_FALSE(sithControl_IsModernMovementEnabled());
#endif
}

// Added: after a pause, an action still held from the menu reads released until it is let go once;
// held walking keeps working. Non-QOL builds keep the original reading.
TEST(sithControl, AwaitKeyReleaseHoldsActionsUntilReleased)
{
    sithControl_RegisterAxisFunction(SITHCONTROL_JUMP, SITHCONTROLFUNCTION_KEY);
    sithControl_BindControl(SITHCONTROL_JUMP, STDKEY_SPACE, (SithControlBindFlag)0);

    sithControlTest_ReadKey(STDKEY_SPACE, 1);
    sithControlTest_ReadKey(STDKEY_UP, 1);
    sithControl_AwaitKeyRelease();

    int pressed = -1;
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(0, 1), sithControl_GetKey(SITHCONTROL_JUMP, &pressed));
#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_EQUAL_INT(0, pressed);
#endif
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_FORWARD, NULL));

    // Still held on the next read: still waiting.
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(0, 1), sithControl_GetKey(SITHCONTROL_JUMP, NULL));

    // Released once, then pressed again: a normal press.
    sithControlTest_ReadKey(STDKEY_SPACE, 0);
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    sithControlTest_ReadKey(STDKEY_SPACE, 1);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_JUMP, NULL));

    sithControlTest_ReadKey(STDKEY_SPACE, 0);
    sithControlTest_ReadKey(STDKEY_UP, 0);
}

TEST(sithControl, QueuedPressIsSeenOnceByAllReadersOfOneTick)
{
    // Survives rendered frames without a tick and the player callback's clear of the virtual keys.
    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    sithControl_ClearKeyOverrides();
    sithControl_ClearKeyOverrides();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));

    sithControl_ReadControls();
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_BACK));

    int pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_JUMP, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);

    // A second reader of the same tick sees the same press, and so does a reader after the
    // Modern layer clears its per-frame keys inside the tick.
    pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_JUMP, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);

    sithControl_ClearKeyOverrides();
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_JUMP, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);

    // Gone in the next tick.
    sithControl_FinishRead();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    pressed = 7;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    sithControl_ReadControls();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    sithControl_FinishRead();
}

TEST(sithControl, QueuedQueryCoversActiveReadAndNextQueuedReplacement)
{
    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    sithControl_ReadControls();
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));

    // A newer press queued during the active read waits for the next read.
    sithControl_QueueKeyPress(SITHCONTROL_BACK);
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_BACK));
    sithControl_FinishRead();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));

    sithControl_ReadControls();
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_BACK));
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    sithControl_FinishRead();

    // The query is true for the active read even when the real bindings are muted, and drops
    // when Await, Reset or Close clear the queued press.
    sithControl_QueueKeyPress(SITHCONTROL_WEAPONTOGGLE);
    sithControl_ReadControls();
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_WEAPONTOGGLE));
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, true);
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_WEAPONTOGGLE));
    sithControl_AwaitKeyRelease();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_WEAPONTOGGLE));
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, false);
    sithControl_FinishRead();

    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    sithControl_Reset();
    sithControl_ReadControls();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    sithControl_FinishRead();

    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    TEST_ASSERT_EQUAL_INT(1, sithControl_Close());
    TEST_ASSERT_EQUAL_INT(1, sithControl_Open());
    sithControl_ReadControls();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_JUMP));
    sithControl_FinishRead();
}

TEST(sithControl, QueuedPressIsReplacedByANewerAndDroppedByResetCloseAndAwait)
{
    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    sithControl_QueueKeyPress(SITHCONTROL_BACK);
    sithControl_ReadControls();
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_BACK, NULL));
    sithControl_FinishRead();

    // Await drops it.
    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    sithControl_AwaitKeyRelease();
    sithControl_ReadControls();
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    sithControl_FinishRead();

    // Reset drops it.
    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    sithControl_Reset();
    sithControl_ReadControls();
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    sithControl_FinishRead();

    // Close drops it.
    sithControl_QueueKeyPress(SITHCONTROL_JUMP);
    TEST_ASSERT_EQUAL_INT(1, sithControl_Close());
    TEST_ASSERT_EQUAL_INT(1, sithControl_Open());
    sithControl_ReadControls();
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_JUMP, NULL));
    sithControl_FinishRead();
}

TEST(sithControl, MutedJoystickLeavesTheKeyboardBindingAlone)
{
    const size_t joyButton = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, joyButton, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, STDKEY_SPACE, (SithControlBindFlag)0);
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, true);

    // The pad button alone reads released and contributes no press count.
    sithControl_ReadControls();
    stdControl_UpdateKeyState((int)joyButton, 1, 0u);
    int pressed = 7;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);
    pressed = 7;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    // The keyboard binding still acts while the pad binding is muted.
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_SPACE, 1));
    sithControl_ReadControls();
    pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);

    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_SPACE, 0));
    sithControl_ReadControls();
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, NULL));
}

TEST(sithControl, MutedPadButtonLeavesNoLatePress)
{
    const size_t joyButton = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, joyButton, (SithControlBindFlag)0);
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, true);

    sithControl_ReadControls();
    stdControl_UpdateKeyState((int)joyButton, 1, 0u);
    int pressed = 7;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    // Unmuting before another read still keeps the old muted press count from firing.
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, false);
    pressed = 7;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    // On the next read while the button is still held it reports held, not as a new press.
    sithControl_ReadControls();
    pressed = 7;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);
}

TEST(sithControl, MutedJoystickAxisIsSkipped)
{
    const size_t aid = STDCONTROL_GET_JOYSTICK_AXIS_RX(0);
    const size_t bindingAxis = aid | STDCONTROL_AID_POSITIVE_AXIS;
    stdControl_RegisterAxis(aid, -32768, 32767, 0.0f);
    TEST_ASSERT_NOT_NULL(sithControl_BindAxis(SITHCONTROL_WEAPONTOGGLE, bindingAxis,
        (SithControlBindFlag)0));
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, true);

    sithControl_ReadControls();
    stdControl_SetAxisState(aid, 32767);
    int pressed = 7;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, false);
    pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);

    sithControl_ReadControls();
    stdControl_SetAxisState(aid, 32767);
    pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), pressed);
}

TEST(sithControl, ResetTurnsTheMuteBackOff)
{
    const size_t joyButton = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, joyButton, (SithControlBindFlag)0);
    sithControl_SetGamepadKeyMuted(SITHCONTROL_WEAPONTOGGLE, true);
    sithControl_Reset();

    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, joyButton, (SithControlBindFlag)0);
    sithControl_ReadControls();
    stdControl_UpdateKeyState((int)joyButton, 1, 0u);
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, NULL));
}

TEST(sithControl, JoystickControlBindingQuerySeesButtonsAndAxesOnly)
{
    const size_t button = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    const size_t aid    = STDCONTROL_GET_JOYSTICK_AXIS_RZ(0);
    const size_t axis   = aid | STDCONTROL_AID_POSITIVE_AXIS;
    stdControl_RegisterAxis(aid, -255, 255, 0.0f);

    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, button, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, STDKEY_SPACE, (SithControlBindFlag)0);
    TEST_ASSERT_NOT_NULL(sithControl_BindAxis(SITHCONTROL_WEAPONTOGGLE, axis,
        (SithControlBindFlag)0));

    TEST_ASSERT_TRUE(sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE, button));
    TEST_ASSERT_TRUE(sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE, axis));
    TEST_ASSERT_FALSE(sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE,
        STDCONTROL_JOYSTICK_GETBUTTON(0, 4)));
    TEST_ASSERT_FALSE(sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE, STDKEY_SPACE));
    TEST_ASSERT_FALSE(sithControl_IsJoystickControlBound(SITHCONTROL_WEAPONTOGGLE,
        aid | STDCONTROL_AID_NEGATIVE_AXIS));
    TEST_ASSERT_FALSE(sithControl_IsJoystickControlBound(SITHCONTROL_JUMP, button));
}

TEST(sithControl, KeyboardKeyBindingQuerySeesOnlyKeyboardBindings)
{
    const size_t button = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    const size_t aid    = STDCONTROL_GET_JOYSTICK_AXIS_RX(0);
    const size_t axis   = aid | STDCONTROL_AID_POSITIVE_AXIS;
    stdControl_RegisterAxis(aid, -32768, 32767, 0.0f);

    // The setup already bound FORWARD to Up.
    TEST_ASSERT_TRUE(sithControl_IsKeyboardKeyBound(STDKEY_UP));
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDKEY_Q));

    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, STDKEY_Q, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, button, (SithControlBindFlag)0);
    TEST_ASSERT_NOT_NULL(sithControl_BindAxis(SITHCONTROL_WEAPONTOGGLE, axis,
        (SithControlBindFlag)0));
    TEST_ASSERT_TRUE(sithControl_IsKeyboardKeyBound(STDKEY_Q));

    // The bound action still reads its keyboard key.
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_Q, 1));
    sithControl_ReadControls();
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, NULL));

    // Joystick controls and non-keyboard ids are not keyboard key bindings.
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(button));
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(axis));
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDCONTROL_KID_MOUSE_LBUTTON));
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound(STDCONTROL_MAX_KEYBOARD_BUTTONS));
    TEST_ASSERT_FALSE(sithControl_IsKeyboardKeyBound((size_t)-1));
}


static void sithControlTest_SetDeviceInput(int device, size_t joyButton, int bDown)
{
    if ( device == SITHCONTROL_DEVICE_KEYBOARD )
    {
        TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_SPACE, bDown));
    }
    else if ( device == SITHCONTROL_DEVICE_MOUSE )
    {
        TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDCONTROL_KID_MOUSE_LBUTTON, bDown));
    }

    sithControl_ReadControls();
    if ( device == SITHCONTROL_DEVICE_GAMEPAD )
    {
        stdControl_UpdateKeyState((int)joyButton, bDown, 0u);
    }
}

TEST(sithControl, DeviceMutesSkipOnlyTheirOwnDevice)
{
    const size_t joyButton = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableMouse(1));
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, STDKEY_SPACE, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, STDCONTROL_KID_MOUSE_LBUTTON,
        (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, joyButton, (SithControlBindFlag)0);

    for ( int mutedDevice = 0; mutedDevice < 3; ++mutedDevice )
    {
        for ( int device = 0; device < 3; ++device )
        {
            sithControl_SetDeviceKeyMuted(SITHCONTROL_WEAPONTOGGLE,
                (SithControlDevice)device, device == mutedDevice);
        }

        for ( int device = 0; device < 3; ++device )
        {
            int pressed = 7;
            sithControlTest_SetDeviceInput(device, joyButton, 1);
            const int expected = device == mutedDevice ? 0 : 1;
            TEST_ASSERT_EQUAL_INT(expected,
                sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
            TEST_ASSERT_EQUAL_INT(expected, pressed);
            sithControlTest_SetDeviceInput(device, joyButton, 0);
            TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, NULL));
        }
    }

    // A muted press earlier in the read adds no press count after the mute is lifted.
    sithControl_SetDeviceKeyMuted(SITHCONTROL_WEAPONTOGGLE, SITHCONTROL_DEVICE_KEYBOARD, true);
    sithControl_SetDeviceKeyMuted(SITHCONTROL_WEAPONTOGGLE, SITHCONTROL_DEVICE_MOUSE, false);
    sithControl_SetDeviceKeyMuted(SITHCONTROL_WEAPONTOGGLE, SITHCONTROL_DEVICE_GAMEPAD, false);
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_SPACE, 1));
    sithControl_ReadControls();
    int pressed = 7;
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);
    sithControl_SetDeviceKeyMuted(SITHCONTROL_WEAPONTOGGLE, SITHCONTROL_DEVICE_KEYBOARD, false);
    pressed = 7;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(0, pressed);
    sithControlTest_SetDeviceInput(SITHCONTROL_DEVICE_KEYBOARD, joyButton, 0);
    stdControl_EnableMouse(0);
}

TEST(sithControl, QueuedPressPassesThroughADeviceMuteAndResetClearsEveryMute)
{
    const size_t joyButton = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableMouse(1));
    const size_t inputKeys[3] = { joyButton, STDKEY_SPACE, STDCONTROL_KID_MOUSE_LBUTTON };

    for ( int device = 0; device < 3; ++device )
    {
        sithControl_SetDeviceKeyMuted(SITHCONTROL_WEAPONTOGGLE,
            (SithControlDevice)device, true);
    }
    sithControl_QueueKeyPress(SITHCONTROL_WEAPONTOGGLE);
    sithControl_ReadControls();
    int pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);
    sithControl_FinishRead();

    // Reset clears the mutes of every device.
    sithControl_Reset();
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableMouse(1));
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, inputKeys[0], (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, inputKeys[1], (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_WEAPONTOGGLE, inputKeys[2], (SithControlBindFlag)0);
    for ( int device = 0; device < 3; ++device )
    {
        sithControlTest_SetDeviceInput(device, joyButton, 1);
        TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, NULL));
        sithControlTest_SetDeviceInput(device, joyButton, 0);
        TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_WEAPONTOGGLE, NULL));
    }
    stdControl_EnableMouse(0);
}

TEST(sithControl, MouseMuteLeavesTheFPromptAlone)
{
    TEST_ASSERT_EQUAL_INT(1, stdControl_EnableMouse(1));
    sithControl_BindControl(SITHCONTROL_TARGETLOCK, STDKEY_F, (SithControlBindFlag)0);
    sithControl_BindControl(SITHCONTROL_TARGETLOCK, STDCONTROL_KID_MOUSE_RBUTTON,
        (SithControlBindFlag)0);
    sithControl_SetDeviceKeyMuted(SITHCONTROL_TARGETLOCK, SITHCONTROL_DEVICE_MOUSE, true);

    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDCONTROL_KID_MOUSE_RBUTTON, 1));
    sithControl_ReadControls();
    TEST_ASSERT_EQUAL_INT(0, sithControl_GetKey(SITHCONTROL_TARGETLOCK, NULL));
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDCONTROL_KID_MOUSE_RBUTTON, 0));
    sithControl_ReadControls();

    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_F, 1));
    sithControl_ReadControls();
    int pressed = 0;
    TEST_ASSERT_EQUAL_INT(1, sithControl_GetKey(SITHCONTROL_TARGETLOCK, &pressed));
    TEST_ASSERT_EQUAL_INT(1, pressed);
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_F, 0));
    sithControl_ReadControls();
    stdControl_EnableMouse(0);
}

TEST_GROUP_RUNNER(sithControl)
{
    RUN_TEST_CASE(sithControl, OverrideReportsPressEdgesAndAxes);
    RUN_TEST_CASE(sithControl, OverrideWinsOverARealBinding);
    RUN_TEST_CASE(sithControl, SuppressionHidesABoundPressedKey);
    RUN_TEST_CASE(sithControl, SuppressionDoesNotHideAnOverride);
    RUN_TEST_CASE(sithControl, ClearDropsEveryOverrideAndSuppression);
    RUN_TEST_CASE(sithControl, OutOfRangeAndAxisOnlyIdsAreIgnored);
    RUN_TEST_CASE(sithControl, ControlStyleIsPerDeviceAndModernInQolBuildsOnly);
    RUN_TEST_CASE(sithControl, AwaitKeyReleaseHoldsActionsUntilReleased);
    RUN_TEST_CASE(sithControl, QueuedPressIsSeenOnceByAllReadersOfOneTick);
    RUN_TEST_CASE(sithControl, QueuedQueryCoversActiveReadAndNextQueuedReplacement);
    RUN_TEST_CASE(sithControl, QueuedPressIsReplacedByANewerAndDroppedByResetCloseAndAwait);
    RUN_TEST_CASE(sithControl, MutedJoystickLeavesTheKeyboardBindingAlone);
    RUN_TEST_CASE(sithControl, MutedPadButtonLeavesNoLatePress);
    RUN_TEST_CASE(sithControl, MutedJoystickAxisIsSkipped);
    RUN_TEST_CASE(sithControl, ResetTurnsTheMuteBackOff);
    RUN_TEST_CASE(sithControl, JoystickControlBindingQuerySeesButtonsAndAxesOnly);
    RUN_TEST_CASE(sithControl, KeyboardKeyBindingQuerySeesOnlyKeyboardBindings);
    RUN_TEST_CASE(sithControl, DeviceMutesSkipOnlyTheirOwnDevice);
    RUN_TEST_CASE(sithControl, QueuedPressPassesThroughADeviceMuteAndResetClearsEveryMute);
    RUN_TEST_CASE(sithControl, MouseMuteLeavesTheFPromptAlone);
}
