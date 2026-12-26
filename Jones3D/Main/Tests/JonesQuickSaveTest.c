// Added: the F5 quick save and F8 quick load hotkeys. The module is compiled with counting
// OnQuickSaveKey/OnQuickLoadKey seams and the real sithControl binding table and scripted
// stdControl key state, so the key edges, refusal states and bound keys are checked.
#include <unity_fixture.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <Jones3D/Main/JonesQuickSave.h>
#include <Jones3D/Play/jonesCog.h>

#include <sith/Devices/sithControl.h>
#include <sith/Dss/sithGamesave.h>
#include <sith/Main/sithMain.h>

#include <std/General/std.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>
#include <std/General/stdUtil.h>
#include <std/Null/stdControlNull.h>

TEST_GROUP(JonesQuickSave);

static tHostServices JonesQuickSaveTest_hostServices;
static int JonesQuickSaveTest_bCanOpenPauseMenu;
static int JonesQuickSaveTest_numSave;
static int JonesQuickSaveTest_numLoad;
static int JonesQuickSaveTest_gamesaveState;
static tSysWindow JonesQuickSaveTest_lastHwnd;

int jonesCog_g_bEnableGamesave;

int JonesQuickSaveTest_CanOpenPauseMenu(void); // Added: the seam of JonesMain_CanOpenPauseMenu
void JonesQuickSaveTest_OnQuickSaveKey(tSysWindow hWnd); // Added: the seam of JonesMain_OnQuickSaveKey
void JonesQuickSaveTest_OnQuickLoadKey(void); // Added: the seam of JonesMain_OnQuickLoadKey
int J3DAPI JonesQuickSaveTest_GetState(const char** ppCurFilename); // Added: the seam of sithGamesave_GetState

int JonesQuickSaveTest_CanOpenPauseMenu(void)
{
    return JonesQuickSaveTest_bCanOpenPauseMenu;
}

void JonesQuickSaveTest_OnQuickSaveKey(tSysWindow hWnd)
{
    ++JonesQuickSaveTest_numSave;
    JonesQuickSaveTest_lastHwnd = hWnd;
}

void JonesQuickSaveTest_OnQuickLoadKey(void)
{
    ++JonesQuickSaveTest_numLoad;
}

int J3DAPI JonesQuickSaveTest_GetState(const char** ppCurFilename)
{
    if ( ppCurFilename )
    {
        *ppCurFilename = "";
    }
    return JonesQuickSaveTest_gamesaveState;
}

static int J3DAPI JonesQuickSaveTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI JonesQuickSaveTest_Assert(const char* pCondition, const char* pFile, int line)
{
    (void)pCondition;
    (void)pFile;
    (void)line;
}

static void* J3DAPI JonesQuickSaveTest_Malloc(size_t size)
{
    return malloc(size ? size : 1u);
}

static void J3DAPI JonesQuickSaveTest_Free(void* pMemory)
{
    free(pMemory);
}

static void JonesQuickSaveTest_SetKey(int keyId, int bPressed)
{
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(keyId, bPressed));
    sithControl_ReadControls();
}

TEST_SETUP(JonesQuickSave)
{
    memset(&JonesQuickSaveTest_hostServices, 0, sizeof(JonesQuickSaveTest_hostServices));
    JonesQuickSaveTest_hostServices.pAssert       = JonesQuickSaveTest_Assert;
    JonesQuickSaveTest_hostServices.pStatusPrint  = JonesQuickSaveTest_Print;
    JonesQuickSaveTest_hostServices.pMessagePrint = JonesQuickSaveTest_Print;
    JonesQuickSaveTest_hostServices.pWarningPrint = JonesQuickSaveTest_Print;
    JonesQuickSaveTest_hostServices.pErrorPrint   = JonesQuickSaveTest_Print;
    JonesQuickSaveTest_hostServices.pDebugPrint   = JonesQuickSaveTest_Print;
    JonesQuickSaveTest_hostServices.pMalloc       = JonesQuickSaveTest_Malloc;
    JonesQuickSaveTest_hostServices.pFree         = JonesQuickSaveTest_Free;
    sith_g_pHS = &JonesQuickSaveTest_hostServices;
    std_g_pHS  = &JonesQuickSaveTest_hostServices;

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();

    TEST_ASSERT_EQUAL_INT(0, sithControl_Startup(0));
    TEST_ASSERT_EQUAL_INT(1, sithControl_Open());

    JonesQuickSaveTest_bCanOpenPauseMenu = 1;
    JonesQuickSaveTest_numSave           = 0;
    JonesQuickSaveTest_numLoad           = 0;
    JonesQuickSaveTest_gamesaveState     = SITHGAMESAVE_NONE;
    JonesQuickSaveTest_lastHwnd          = NULL;
    jonesCog_g_bEnableGamesave           = 1;
    JonesQuickSave_ResetGlobals();
}

TEST_TEAR_DOWN(JonesQuickSave)
{
    // Added: the scripted device keeps its key down state across controls shutdown.
    (void)stdControl_QueueKeyEvent(STDKEY_F5, 0);
    (void)stdControl_QueueKeyEvent(STDKEY_F8, 0);

    if ( sithControl_IsOpen() )
    {
        sithControl_Close();
    }

    sithControl_Shutdown();
    sithControl_ResetGlobals();
    JonesQuickSave_ResetGlobals();

    sith_g_pHS = NULL;
    std_g_pHS  = NULL;
}

TEST(JonesQuickSave, PressEdgeCallsSaveOnceAndHoldingDoesNotRepeat)
{
    JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numSave);
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numLoad);

    // The key stays down over the next frames: no new press, so no second save.
    JonesQuickSave_ProcessFrame();
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numSave);

    JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numSave);

    JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(2, JonesQuickSaveTest_numSave);
}

TEST(JonesQuickSave, PressEdgeCallsLoadOnceAndHoldingDoesNotRepeat)
{
    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numSave);
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numLoad);

    JonesQuickSave_ProcessFrame();
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numLoad);

    JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numLoad);

    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(2, JonesQuickSaveTest_numLoad);
}

TEST(JonesQuickSave, KeyHeldAcrossResetDoesNothingUntilReleased)
{
    JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);

    JonesQuickSave_ResetGlobals();
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numSave);
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numLoad);

    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numSave);
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numLoad);

    JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
    JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
    JonesQuickSave_ProcessFrame();

    JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numSave);

    JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
    JonesQuickSave_ProcessFrame();

    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numLoad);

    // A key released at the reset does not need a release frame before its next press.
    JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
    JonesQuickSave_ResetGlobals();
    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(2, JonesQuickSaveTest_numLoad);
}

TEST(JonesQuickSave, BothKeysOnOneFrameSaveOnly)
{
    JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numSave);
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numLoad);

    JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
    JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
    JonesQuickSave_ProcessFrame();

    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numSave);
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numLoad);
}

TEST(JonesQuickSave, BoundKeyIsLeftToItsAction)
{
    sithControl_BindControl(SITHCONTROL_MAP, STDKEY_F8, (SithControlBindFlag)0);

    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numLoad);

    // F5 is still unbound and saves on the same frame.
    JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numSave);
}

TEST(JonesQuickSave, DeveloperGammaBindingOnF5TakesTheKey)
{
    sithControl_EnableDevControls(true);

    JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(0, JonesQuickSaveTest_numSave);

    JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
    JonesQuickSave_ProcessFrame();
    TEST_ASSERT_EQUAL_INT(1, JonesQuickSaveTest_numLoad);
}

TEST(JonesQuickSave, DisabledOrBlockedStateRefusesBothKeysUntilReleased)
{
    for ( int condition = 0; condition < 2; ++condition )
    {
        const int baseSave = JonesQuickSaveTest_numSave;
        const int baseLoad = JonesQuickSaveTest_numLoad;

        if ( condition == 0 )
        {
            jonesCog_g_bEnableGamesave = 0;
        }
        else
        {
            jonesCog_g_bEnableGamesave           = 1;
            JonesQuickSaveTest_bCanOpenPauseMenu = 0;
        }

        JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
        JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseSave, JonesQuickSaveTest_numSave);
        TEST_ASSERT_EQUAL_INT(baseLoad, JonesQuickSaveTest_numLoad);

        // Clearing the refusal while the keys stay held must not replay the old press.
        jonesCog_g_bEnableGamesave           = 1;
        JonesQuickSaveTest_bCanOpenPauseMenu = 1;
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseSave, JonesQuickSaveTest_numSave);
        TEST_ASSERT_EQUAL_INT(baseLoad, JonesQuickSaveTest_numLoad);

        JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
        JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
        JonesQuickSave_ProcessFrame();

        JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseSave + 1, JonesQuickSaveTest_numSave);
        JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
        JonesQuickSave_ProcessFrame();

        JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseLoad + 1, JonesQuickSaveTest_numLoad);
        JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
        JonesQuickSave_ProcessFrame();
    }
}

TEST(JonesQuickSave, PendingSaveOrRestoreRefusesBothKeysUntilReleased)
{
    const int aStates[2] = { SITHGAMESAVE_SAVE, SITHGAMESAVE_RESTORE };

    for ( size_t i = 0; i < STD_ARRAYLEN(aStates); ++i )
    {
        const int baseSave = JonesQuickSaveTest_numSave;
        const int baseLoad = JonesQuickSaveTest_numLoad;

        JonesQuickSaveTest_gamesaveState = aStates[i];
        JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
        JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseSave, JonesQuickSaveTest_numSave);
        TEST_ASSERT_EQUAL_INT(baseLoad, JonesQuickSaveTest_numLoad);

        JonesQuickSaveTest_gamesaveState = SITHGAMESAVE_NONE;
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseSave, JonesQuickSaveTest_numSave);
        TEST_ASSERT_EQUAL_INT(baseLoad, JonesQuickSaveTest_numLoad);

        JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
        JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
        JonesQuickSave_ProcessFrame();

        JonesQuickSaveTest_SetKey(STDKEY_F5, 1);
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseSave + 1, JonesQuickSaveTest_numSave);
        JonesQuickSaveTest_SetKey(STDKEY_F5, 0);
        JonesQuickSave_ProcessFrame();

        JonesQuickSaveTest_SetKey(STDKEY_F8, 1);
        JonesQuickSave_ProcessFrame();
        TEST_ASSERT_EQUAL_INT(baseLoad + 1, JonesQuickSaveTest_numLoad);
        JonesQuickSaveTest_SetKey(STDKEY_F8, 0);
        JonesQuickSave_ProcessFrame();
    }
}


TEST(JonesQuickSave, IsAllowedRequiresEnabledAndNoPendingSaveOrRestore)
{
    jonesCog_g_bEnableGamesave      = 1;
    JonesQuickSaveTest_gamesaveState = SITHGAMESAVE_NONE;
    TEST_ASSERT_TRUE(JonesQuickSave_IsAllowed());

    // Any non-zero value counts as enabled, like the original flag.
    jonesCog_g_bEnableGamesave = 3;
    TEST_ASSERT_TRUE(JonesQuickSave_IsAllowed());

    jonesCog_g_bEnableGamesave = 0;
    TEST_ASSERT_FALSE(JonesQuickSave_IsAllowed());

    jonesCog_g_bEnableGamesave = 1;
    const int aStates[2] = { SITHGAMESAVE_SAVE, SITHGAMESAVE_RESTORE };
    for ( size_t i = 0; i < STD_ARRAYLEN(aStates); ++i )
    {
        JonesQuickSaveTest_gamesaveState = aStates[i];
        TEST_ASSERT_FALSE(JonesQuickSave_IsAllowed());
    }

    JonesQuickSaveTest_gamesaveState = SITHGAMESAVE_NONE;
    TEST_ASSERT_TRUE(JonesQuickSave_IsAllowed());
}

TEST_GROUP_RUNNER(JonesQuickSave)
{
    RUN_TEST_CASE(JonesQuickSave, PressEdgeCallsSaveOnceAndHoldingDoesNotRepeat);
    RUN_TEST_CASE(JonesQuickSave, PressEdgeCallsLoadOnceAndHoldingDoesNotRepeat);
    RUN_TEST_CASE(JonesQuickSave, KeyHeldAcrossResetDoesNothingUntilReleased);
    RUN_TEST_CASE(JonesQuickSave, BothKeysOnOneFrameSaveOnly);
    RUN_TEST_CASE(JonesQuickSave, BoundKeyIsLeftToItsAction);
    RUN_TEST_CASE(JonesQuickSave, DeveloperGammaBindingOnF5TakesTheKey);
    RUN_TEST_CASE(JonesQuickSave, DisabledOrBlockedStateRefusesBothKeysUntilReleased);
    RUN_TEST_CASE(JonesQuickSave, PendingSaveOrRestoreRefusesBothKeysUntilReleased);
    RUN_TEST_CASE(JonesQuickSave, IsAllowedRequiresEnabledAndNoPendingSaveOrRestore);
}
