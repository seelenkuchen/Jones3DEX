// Added: Auto-grab ladders: the input that walked Indy into the wall climbs up while it stays held,
// whatever its direction on the screen. Driven like sithLadderGrabTest.c.
#include <unity_fixture.h>

#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithLadderGrab.h>
#include <sith/Gameplay/sithPlayerControls.h>

#include <std/General/stdKeys.h>

#include "sithAutoMoveTestSupport.h"
#include "sithModernKeyboardTestSupport.h"

#define SITHLADDERCLIMBUPTEST_WALL_Y   0.06f
#define SITHLADDERCLIMBUPTEST_MAXTICKS 120 // a mount and a step take about 50 each

static SithThing* sithLadderClimbUpTest_pPlayer;

TEST_GROUP(sithLadderClimbUp);

// With Default to Run on, as the game starts; without it the Modern down key walks him backward.
static void sithLadderClimbUpTest_AddLadder(void)
{
    sithAutoMoveTest_AddWall(SITHLADDERCLIMBUPTEST_WALL_Y, SITH_SURFACE_CLIMBABLE);
    sithControl_g_controlOptions |= 0x02;
}

TEST_SETUP(sithLadderClimbUp)
{
    sithAutoMoveTest_Startup();
    sithLadderClimbUpTest_pPlayer = sithAutoMoveTest_GetPlayer();
    sithLadderClimbUpTest_AddLadder();
}

TEST_TEAR_DOWN(sithLadderClimbUp)
{
    sithAutoMoveTest_Shutdown();
}

#if SITHAUTOMOVETEST_SUPPORTED
static void sithLadderClimbUpTest_WaitForGrab(void)
{
    for ( int i = 0; i < 20 && !(sithLadderClimbUpTest_pPlayer->attach.flags & SITH_ATTACH_CLIMBSURFACE); ++i )
    {
        sithAutoMoveTest_Tick();
    }
    TEST_ASSERT_TRUE((sithLadderClimbUpTest_pPlayer->attach.flags & SITH_ATTACH_CLIMBSURFACE) != 0);
    sithLadderClimbUpTest_pPlayer->pos.z = 0.5f; // half way up, so that there is room in every direction
}

// Lets a running step end and returns the move status of the next one, or of his rest on the wall.
static SithThingMoveStatus sithLadderClimbUpTest_GetNextStep(void)
{
    int numTicks = 0;
    while ( sithAutoMoveTest_IsPushing() && numTicks++ < SITHLADDERCLIMBUPTEST_MAXTICKS )
    {
        sithAutoMoveTest_Tick();
    }
    while ( !sithAutoMoveTest_IsPushing() && numTicks++ < SITHLADDERCLIMBUPTEST_MAXTICKS )
    {
        sithAutoMoveTest_Tick();
    }
    return sithLadderClimbUpTest_pPlayer->moveStatus;
}

// Walks into the wall with this key and the camera turned so that it points there.
static void sithLadderClimbUpTest_GrabWithKey(int keyId, float cameraYaw)
{
    sithAutoMoveTest_SetCameraYaw(cameraYaw);
    sithModernKeyboardTest_ReadKey(keyId, 1);
    sithLadderClimbUpTest_WaitForGrab();
}

static void sithLadderClimbUpTest_GrabWithStick(float x, float y, float cameraYaw)
{
    sithAutoMoveTest_SetCameraYaw(cameraYaw);
    sithAutoMoveTest_SetStick(x, y);
    sithLadderClimbUpTest_WaitForGrab();
}

static void sithLadderClimbUpTest_CheckKeyClimbsUp(int keyId, float cameraYaw)
{
    sithLadderClimbUpTest_GrabWithKey(keyId, cameraYaw);
    for ( int i = 0; i < 3; ++i )
    {
        TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
    }
}

TEST(sithLadderClimbUp, TheDownKeyThatGrabbedClimbsUp)
{
    sithLadderClimbUpTest_CheckKeyClimbsUp(STDKEY_S, 180.0f);
}

TEST(sithLadderClimbUp, TheLeftKeyThatGrabbedClimbsUp)
{
    sithLadderClimbUpTest_CheckKeyClimbsUp(STDKEY_A, -90.0f);
}

TEST(sithLadderClimbUp, TheRightKeyThatGrabbedClimbsUp)
{
    sithLadderClimbUpTest_CheckKeyClimbsUp(STDKEY_RIGHT, 90.0f);
}

TEST(sithLadderClimbUp, TheUpKeyClimbsUpAsBefore)
{
    sithLadderClimbUpTest_CheckKeyClimbsUp(STDKEY_W, 0.0f);

    // Released and pressed again it is the normal up.
    sithModernKeyboardTest_ReadKey(STDKEY_W, 0);
    sithAutoMoveTest_Tick();
    TEST_ASSERT_FALSE(sithLadderGrab_IsClimbUpHeld());
    sithModernKeyboardTest_ReadKey(STDKEY_W, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
}

static void sithLadderClimbUpTest_SetClassic(void)
{
    sithControl_SetModernKeyboardStyle(false);
    sithControl_SetModernGamepadStyle(false);
}

TEST(sithLadderClimbUp, TheDownKeyClimbsUpInTheClassicStyleToo)
{
    sithLadderClimbUpTest_SetClassic();
    sithLadderClimbUpTest_CheckKeyClimbsUp(STDKEY_S, 180.0f);
}

TEST(sithLadderClimbUp, TheLeftKeyClimbsUpInTheClassicStyleToo)
{
    sithLadderClimbUpTest_SetClassic();
    sithLadderClimbUpTest_CheckKeyClimbsUp(STDKEY_LEFT, -90.0f);
}

TEST(sithLadderClimbUp, TheStickThatGrabbedClimbsUp)
{
    sithLadderClimbUpTest_GrabWithStick(0.0f, 1.0f, 180.0f);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());

    sithAutoMoveTest_SetStick(0.0f, 0.5f); // a weaker push is still held
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
}

TEST(sithLadderClimbUp, TheSidewaysStickThatGrabbedClimbsUp)
{
    sithLadderClimbUpTest_GrabWithStick(-1.0f, 0.0f, -90.0f);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
}

TEST(sithLadderClimbUp, AReleasedKeyClimbsDownAgain)
{
    sithLadderClimbUpTest_GrabWithKey(STDKEY_S, 180.0f);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    sithAutoMoveTest_Tick(); // also in the middle of a climb step
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_DOWN, sithLadderClimbUpTest_GetNextStep());
}

TEST(sithLadderClimbUp, AReleasedStickClimbsDownAgain)
{
    sithLadderClimbUpTest_GrabWithStick(0.0f, 1.0f, 180.0f);
    sithAutoMoveTest_SetStick(0.0f, 0.15f); // inside the dead zone
    sithAutoMoveTest_Tick();
    sithAutoMoveTest_SetStick(0.0f, 1.0f);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_DOWN, sithLadderClimbUpTest_GetNextStep());
}

TEST(sithLadderClimbUp, ATurnedStickEndsItPast45Degrees)
{
    sithLadderClimbUpTest_GrabWithStick(0.0f, 1.0f, 180.0f);
    sithAutoMoveTest_SetStick(0.68f, 0.73f); // 43 degrees
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());

    sithAutoMoveTest_SetStick(0.73f, 0.68f); // 47 degrees, in the middle of a climb step
    sithAutoMoveTest_Tick();
    sithAutoMoveTest_SetStick(0.0f, 1.0f); // turning back doesn't bring it back
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_DOWN, sithLadderClimbUpTest_GetNextStep());
}

// Two keys make 45 degrees, which still counts; the second one alone doesn't.
TEST(sithLadderClimbUp, AnotherKeyEndsIt)
{
    sithLadderClimbUpTest_SetClassic();
    sithLadderClimbUpTest_GrabWithKey(STDKEY_S, 180.0f);
    sithModernKeyboardTest_ReadKey(STDKEY_RIGHT, 1);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
    sithModernKeyboardTest_ReadKey(STDKEY_S, 0);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBIDLE, sithLadderClimbUpTest_GetNextStep()); // no other wall to the right
    TEST_ASSERT_FALSE(sithControl_GetKey(SITHCONTROL_FORWARD, NULL));
    TEST_ASSERT_TRUE(sithControl_GetKey(SITHCONTROL_TURNRIGHT, NULL));
}

// The screen turning under a held key changes nothing: only the input's own direction counts.
TEST(sithLadderClimbUp, ACameraTurnDoesNotEndIt)
{
    sithLadderClimbUpTest_GrabWithKey(STDKEY_S, 180.0f);
    sithAutoMoveTest_SetCameraYaw(0.0f);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
}

TEST(sithLadderClimbUp, JumpStillJumpsOff)
{
    sithLadderClimbUpTest_GrabWithKey(STDKEY_S, 180.0f);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_UP, sithLadderClimbUpTest_GetNextStep());
    sithModernKeyboardTest_ReadKey(STDKEY_SPACE, 1);
    for ( int i = 0; i < SITHLADDERCLIMBUPTEST_MAXTICKS && sithLadderClimbUpTest_pPlayer->moveStatus != SITHPLAYERMOVE_FALLING; ++i )
    {
        sithAutoMoveTest_Tick();
    }
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_FALLING, sithLadderClimbUpTest_pPlayer->moveStatus);

    sithLadderClimbUpTest_pPlayer->attach.flags = 0;
    sithAutoMoveTest_Tick();
    TEST_ASSERT_FALSE(sithLadderGrab_IsClimbUpHeld());
}

// A load ends in this reset; so does a teleport, and a death in the next test.
TEST(sithLadderClimbUp, TheResetEndsIt)
{
    sithLadderClimbUpTest_GrabWithKey(STDKEY_S, 180.0f);
    sithPlayerControls_Reset();
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_DOWN, sithLadderClimbUpTest_GetNextStep());
}

TEST(sithLadderClimbUp, DeathAndTheOptionSwitchedOffEndIt)
{
    sithLadderClimbUpTest_GrabWithKey(STDKEY_S, 180.0f);
    TEST_ASSERT_TRUE(sithLadderGrab_IsClimbUpHeld());
    sithLadderClimbUpTest_pPlayer->flags |= SITH_TF_DYING;
    sithLadderGrab_BeginFrame(sithLadderClimbUpTest_pPlayer);
    sithLadderClimbUpTest_pPlayer->flags &= ~SITH_TF_DYING;
    TEST_ASSERT_FALSE(sithLadderGrab_IsClimbUpHeld());

    sithAutoMoveTest_Shutdown();
    sithAutoMoveTest_Startup();
    sithLadderClimbUpTest_AddLadder();
    sithLadderClimbUpTest_GrabWithKey(STDKEY_S, 180.0f);
    sithLadderGrab_SetEnabled(0);
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_DOWN, sithLadderClimbUpTest_GetNextStep());
}

// The Jump key's grab leaves the directions alone, also while a movement key is held.
TEST(sithLadderClimbUp, AGrabWithJumpKeepsTheNormalDirections)
{
    sithAutoMoveTest_SetCameraYaw(180.0f);
    sithModernKeyboardTest_ReadKey(STDKEY_S, 1);
    sithModernKeyboardTest_ReadKey(STDKEY_SPACE, 1);
    sithLadderClimbUpTest_WaitForGrab();
    sithModernKeyboardTest_ReadKey(STDKEY_SPACE, 0);
    TEST_ASSERT_FALSE(sithLadderGrab_IsClimbUpHeld());
    TEST_ASSERT_EQUAL_INT(SITHPLAYERMOVE_CLIMBING_DOWN, sithLadderClimbUpTest_GetNextStep());
}
#endif // SITHAUTOMOVETEST_SUPPORTED

TEST_GROUP_RUNNER(sithLadderClimbUp)
{
#if SITHAUTOMOVETEST_SUPPORTED
    RUN_TEST_CASE(sithLadderClimbUp, TheDownKeyThatGrabbedClimbsUp);
    RUN_TEST_CASE(sithLadderClimbUp, TheLeftKeyThatGrabbedClimbsUp);
    RUN_TEST_CASE(sithLadderClimbUp, TheRightKeyThatGrabbedClimbsUp);
    RUN_TEST_CASE(sithLadderClimbUp, TheUpKeyClimbsUpAsBefore);
    RUN_TEST_CASE(sithLadderClimbUp, TheDownKeyClimbsUpInTheClassicStyleToo);
    RUN_TEST_CASE(sithLadderClimbUp, TheLeftKeyClimbsUpInTheClassicStyleToo);
    RUN_TEST_CASE(sithLadderClimbUp, TheStickThatGrabbedClimbsUp);
    RUN_TEST_CASE(sithLadderClimbUp, TheSidewaysStickThatGrabbedClimbsUp);
    RUN_TEST_CASE(sithLadderClimbUp, AReleasedKeyClimbsDownAgain);
    RUN_TEST_CASE(sithLadderClimbUp, AReleasedStickClimbsDownAgain);
    RUN_TEST_CASE(sithLadderClimbUp, ATurnedStickEndsItPast45Degrees);
    RUN_TEST_CASE(sithLadderClimbUp, AnotherKeyEndsIt);
    RUN_TEST_CASE(sithLadderClimbUp, ACameraTurnDoesNotEndIt);
    RUN_TEST_CASE(sithLadderClimbUp, JumpStillJumpsOff);
    RUN_TEST_CASE(sithLadderClimbUp, TheResetEndsIt);
    RUN_TEST_CASE(sithLadderClimbUp, DeathAndTheOptionSwitchedOffEndIt);
    RUN_TEST_CASE(sithLadderClimbUp, AGrabWithJumpKeepsTheNormalDirections);
#endif
}
