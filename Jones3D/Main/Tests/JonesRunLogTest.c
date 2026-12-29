// The game's side of the run log: which messages it takes (JonesRunLogFilter.c), and that the print
// functions it stands in front of still get everything (JonesRunLog.c). The run log itself, the
// display line and the config are replaced by the recording functions below.
#include <unity_fixture.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <Jones3D/Main/JonesRunLog.h>
#include <Jones3D/Main/JonesRunLogFilter.h>
#include <Jones3D/types.h>

#include <std/General/stdRunLog.h>
#include <std/General/stdUtil.h>

static char JonesRunLogTest_aRunLog[8192];  // "<level>:<text>|" per message
static char JonesRunLogTest_aGameLog[8192]; // "<function>:<text>|" per message
static int JonesRunLogTest_numDisplayLines;
static const char* JonesRunLogTest_pGraphics;

void J3DAPI JonesRunLogTest_Write(StdRunLogLevel level, const char* pText)
{
    const size_t len = strlen(JonesRunLogTest_aRunLog);
    snprintf(&JonesRunLogTest_aRunLog[len], sizeof(JonesRunLogTest_aRunLog) - len, "%d:%s|", (int)level, pText);
}

void JonesRunLogTest_WriteDisplay(void)
{
    ++JonesRunLogTest_numDisplayLines;
}

bool J3DAPI JonesRunLogTest_GetObjectText(const char* pKey, char* pDst, size_t size)
{
    if ( strcmp(pKey, "graphics") != 0 || !JonesRunLogTest_pGraphics )
    {
        return false;
    }

    snprintf(pDst, size, "%s", JonesRunLogTest_pGraphics);
    return true;
}

static int JonesRunLogTest_AppendGameLog(char function, const char* pFormat, va_list args)
{
    size_t len = strlen(JonesRunLogTest_aGameLog);
    len += (size_t)snprintf(&JonesRunLogTest_aGameLog[len], sizeof(JonesRunLogTest_aGameLog) - len, "%c:", function);
    len += (size_t)vsnprintf(&JonesRunLogTest_aGameLog[len], sizeof(JonesRunLogTest_aGameLog) - len, pFormat, args);
    snprintf(&JonesRunLogTest_aGameLog[len], sizeof(JonesRunLogTest_aGameLog) - len, "|");
    return 42;
}

static int J3DAPI JonesRunLogTest_PrintA(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    const int result = JonesRunLogTest_AppendGameLog('A', pFormat, args);
    va_end(args);
    return result;
}

static int J3DAPI JonesRunLogTest_PrintB(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    const int result = JonesRunLogTest_AppendGameLog('B', pFormat, args);
    va_end(args);
    return result;
}

static tHostServices JonesRunLogTest_MakeServices(void)
{
    tHostServices services = { 0 };
    services.pStatusPrint  = JonesRunLogTest_PrintA;
    services.pMessagePrint = JonesRunLogTest_PrintA;
    services.pWarningPrint = JonesRunLogTest_PrintA;
    services.pErrorPrint   = JonesRunLogTest_PrintA;
    services.pDebugPrint   = JonesRunLogTest_PrintA;
    return services;
}

TEST_GROUP(JonesRunLogFilter);

TEST_SETUP(JonesRunLogFilter)
{}

TEST_TEAR_DOWN(JonesRunLogFilter)
{}

static bool JonesRunLogTest_KeepsByDefault(StdRunLogLevel level, const char* pText)
{
    return JonesRunLogFilter_Keeps(level, pText, /*bDetailed=*/false, JONES_LOGLEVEL_VERBOSE);
}

TEST(JonesRunLogFilter, WarningsAndErrorsAlwaysStay)
{
    const char* apTexts[] = { "sithWeapon.c(1): x", "JonesHud.c(1): x", "sithMulti.c(1): x", "std3D.c(1): x", "" };
    for ( size_t i = 0; i < STD_ARRAYLEN(apTexts); ++i )
    {
        TEST_ASSERT_TRUE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_WARNING, apTexts[i]));
        TEST_ASSERT_TRUE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_ERROR, apTexts[i]));
        TEST_ASSERT_TRUE(JonesRunLogFilter_Keeps(STDRUNLOG_WARNING, apTexts[i], true, JONES_LOGLEVEL_ERROR));
    }
}

TEST(JonesRunLogFilter, StartupAndLoadingStay)
{
    TEST_ASSERT_TRUE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "sithWorld.c(350): Loading level ndy\\a.cnd.\n"));
    TEST_ASSERT_TRUE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "sithGamesave.c(490): Loading savegame a.nds.\n"));
    TEST_ASSERT_TRUE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "stdGob.c(67): Gob a.gob opened.\n"));
    TEST_ASSERT_TRUE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "JonesData.c(940): Game data: ...\n"));
    TEST_ASSERT_TRUE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "Sound without a source file\n"));
}

TEST(JonesRunLogFilter, WhatHappensWhilePlayingStaysOut)
{
    TEST_ASSERT_FALSE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "sithWeapon.c(1627): Quick whip: pressed\n"));
    TEST_ASSERT_FALSE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "sithPlayerActions.c(298): Activate hit\n"));
    TEST_ASSERT_FALSE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "JonesHud.c(1225): Interaction prompt: none\n"));
    TEST_ASSERT_FALSE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_STATUS, "JonesConsole.c(473): Game time 1\n"));
    TEST_ASSERT_FALSE(JonesRunLogTest_KeepsByDefault(STDRUNLOG_DEBUG, "stdGob.c(1): x\n"));
}

TEST(JonesRunLogFilter, TheDetailedLogAddsThemByLevel)
{
    const char* pText = "sithWeapon.c(1627): Quick whip: pressed\n";
    TEST_ASSERT_FALSE(JonesRunLogFilter_Keeps(STDRUNLOG_STATUS, pText, true, JONES_LOGLEVEL_ERROR));
    TEST_ASSERT_TRUE(JonesRunLogFilter_Keeps(STDRUNLOG_STATUS, pText, true, JONES_LOGLEVEL_NORMAL));
    TEST_ASSERT_TRUE(JonesRunLogFilter_Keeps(STDRUNLOG_STATUS, pText, true, JONES_LOGLEVEL_VERBOSE));
    TEST_ASSERT_FALSE(JonesRunLogFilter_Keeps(STDRUNLOG_DEBUG, pText, true, JONES_LOGLEVEL_NORMAL));
    TEST_ASSERT_TRUE(JonesRunLogFilter_Keeps(STDRUNLOG_DEBUG, pText, true, JONES_LOGLEVEL_VERBOSE));
}

TEST(JonesRunLogFilter, WhatPlayersTypeStaysOutOfTheDetailedLogToo)
{
    const char* apTexts[] = { "sithConsole.c(234): someone says 'hi'\n", "sithMulti.c(1): x\n", "sithComm.c(1): x\n" };
    for ( size_t i = 0; i < STD_ARRAYLEN(apTexts); ++i )
    {
        TEST_ASSERT_FALSE(JonesRunLogFilter_Keeps(STDRUNLOG_STATUS, apTexts[i], true, JONES_LOGLEVEL_VERBOSE));
        TEST_ASSERT_FALSE(JonesRunLogFilter_Keeps(STDRUNLOG_DEBUG, apTexts[i], true, JONES_LOGLEVEL_VERBOSE));
    }
}

TEST_GROUP_RUNNER(JonesRunLogFilter)
{
    RUN_TEST_CASE(JonesRunLogFilter, WarningsAndErrorsAlwaysStay);
    RUN_TEST_CASE(JonesRunLogFilter, StartupAndLoadingStay);
    RUN_TEST_CASE(JonesRunLogFilter, WhatHappensWhilePlayingStaysOut);
    RUN_TEST_CASE(JonesRunLogFilter, TheDetailedLogAddsThemByLevel);
    RUN_TEST_CASE(JonesRunLogFilter, WhatPlayersTypeStaysOutOfTheDetailedLogToo);
}

TEST_GROUP(JonesRunLog);

TEST_SETUP(JonesRunLog)
{
    JonesRunLogTest_aRunLog[0]      = '\0';
    JonesRunLogTest_aGameLog[0]     = '\0';
    JonesRunLogTest_numDisplayLines = 0;
    JonesRunLogTest_pGraphics       = NULL;
}

TEST_TEAR_DOWN(JonesRunLog)
{}

TEST(JonesRunLog, EveryPrintFunctionFeedsBothLogs)
{
    tHostServices services = JonesRunLogTest_MakeServices();
    JonesRunLog_Install(&services, /*bDetailed=*/true, JONES_LOGLEVEL_VERBOSE);

    TEST_ASSERT_EQUAL_INT(42, services.pStatusPrint("s%d 100%%", 1));
    services.pMessagePrint("m");
    services.pWarningPrint("w");
    services.pErrorPrint("e");
    services.pDebugPrint("d");

    TEST_ASSERT_EQUAL_STRING("1:s1 100%|1:m|2:w|3:e|0:d|", JonesRunLogTest_aRunLog);
    TEST_ASSERT_EQUAL_STRING("A:s1 100%|A:m|A:w|A:e|A:d|", JonesRunLogTest_aGameLog);
}

TEST(JonesRunLog, WhatTheFilterDropsStillReachesTheGameLog)
{
    tHostServices services = JonesRunLogTest_MakeServices();
    JonesRunLog_Install(&services, /*bDetailed=*/false, JONES_LOGLEVEL_VERBOSE);

    services.pStatusPrint("%s", "sithWeapon.c(1): %d");
    services.pDebugPrint("d");

    TEST_ASSERT_EQUAL_STRING("", JonesRunLogTest_aRunLog);
    TEST_ASSERT_EQUAL_STRING("A:sithWeapon.c(1): %d|A:d|", JonesRunLogTest_aGameLog);
}

TEST(JonesRunLog, InstallingAgainCoversReplacedFunctionsOnce)
{
    tHostServices services = JonesRunLogTest_MakeServices();
    JonesRunLog_Install(&services, false, JONES_LOGLEVEL_NORMAL);
    services.pErrorPrint   = JonesRunLogTest_PrintB;
    services.pWarningPrint = NULL;
    JonesRunLog_Install(&services, false, JONES_LOGLEVEL_NORMAL);

    services.pErrorPrint("e");
    services.pStatusPrint("s");
    TEST_ASSERT_EQUAL_INT(0, services.pWarningPrint("w"));

    TEST_ASSERT_EQUAL_STRING("3:e|1:s|2:w|", JonesRunLogTest_aRunLog);
    TEST_ASSERT_EQUAL_STRING("B:e|A:s|", JonesRunLogTest_aGameLog);
}

TEST(JonesRunLog, SettingsAreWrittenWhenTheyChange)
{
    JonesRunLogTest_pGraphics = "{\"width\": 1}";
    JonesRunLog_WriteSettings();
    JonesRunLog_WriteDisplay();
    TEST_ASSERT_EQUAL_STRING("1:Settings in Jones.cfg, others at their default: graphics {\"width\": 1}, "
        "engine.renderer none|", JonesRunLogTest_aRunLog);
    TEST_ASSERT_EQUAL_INT(1, JonesRunLogTest_numDisplayLines);

    JonesRunLogTest_aRunLog[0] = '\0';
    JonesRunLogTest_pGraphics  = "{\"width\": 2}";
    JonesRunLog_WriteDisplay();
    TEST_ASSERT_EQUAL_STRING("1:Settings in Jones.cfg, others at their default: graphics {\"width\": 2}, "
        "engine.renderer none|", JonesRunLogTest_aRunLog);
    TEST_ASSERT_EQUAL_INT(2, JonesRunLogTest_numDisplayLines);
}

TEST_GROUP_RUNNER(JonesRunLog)
{
    RUN_TEST_CASE(JonesRunLog, EveryPrintFunctionFeedsBothLogs);
    RUN_TEST_CASE(JonesRunLog, WhatTheFilterDropsStillReachesTheGameLog);
    RUN_TEST_CASE(JonesRunLog, InstallingAgainCoversReplacedFunctionsOnce);
    RUN_TEST_CASE(JonesRunLog, SettingsAreWrittenWhenTheyChange);
}
