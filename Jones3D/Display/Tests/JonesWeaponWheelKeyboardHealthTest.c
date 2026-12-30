// Added: the weapon wheel opened by the Health key on Modern keyboard and mouse: the tap and
// 200 ms hold boundaries, the healing page on the first open frame, release use, unusable and
// poison items, taps next to a waiting weapon pick, climbing, rafts, mutes, Q/H ownership and
// the page switch. The game connection, owner, pointer, health modules and state machine are
// compiled with the shared stubs in JonesWeaponWheelKeyboardTestSupport.
#include <unity_fixture.h>

#include "JonesWeaponWheelKeyboardTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithHealthChoice.h>

#include <math.h>
#include <string.h>

#define HEALTH_TEST_PI 3.14159265358979323846f

TEST_GROUP(JonesWeaponWheelKeyboardHealth);

static void HealthTest_Step(void)
{
    JonesWeaponWheelGame_UpdateFrame();
    JonesHealthChoiceGame_UpdateFrame();
}

static void HealthTest_Setup(void)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    sithHealthChoice_Reset();
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_ClearRecording();
}

static void HealthTest_OpenWithHealth(uint32_t msecOpen)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen - JONESWEAPONWHEEL_HOLD_MS;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_msecNow = msecOpen;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
}

static void HealthTest_ReleaseHealth(uint32_t msecNow)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecNow;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = false;
    HealthTest_Step();
}

static void HealthTest_PointAtHealingPlace(int place)
{
    const float radians = (float)place * (360.0f / (float)JONESHEALTHPAGE_NUMPLACES)
        * HEALTH_TEST_PI / 180.0f;
    JonesWeaponWheelKeyboardTest_mouseDeltaX = sinf(radians) * 160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = cosf(radians) * 160.0;
}

static void HealthTest_PointAtWeaponPlace(int place)
{
    const float radians = (float)place * 30.0f * HEALTH_TEST_PI / 180.0f;
    JonesWeaponWheelKeyboardTest_mouseDeltaX = sinf(radians) * 160.0;
    JonesWeaponWheelKeyboardTest_mouseDeltaY = cosf(radians) * 160.0;
}

static void HealthTest_PressSetButton(bool bDown, uint32_t msecNow)
{
    JonesWeaponWheelKeyboardTest_msecNow = msecNow;
    JonesWeaponWheelKeyboardTest_bSetButtonHeld = bDown;
    HealthTest_Step();
}

TEST_SETUP(JonesWeaponWheelKeyboardHealth)
{
    JonesWeaponWheelKeyboardTest_bConfigStarted    = false;
    JonesWeaponWheelKeyboardTest_bConfigEnabled    = true;
    JonesWeaponWheelKeyboardTest_bConfigSlowMotion = true;
}

TEST_TEAR_DOWN(JonesWeaponWheelKeyboardHealth)
{
    JonesWeaponWheelGame_SetEnabled(true);
    JonesWeaponWheelGame_SetSlowMotionEnabled(true);
    JonesWeaponWheelGame_Reset();
    sithHealthChoice_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesWeaponWheelKeyboardHealth, TapAt199QueuesHealthAndOpenAt200ShowsHealingPage)
{
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);

    HealthTest_ReleaseHealth(1199u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_HEALTH,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);

    // A fresh setup holds to exactly 200 ms: the wheel opens on the healing page in that frame.
    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_GetSnapshot()->bPageShown);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsOpenedByPad());
}

TEST(JonesWeaponWheelKeyboardHealth, SlowReleaseWithoutOpenCountsAsHealthTapAndQDoesNot)
{
    // The Health key is held in one frame and released 300 ms later in the next: the wheel never
    // opened, so the release is the tap and queues exactly one HEALTH press.
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = false;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_HEALTH,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    JonesWeaponWheelKeyboardTest_msecNow = 1310u;
    HealthTest_Step();
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // Q held and released the same way queues nothing and does not open.
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    JonesWeaponWheelKeyboardTest_bQHeld = false;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

TEST(JonesWeaponWheelKeyboardHealth, ReleaseOnHealingPageUsesTheMarkedItemOnce)
{
    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    HealthTest_PointAtHealingPlace(1); // 49 small health pack
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_GetSnapshot()->bHasPointed);
    TEST_ASSERT_EQUAL_INT(1, JonesHealthChoiceGame_GetSnapshot()->pointedPlace);

    HealthTest_ReleaseHealth(1220u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(49, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // Without a mark a release uses nothing.
    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    HealthTest_ReleaseHealth(1210u);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // A marked place that is not usable uses nothing.
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_bHealthUsable[49] = false;
    HealthTest_OpenWithHealth(1200u);
    HealthTest_PointAtHealingPlace(1);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    HealthTest_ReleaseHealth(1220u);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

TEST(JonesWeaponWheelKeyboardHealth, PoisonKitWorksOnlyWhilePoisoned)
{
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_playerThing.thingInfo.actorInfo.flags |=
        SITH_AF_POISONED;
    HealthTest_OpenWithHealth(1200u);
    HealthTest_PointAtHealingPlace(4); // poison kit
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    HealthTest_ReleaseHealth(1220u);
    TEST_ASSERT_EQUAL_INT(46, sithHealthChoice_TakeUseRequest());

    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    HealthTest_PointAtHealingPlace(4);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    HealthTest_ReleaseHealth(1220u);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

TEST(JonesWeaponWheelKeyboardHealth, TapWhileAWeaponPickWaitsLeavesThePickWaiting)
{
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelKeyboardTest_playerThing.moveStatus = SITHPLAYERMOVE_JUMPUP;
    sithTime_g_secGameTime = 10.0f;

    // Q opens in the air, points at the whip and releases: the weapon pick waits.
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    HealthTest_Step();
    HealthTest_PointAtWeaponPlace(0);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_bQHeld = false;
    HealthTest_Step();
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // A Health key tap queues HEALTH and does not drop the waiting weapon pick.
    JonesWeaponWheelKeyboardTest_msecNow = 1230u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    HealthTest_ReleaseHealth(1300u);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_HEALTH,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);

    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 0;
    JonesWeaponWheelKeyboardTest_msecNow = 1310u;
    HealthTest_Step();
    TEST_ASSERT_EQUAL_INT(2, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT1,
        (int)JonesWeaponWheelKeyboardTest_aQueued[1]);
}

TEST(JonesWeaponWheelKeyboardHealth, ClimbingOpensWithHealthWhileQKeepsItsRule)
{
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelKeyboardTest_playerThing.moveStatus = SITHPLAYERMOVE_CLIMBIDLE;
    HealthTest_OpenWithHealth(1200u);
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());

    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_bUnableToUseWeapon = 1;
    JonesWeaponWheelKeyboardTest_playerThing.moveStatus = SITHPLAYERMOVE_CLIMBIDLE;
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
}

TEST(JonesWeaponWheelKeyboardHealth, RaftHealsOnPressWithoutAWheel)
{
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_playerThing.moveInfo.physics.flags |= SITH_PF_RAFT;
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    HealthTest_ReleaseHealth(1310u);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
}

TEST(JonesWeaponWheelKeyboardHealth, HeldAcrossAllowedAndNotAllowedStaysMutedUntilReleased)
{
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);

    // Allowed -> not allowed while held: the mute stays until the key is released once.
    JonesWeaponWheelKeyboardTest_playerThing.moveInfo.physics.flags |= SITH_PF_RAFT;
    JonesWeaponWheelKeyboardTest_msecNow = 1010u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = false;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);

    // Not allowed -> allowed while held never opens the wheel and never heals a second time.
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_playerThing.moveInfo.physics.flags |= SITH_PF_RAFT;
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
    JonesWeaponWheelKeyboardTest_playerThing.moveInfo.physics.flags &= ~SITH_PF_RAFT;
    JonesWeaponWheelKeyboardTest_msecNow = 1010u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    HealthTest_ReleaseHealth(1220u);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
}

TEST(JonesWeaponWheelKeyboardHealth, QAndHealthKeyRespectTheFirstOwner)
{
    // Q owns first: H pressed and released meanwhile does nothing.
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow = 1050u;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    // Release Q: closes with no pick and no queue.
    JonesWeaponWheelKeyboardTest_bQHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    // H owns first: Q pressed and released meanwhile does nothing and the page stays shown.
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    JonesWeaponWheelKeyboardTest_msecNow = 1050u;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    JonesWeaponWheelKeyboardTest_bQHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    HealthTest_ReleaseHealth(1220u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
}

TEST(JonesWeaponWheelKeyboardHealth, PageSwitchBothWaysLocksAndCentresThePointer)
{
    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    HealthTest_PointAtHealingPlace(1);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_EQUAL_INT(1, JonesHealthChoiceGame_GetSnapshot()->pointedPlace);

    // One notch goes to the weapon page and centres the pointer.
    JonesWeaponWheelKeyboardTest_pageSteps = 1;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(-1, JonesWeaponWheelGame_GetState()->pointedPlace);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bHasPointed);

    // Further notches within 150 ms are ignored; at exactly 150 ms the page switches back.
    JonesWeaponWheelKeyboardTest_pageSteps = 1;
    JonesWeaponWheelKeyboardTest_msecNow = 1270u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    JonesWeaponWheelKeyboardTest_pageSteps = -2;
    JonesWeaponWheelKeyboardTest_msecNow = 1369u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    JonesWeaponWheelKeyboardTest_pageSteps = 1;
    JonesWeaponWheelKeyboardTest_msecNow = 1370u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(-1, JonesHealthChoiceGame_GetSnapshot()->pointedPlace);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_GetSnapshot()->bHasPointed);

    // Q opens the weapon page and the wheel notch reaches the healing page from there too.
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    JonesWeaponWheelKeyboardTest_pageSteps = 1;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
    // Releasing right after switching uses nothing because the pointer is centred.
    JonesWeaponWheelKeyboardTest_bQHeld = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
}

TEST(JonesWeaponWheelKeyboardHealth, WeaponPickAfterSwitchingFromTheHealthKeyPage)
{
    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    JonesWeaponWheelKeyboardTest_pageSteps = 1;
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());

    HealthTest_PointAtWeaponPlace(3); // Mauser
    JonesWeaponWheelKeyboardTest_msecNow = 1220u;
    HealthTest_Step();
    TEST_ASSERT_EQUAL_INT(3, JonesWeaponWheelGame_GetState()->pointedPlace);
    HealthTest_ReleaseHealth(1230u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numQueued);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_WSELECT4,
        (int)JonesWeaponWheelKeyboardTest_aQueued[0]);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

TEST(JonesWeaponWheelKeyboardHealth, HealthKeyWheelRequestsSlowMotionAndHoldsLook)
{
    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(1, (int)JonesWeaponWheelKeyboardTest_numTimeScaleCalls);

    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    TEST_ASSERT_EQUAL_INT(2, (int)JonesWeaponWheelKeyboardTest_numTimeScaleCalls);

    HealthTest_ReleaseHealth(1220u);
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_msecNow = 1319u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesWeaponWheelKeyboardTest_bLookHeld);
    JonesWeaponWheelKeyboardTest_msecNow = 1320u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_bLookHeld);
}

TEST(JonesWeaponWheelKeyboardHealth, FocusLossAndDeathCloseWithoutUsingAnItem)
{
    const SithThingFlag aDeathFlags[] = { SITH_TF_DYING, SITH_TF_DESTROYED };
    for ( size_t i = 0; i < sizeof(aDeathFlags) / sizeof(aDeathFlags[0]); ++i )
    {
        HealthTest_Setup();
        HealthTest_OpenWithHealth(1200u);
        HealthTest_PointAtHealingPlace(1); // 49 small health pack
        JonesWeaponWheelKeyboardTest_msecNow = 1210u;
        HealthTest_Step();
        TEST_ASSERT_TRUE(JonesHealthChoiceGame_GetSnapshot()->bHasPointed);

        JonesWeaponWheelKeyboardTest_playerThing.flags |= aDeathFlags[i];
        JonesWeaponWheelKeyboardTest_msecNow = 1220u;
        HealthTest_Step();
        TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
        TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
        TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
        TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

        HealthTest_ReleaseHealth(1230u);
        TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
        TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    }

    HealthTest_Setup();
    HealthTest_OpenWithHealth(1200u);
    HealthTest_PointAtHealingPlace(1);
    JonesWeaponWheelKeyboardTest_msecNow = 1210u;
    HealthTest_Step();
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_GetSnapshot()->bHasPointed);

    JonesWeaponWheelKeyboardTest_bFocused = false;
    JonesWeaponWheelKeyboardTest_msecNow  = 1220u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);

    JonesWeaponWheelKeyboardTest_bFocused = true;
    HealthTest_ReleaseHealth(1230u);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
}

TEST(JonesWeaponWheelKeyboardHealth, QBoundToAnotherKeyLeavesTheHealthKeyWorking)
{
    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_bQBound = true;
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsPadActive());
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsHealthKeyActive());
    TEST_ASSERT_TRUE(JonesWeaponWheelGame_IsActive());

    // Q alone opens nothing.
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bQHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1200u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    JonesWeaponWheelKeyboardTest_bQHeld = false;
    HealthTest_Step();

    // The Health key still opens on the healing page.
    HealthTest_OpenWithHealth(1500u);
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
}

TEST(JonesWeaponWheelKeyboardHealth, OptionOffAndClassicKeyboardLeaveTheKeyAlone)
{
    HealthTest_Setup();
    JonesWeaponWheelGame_SetEnabled(false);
    JonesWeaponWheelKeyboardTest_ClearRecording();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsHealthKeyActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    HealthTest_ReleaseHealth(1310u);

    HealthTest_Setup();
    JonesWeaponWheelKeyboardTest_bModernKeyboard = false;
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsHealthKeyActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    HealthTest_ReleaseHealth(1310u);
}

#else

TEST(JonesWeaponWheelKeyboardHealth, NonQolBuildHealthKeyDoesNothing)
{
    JonesWeaponWheelKeyboardTest_SetupActive();
    JonesWeaponWheelKeyboardTest_msecNow = 1000u;
    JonesWeaponWheelKeyboardTest_bHealthKeyHeld = true;
    HealthTest_Step();
    JonesWeaponWheelKeyboardTest_msecNow = 1300u;
    HealthTest_Step();
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_IsHealthKeyActive());
    TEST_ASSERT_FALSE(JonesWeaponWheelGame_GetState()->bOpen);
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
    TEST_ASSERT_FALSE(JonesWeaponWheelKeyboardTest_aDeviceMuted[
        SITHCONTROL_DEVICE_KEYBOARD][SITHCONTROL_HEALTH]);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
    HealthTest_ReleaseHealth(1310u);
    TEST_ASSERT_EQUAL_INT(0, (int)JonesWeaponWheelKeyboardTest_numQueued);
}

#endif

TEST_GROUP_RUNNER(JonesWeaponWheelKeyboardHealth)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        TapAt199QueuesHealthAndOpenAt200ShowsHealingPage);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        SlowReleaseWithoutOpenCountsAsHealthTapAndQDoesNot);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        ReleaseOnHealingPageUsesTheMarkedItemOnce);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth, PoisonKitWorksOnlyWhilePoisoned);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        TapWhileAWeaponPickWaitsLeavesThePickWaiting);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        ClimbingOpensWithHealthWhileQKeepsItsRule);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth, RaftHealsOnPressWithoutAWheel);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        HeldAcrossAllowedAndNotAllowedStaysMutedUntilReleased);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth, QAndHealthKeyRespectTheFirstOwner);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        PageSwitchBothWaysLocksAndCentresThePointer);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        WeaponPickAfterSwitchingFromTheHealthKeyPage);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        HealthKeyWheelRequestsSlowMotionAndHoldsLook);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        FocusLossAndDeathCloseWithoutUsingAnItem);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        QBoundToAnotherKeyLeavesTheHealthKeyWorking);
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth,
        OptionOffAndClassicKeyboardLeaveTheKeyAlone);
#else
    RUN_TEST_CASE(JonesWeaponWheelKeyboardHealth, NonQolBuildHealthKeyDoesNothing);
#endif
}

static void JonesWeaponWheelKeyboardHealthTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesWeaponWheelKeyboardHealth);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesWeaponWheelKeyboardHealthTest_RunAllTests);
}
