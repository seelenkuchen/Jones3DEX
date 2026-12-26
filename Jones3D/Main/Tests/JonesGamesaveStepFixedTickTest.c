// Added: with the real fixed tick, processing a save runs sithGamesave_Process outside any tick
// (the level-start autosave arrives after the first tick). The stub process clears
// SITH_TF_DISABLED as the level intro does, and the next drawn frame must not restore the old
// snapshot over the cleared flag (GitHub #43).
#include <unity_fixture.h>

#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Main/JonesGamesaveStep.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <sith/Engine/sithCamera.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdPlatform.h>

#include <string.h>

TEST_GROUP(JonesGamesaveStepFixedTick);

static tHostServices JonesGamesaveStepFixedTickTest_hostServices;
static tStdTime      JonesGamesaveStepFixedTickTest_timeMsec;
static SithThing*    JonesGamesaveStepFixedTickTest_pThingToEnable;
static int           JonesGamesaveStepFixedTickTest_numProcessCalls;
static int           JonesGamesaveStepFixedTickTest_processResult;

// Added: renamed from sithGamesave_Process by the test target's compile definition.
int JonesGamesaveStepFixedTickTest_Process(void);
int JonesGamesaveStepFixedTickTest_Process(void)
{
    ++JonesGamesaveStepFixedTickTest_numProcessCalls;
    if ( JonesGamesaveStepFixedTickTest_pThingToEnable )
    {
        JonesGamesaveStepFixedTickTest_pThingToEnable->flags &= ~SITH_TF_DISABLED;
    }

    return JonesGamesaveStepFixedTickTest_processResult;
}

static tStdTime J3DAPI JonesGamesaveStepFixedTickTest_GetTimeMsec(void)
{
    return JonesGamesaveStepFixedTickTest_timeMsec;
}

TEST_SETUP(JonesGamesaveStepFixedTick)
{
    JonesFixedTick_SetRateOverride(-1);
    JonesFixedTick_ResetGlobals();

    memset(&JonesGamesaveStepFixedTickTest_hostServices, 0,
        sizeof(JonesGamesaveStepFixedTickTest_hostServices));
    stdPlatform_InitServices(&JonesGamesaveStepFixedTickTest_hostServices);
    JonesGamesaveStepFixedTickTest_hostServices.pGetTimeMsec =
        JonesGamesaveStepFixedTickTest_GetTimeMsec;
    JonesGamesaveStepFixedTickTest_timeMsec = 1000;
    stdStartup(&JonesGamesaveStepFixedTickTest_hostServices);

    JonesGamesaveStepFixedTickTest_pThingToEnable  = NULL;
    JonesGamesaveStepFixedTickTest_numProcessCalls = 0;
    JonesGamesaveStepFixedTickTest_processResult   = 0;
}

TEST_TEAR_DOWN(JonesGamesaveStepFixedTick)
{
    JonesFixedTick_SetRateOverride(-1);
    JonesFixedTick_ResetGlobals();

    stdShutdown();
    std_g_pHS = NULL;
}

static rdMatrix34 JonesGamesaveStepFixedTickTest_Identity(void)
{
    rdMatrix34 mat;
    memset(&mat, 0, sizeof(mat));
    mat.rvec.x = 1.0f;
    mat.lvec.y = 1.0f;
    mat.uvec.z = 1.0f;
    return mat;
}

TEST(JonesGamesaveStepFixedTick, ProcessSaveKeepsTheIntroFlagClearedAfterADrawnFrame)
{
    SithWorld world;
    SithThing thing;
    memset(&world, 0, sizeof(world));
    memset(&thing, 0, sizeof(thing));

    thing.type      = SITH_THING_ACTOR;
    thing.signature = 5;
    thing.pos       = (rdVector3){ 0.0f, 0.0f, 0.0f };
    thing.orient    = JonesGamesaveStepFixedTickTest_Identity();
    thing.flags     = SITH_TF_DISABLED;

    world.aThings   = &thing;
    world.numThings = 1;

    SithWorld*  pSavedWorld  = sithWorld_g_pCurrentWorld;
    SithCamera* pSavedCamera = sithCamera_g_pCurCamera;
    sithWorld_g_pCurrentWorld = &world;
    sithCamera_g_pCurCamera   = NULL;

    JonesFixedTick_SetRateOverride(50);
    JonesFixedTick_Configure();
#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(JonesFixedTick_IsEnabled());
#else
    // Added: the fixed tick is always off in the QOL-off build; the drawn frame must still leave
    // the flag the intro cleared alone.
    TEST_ASSERT_FALSE(JonesFixedTick_IsEnabled());
#endif
    JonesFixedTick_SetDrawAlpha(0.5f);

    // The fixed tick runs before the deferred level-start autosave is processed.
    JonesFixedTick_BeforeTick();
    thing.pos.x = 2.0f;
    JonesFixedTick_AfterTick();

    // sithGamesave_Process sends user0; the level intro enables Indy outside any tick.
    JonesGamesaveStepFixedTickTest_pThingToEnable = &thing;
    TEST_ASSERT_EQUAL_INT(0, JonesGamesaveStep_ProcessSave());
    TEST_ASSERT_EQUAL_INT(1, JonesGamesaveStepFixedTickTest_numProcessCalls);
    TEST_ASSERT_EQUAL_UINT32(0u, (uint32_t)thing.flags & SITH_TF_DISABLED);

    // The next drawn frame must not restore the pre-intro snapshot over the enabled thing.
    JonesFixedTick_BeginDraw();
    JonesFixedTick_EndDraw();
    TEST_ASSERT_EQUAL_UINT32(0u, (uint32_t)thing.flags & SITH_TF_DISABLED);

    sithWorld_g_pCurrentWorld = pSavedWorld;
    sithCamera_g_pCurCamera   = pSavedCamera;
}

TEST(JonesGamesaveStepFixedTick, ProcessSavePassesTheFailureThrough)
{
    JonesGamesaveStepFixedTickTest_processResult = 1;

    TEST_ASSERT_EQUAL_INT(1, JonesGamesaveStep_ProcessSave());
    TEST_ASSERT_EQUAL_INT(1, JonesGamesaveStepFixedTickTest_numProcessCalls);
}

TEST_GROUP_RUNNER(JonesGamesaveStepFixedTick)
{
    RUN_TEST_CASE(JonesGamesaveStepFixedTick, ProcessSaveKeepsTheIntroFlagClearedAfterADrawnFrame);
    RUN_TEST_CASE(JonesGamesaveStepFixedTick, ProcessSavePassesTheFailureThrough);
}
