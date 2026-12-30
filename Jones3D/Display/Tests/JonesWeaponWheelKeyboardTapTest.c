// Added: the weapon wheel's Q tap behavior on Modern keyboard and mouse: a tap queues the
// draw/holster toggle at the release and never holds the look, a tap in the air waits up to one
// game second, a new Q press replaces a waiting pick, a 200 ms hold sends no toggle, and Q bound
// to an action or the Classic keyboard style queues nothing. The game connection, owner, pointer
// and state machine are compiled with the shared stubs in JonesWeaponWheelKeyboardTestSupport.
#include <unity_fixture.h>

#include "JonesWeaponWheelKeyboardTestSupport.h"

#include <Jones3D/Display/JonesWeaponWheelGame.h>

TEST_GROUP(JonesWeaponWheelKeyboardTap);

TEST_SETUP(JonesWeaponWheelKeyboardTap)
{
    JonesWeaponWheelKeyboardTest_bConfigStarted    = false;
    JonesWeaponWheelKeyboardTest_bConfigEnabled    = true;
    JonesWeaponWheelKeyboardTest_bConfigSlowMotion = true;
}

TEST_TEAR_DOWN(JonesWeaponWheelKeyboardTap)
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

TEST(JonesWeaponWheelKeyboardTap, TapQueuesToggleOnReleaseAndNeverHoldsTheLook)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();

    // Nothing is queued and the look is not held at the press.
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);

    // The release queues exactly one WEAPONTOGGLE.
    JonesWeaponWheelKeyboardTest_ReleaseQ(1099u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);

    JonesWeaponWheelKeyboardTest_msecNow = 1100u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(0,
        (int)JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls);
}

TEST(JonesWeaponWheelKeyboardTap, TapInTheAirWaitsThenQueuesOrDropsAfterOneGameSecond)
{
    // A tap in the air waits for weapons to be usable, then queues the toggle.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelKeyboardTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    sithTime_g_secGameTime = 10.0f;

    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1080u);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelKeyboardTest_msecNow += 10u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);

    // Another tap in the air is dropped after one second of game time.
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelKeyboardTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    sithTime_g_secGameTime = 10.0f;

    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1080u);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    sithTime_g_secGameTime = 11.0f;
    JonesWeaponWheelKeyboardTest_msecNow += 10u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelKeyboardTest_msecNow += 10u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
}

TEST(JonesWeaponWheelKeyboardTap, NewQPressReplacesAWaitingPick)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelKeyboardTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    sithTime_g_secGameTime = 10.0f;

    // Hold Q while in the air, point at the whip and release: the pick waits.
    JonesWeaponWheelKeyboardTest_OpenWithQ(1200u);
    JonesWeaponWheelKeyboardTest_mouseDeltaY = 80.0;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, JonesWeaponWheelGame_GetState()->pointedPlace);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1220u);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // A new Q press drops the waiting pick; its release queues only its toggle.
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelKeyboardTest_msecNow = 1240u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    JonesWeaponWheelKeyboardTest_ReleaseQ(1250u);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WEAPONTOGGLE,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
}

TEST(JonesWeaponWheelKeyboardTap, HoldOfTwoHundredMillisecondsSendsNoToggle)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    JonesWeaponWheelKeyboardTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);

    JonesWeaponWheelKeyboardTest_ReleaseQ(1210u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
}

TEST(JonesWeaponWheelKeyboardTap, TapQueuesNothingWhenQBoundOrClassicKeyboard)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bQBound = true;
    // Q's part is off, but the Health key part does not need Q unbound.
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsHealthKeyActive());
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());

    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1080u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);

    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());

    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld  = true;
    JonesWeaponWheelKeyboardTest_Step();
    JonesWeaponWheelKeyboardTest_ReleaseQ(1080u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_WEAPONTOGGLE]);
}

#endif // J3D_QOL_IMPROVEMENTS

TEST_GROUP_RUNNER(JonesWeaponWheelKeyboardTap)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesWeaponWheelKeyboardTap, TapQueuesToggleOnReleaseAndNeverHoldsTheLook);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardTap,
        TapInTheAirWaitsThenQueuesOrDropsAfterOneGameSecond);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardTap, NewQPressReplacesAWaitingPick);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardTap, HoldOfTwoHundredMillisecondsSendsNoToggle);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardTap, TapQueuesNothingWhenQBoundOrClassicKeyboard);
#endif
}

static void JonesWeaponWheelKeyboardTapTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelKeyboardTap);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelKeyboardTapTest_RunAllTests);
}
