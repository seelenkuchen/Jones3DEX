// Added: the weapon wheel on Modern keyboard and mouse: Q hold opens after 200 ms, the mouse
// pointer points it, Q bound to an action leaves it alone, classic keyboard does nothing, classic
// pad still draws on press, one device owns a press, and the camera look is held while open and
// for 100 ms after closing. The game connection, owner, pointer and state machine are compiled
// with the shared stubs in JonesWeaponWheelKeyboardTestSupport; the Q tap tests are in
// JonesWeaponWheelKeyboardTapTest.
#include <unity_fixture.h>

#include "JonesWeaponWheelKeyboardTestSupport.h"

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithModernCamera.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithWeapon.h>

#include <std/General/stdConfig.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>

#include <math.h>
#include <string.h>

TEST_GROUP(JonesWeaponWheelKeyboard);

TEST_SETUP(JonesWeaponWheelKeyboard)
{
    JonesWeaponWheelKeyboardTest_bConfigStarted    = false;
    JonesWeaponWheelKeyboardTest_bConfigEnabled    = true;
    JonesWeaponWheelKeyboardTest_bConfigSlowMotion = true;
}

TEST_TEAR_DOWN(JonesWeaponWheelKeyboard)
{
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
    JonesConsole_g_bVisible         = 0;
    jonesCog_g_bShowHealthHUD       = 1;
    sithTime_g_secGameTime          = 0.0f;
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesWeaponWheelKeyboard, HoldPointsSeveralDirectionsAndReleasePicks)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsPadActive());

    // Motion while Q is held before the wheel opens does not count.
    JonesWeaponWheelKeyboardTest_msecNow      = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld       = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 160.0;
    JonesWeaponWheelKeyboardTest_msecNow      = 1199u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 0.0;
    JonesWeaponWheelKeyboardTest_msecNow      = 1200u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_AnyAxisHeld());
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numTimeScaleCalls);

    // Next frame 80 units reach the threshold.
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Pointer at (1, 0): right, place 3.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = -80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Pointer at (0, -1): down, place 6.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = -160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = -160.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(6, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Pointer at (-1, 0): left, place 9.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = -160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 160.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1240u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(9, JonesWeaponWheelGame_GetState()->pointedPlace);

    JonesWeaponWheelKeyboardTest_ReleaseQ(1250u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT11,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, QBoundToAnActionLeavesTheWheelOff)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bQBound = true;

    // The Health key part is still active even though Q's part needs Q unbound.
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsHealthKeyActive());
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1310u);

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
}

TEST(JonesWeaponWheelKeyboard, ClassicKeyboardStyleDoesNothing)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1310u);

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
}

TEST(JonesWeaponWheelKeyboard, ClassicPadStillDrawsOnPressUnmuted)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad  = false;
    JonesWeaponWheelKeyboardTest_bModernKeyboard = true;
    JonesWeaponWheelKeyboardTest_numJoysticks    = 1;

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsPadActive());
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());

    // A held pad draw button is ignored by the wheel and the pad key stays unmuted.
    JonesWeaponWheelKeyboardTest_msecNow  = 1000u;
    JonesWeaponWheelKeyboardTest_bPadHeld = true;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_bPadHeld = false;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, ReleaseWithoutPointingChangesNothingAndHoldsLook)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_weaponInHand = SITHWEAPON_PISTOL;
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);

    JonesWeaponWheelKeyboardTest_ReleaseQ(1210u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // The look hold stays for 100 ms of real time after the close.
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1309u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1310u);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, BigSwingThenSmallReverseFollowsAfterTheLimit)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);

    // A huge diagonal swing clamps to length 1 at 45 degrees, nearest place 2.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 16000.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 16000.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(2, JonesWeaponWheelGame_GetState()->pointedPlace);

    // A small move back follows from the clamped pointer, crossing to place 1.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = -16.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(1, JonesWeaponWheelGame_GetState()->pointedPlace);
}

TEST(JonesWeaponWheelKeyboard, PadFirstOwnsUntilReleased)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad  = true;
    JonesWeaponWheelKeyboardTest_bModernKeyboard = true;
    JonesWeaponWheelKeyboardTest_numJoysticks    = 1;

    JonesWeaponWheelKeyboardTest_bPadHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow  = 1000u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow  = 1200u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_SetPadPoint(2);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(2, JonesWeaponWheelGame_GetState()->pointedPlace);

    // Q pressed while the pad owns it is ignored, as is its release and its mouse motion.
    JonesWeaponWheelKeyboardTest_bQHeld       = true;
    JonesWeaponWheelKeyboardTest_mouseDeltaX  = 16000.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY  = -16000.0;
    JonesWeaponWheelKeyboardTest_msecNow      = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(2, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_bQHeld  = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    // Releasing the pad closes and picks its pointed place.
    JonesWeaponWheelKeyboardTest_stickX   = 0.0f;
    JonesWeaponWheelKeyboardTest_stickY   = 0.0f;
    JonesWeaponWheelKeyboardTest_bPadHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow  = 1240u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT3,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, KeyboardFirstOwnsUntilQIsReleased)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad  = true;
    JonesWeaponWheelKeyboardTest_bModernKeyboard = true;
    JonesWeaponWheelKeyboardTest_numJoysticks    = 1;

    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_mouseDeltaY = 80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);

    // The pad's press, stick and release are ignored while Q owns the wheel.
    JonesWeaponWheelKeyboardTest_SetPadPoint(4);
    JonesWeaponWheelKeyboardTest_bPadHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow  = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);

    JonesWeaponWheelKeyboardTest_bPadHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow  = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    JonesWeaponWheelKeyboardTest_ReleaseQ(1240u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT1,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, StyleChangeFocusLossAndLevelChangeReleaseTheLook)
{
    // Keyboard style switched off while the Q wheel is open: closes without a pick at once.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad = true;
    JonesWeaponWheelKeyboardTest_numJoysticks  = 1;
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);

    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // Focus loss while open closes without a pick and does not keep the look on return.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_bFocused = false;
    JonesWeaponWheelKeyboardTest_msecNow  = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_bFocused = true;
    JonesWeaponWheelKeyboardTest_msecNow  = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // A level change (reset) while Q is held closes and releases the look at once.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelGame_Reset();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);

    // Style change during the post-close look hold releases it at once.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernGamepad = true;
    JonesWeaponWheelKeyboardTest_numJoysticks  = 1;
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1210u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboard, MouseMovementBetweenTicksIsCountedOnce)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);

    // Below the 0.5 threshold: 60 units is 0.375. Counted twice it would already point.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 60.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 0.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheelGame_GetState()->pointedPlace);

    // No new motion between rendered frames: still not pointed.
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);

    // Another 20 units continue from 0.375 to 0.5 and point right.
    JonesWeaponWheelKeyboardTest_mouseDeltaX = 20.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetState()->pointedPlace);

    // The motion stayed counted once across the next frame without new movement.
    JonesWeaponWheelKeyboardTest_msecNow = 1240u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetState()->pointedPlace);
}

#else

TEST(JonesWeaponWheelKeyboard, NonQolBuildNeverOpensOrHoldsLook)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsPadActive());

    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 2000u;
    JonesWeaponWheelKeyboardTest_Step();

    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_AnyAxisHeld());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numTimeScaleCalls);

    JonesWeaponWheelKeyboardTest_bQHeld  = false;
    JonesWeaponWheelKeyboardTest_msecNow = 2010u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);
}

#endif

TEST_GROUP_RUNNER(JonesWeaponWheelKeyboard)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, HoldPointsSeveralDirectionsAndReleasePicks);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, QBoundToAnActionLeavesTheWheelOff);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, ClassicKeyboardStyleDoesNothing);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, ClassicPadStillDrawsOnPressUnmuted);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, ReleaseWithoutPointingChangesNothingAndHoldsLook);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, BigSwingThenSmallReverseFollowsAfterTheLimit);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, PadFirstOwnsUntilReleased);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, KeyboardFirstOwnsUntilQIsReleased);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, StyleChangeFocusLossAndLevelChangeReleaseTheLook);
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, MouseMovementBetweenTicksIsCountedOnce);
#else
    RUN_TEST_CASE(JonesWeaponWheelKeyboard, NonQolBuildNeverOpensOrHoldsLook);
#endif
}

static void JonesWeaponWheelKeyboardTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelKeyboard);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelKeyboardTest_RunAllTests);
}
