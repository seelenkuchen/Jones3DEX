#include <unity_fixture.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Jones3D/Display/JonesConsole.h>
#include <Jones3D/Display/JonesDisplay.h>
#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Main/JonesMainSys.h>
#include <Jones3D/Play/jonesCog.h>
#include <Jones3D/Play/jonesInventory.h>
#include <sith/Cog/sithCogParse.h>
#include <sith/Dss/sithGamesave.h>
#include <sith/Dss/sithGamesaveSys.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithMain.h>
#include <sith/Main/sithString.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdPlatform.h>
#include <std/General/stdUserDir.h>
#include <std/General/stdUtil.h>
#include <std/types.h>

#ifdef _WIN32
#include <direct.h>
#define JONESMAIN_TEST_MKDIR(path) _mkdir(path)
#define JONESMAIN_TEST_RMDIR(path) _rmdir(path)
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#define JONESMAIN_TEST_MKDIR(path) mkdir((path), 0700)
#define JONESMAIN_TEST_RMDIR(path) rmdir(path)
#endif

TEST_GROUP(JonesMain);

static tHostServices JonesMainTest_hostServices;
static bool JonesMainTest_bSaveEnv;

static int J3DAPI JonesMainTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI JonesMainTest_NoAssert(const char* pCondition, const char* pFile, int line)
{
    (void)pCondition;
    (void)pFile;
    (void)line;
}

static tFileHandle J3DAPI JonesMainTest_FileOpen(const char* pFilename, const char* pMode)
{
    FILE* pFile = NULL;
    if ( fopen_s(&pFile, pFilename, pMode) != 0 )
    {
        return 0;
    }
    return (tFileHandle)(uintptr_t)pFile;
}

static int J3DAPI JonesMainTest_FileClose(tFileHandle fh)
{
    return fclose((FILE*)(uintptr_t)fh);
}

static size_t J3DAPI JonesMainTest_FileRead(tFileHandle fh, void* pData, size_t size)
{
    return fread(pData, 1u, size, (FILE*)(uintptr_t)fh);
}

static char* J3DAPI JonesMainTest_FileGets(tFileHandle fh, char* pStr, size_t size)
{
    return fgets(pStr, (int)size, (FILE*)(uintptr_t)fh);
}

// Added: the quick restore failure case fails while skipping the thumbnail.
static int J3DAPI JonesMainTest_FileSeek(tFileHandle fh, int offset, int origin)
{
    (void)fh;
    (void)offset;
    (void)origin;
    return 1;
}

static void JonesMainTest_WriteBytesFile(const char* pPath, const void* pData, size_t size)
{
    FILE* pFile = NULL;
    TEST_ASSERT_EQUAL_INT(0, fopen_s(&pFile, pPath, "wb"));
    TEST_ASSERT_NOT_NULL(pFile);
    TEST_ASSERT_EQUAL_size_t(size, fwrite(pData, 1u, size, pFile));
    TEST_ASSERT_EQUAL_INT(0, fclose(pFile));
}

static void JonesMainTest_WriteTextFile(const char* pPath, const char* pText)
{
    JonesMainTest_WriteBytesFile(pPath, pText, strlen(pText));
}

static void JonesMainTest_WriteSaveHeader(const char* pPath, int32_t bThumbnail)
{
    NdsHeader header;
    memset(&header, 0, sizeof(header));
    header.version    = SITHSAVEGAME_FILEVERSION;
    header.bThumbnail = bThumbnail;
    STD_STRCPY(header.aLevelFilename, "OTHER.ny");
    JonesMainTest_WriteBytesFile(pPath, &header, sizeof(header));
}

// Added: the quick load tests need a save directory, the quick save prefix and real file access.
// The game string tables come from the working directory, so the test writes minimal ones there.
// The file host services use the C stream directly, so the tests need no platform column.
static void JonesMainTest_BeginSaveEnv(void)
{
    memset(&JonesMainTest_hostServices, 0, sizeof(JonesMainTest_hostServices));
    stdPlatform_InitServices(&JonesMainTest_hostServices);
    JonesMainTest_hostServices.pAssert       = JonesMainTest_NoAssert;
    JonesMainTest_hostServices.pStatusPrint  = JonesMainTest_Print;
    JonesMainTest_hostServices.pMessagePrint = JonesMainTest_Print;
    JonesMainTest_hostServices.pWarningPrint = JonesMainTest_Print;
    JonesMainTest_hostServices.pErrorPrint   = JonesMainTest_Print;
    JonesMainTest_hostServices.pDebugPrint   = JonesMainTest_Print;
    JonesMainTest_hostServices.pFileOpen     = JonesMainTest_FileOpen;
    JonesMainTest_hostServices.pFileClose    = JonesMainTest_FileClose;
    JonesMainTest_hostServices.pFileRead     = JonesMainTest_FileRead;
    JonesMainTest_hostServices.pFileGets     = JonesMainTest_FileGets;
    JonesMainTest_hostServices.pFileSeek     = JonesMainTest_FileSeek;

    sithString_Shutdown();
    sithMain_ResetGlobals();
    std_g_pHS  = &JonesMainTest_hostServices;
    sith_g_pHS = &JonesMainTest_hostServices;
    sithGamesave_ResetGlobals();
    stdUserDir_Reset();
    JonesMainTest_bSaveEnv = true;
    sithWorld_g_pCurrentWorld = NULL;

    (void)JONESMAIN_TEST_MKDIR("misc");
    JonesMainTest_WriteTextFile("misc/voiceStrings.uni", "MSGS 0\nEND\n");
    JonesMainTest_WriteTextFile("misc/sithStrings.uni",
        "MSGS 4\n"
        "\"SITHSTRING_SAVEGAMES\" 0 \"SaveGames\"\n"
        "\"SITHSTRING_SHOTS\" 0 \"ScreenShots\"\n"
        "\"SITHSTRING_QUICK\" 0 \"QUICKSAVE\"\n"
        "\"SITHSTRING_AUTO\" 0 \"start_\"\n"
        "END\n");
    TEST_ASSERT_EQUAL_INT(0, sithString_Startup());
}

static void JonesMainTest_EndSaveEnv(void)
{
    if ( !JonesMainTest_bSaveEnv )
    {
        return;
    }

    JonesMainTest_bSaveEnv = false;
    sithString_Shutdown();
    sithGamesave_ResetGlobals();
    sithMain_ResetGlobals();
    stdUserDir_Reset();
    remove("misc/voiceStrings.uni");
    remove("misc/sithStrings.uni");
    JONESMAIN_TEST_RMDIR("misc");
    remove("SaveGames/QUICKSAVE.nds");
    remove("SaveGames/OTHER.nds");
    JONESMAIN_TEST_RMDIR("SaveGames");
    sithWorld_g_pCurrentWorld = NULL;
    std_g_pHS  = NULL;
    sith_g_pHS = NULL;
}

TEST_SETUP(JonesMain)
{
    sithPlayer_g_pLocalPlayerThing = NULL;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithWorld_g_bLoading              = 0;
    jonesCog_g_bMenuVisible           = 0;
    JonesConsole_g_bVisible           = 0;
    JonesHud_EnableMenu(1);
}

TEST_TEAR_DOWN(JonesMain)
{
    JonesMainTest_EndSaveEnv();
}

static SithThing JonesMainTest_player;

static void JonesMainTest_SetPlayer(unsigned int flags)
{
    memset(&JonesMainTest_player, 0, sizeof(JonesMainTest_player));
    JonesMainTest_player.flags     = flags;
    sithPlayer_g_pLocalPlayerThing = &JonesMainTest_player;
}

static void JonesMainTest_BuildMode(StdVideoMode* pMode, uint32_t width, uint32_t height, uint32_t bpp, uint32_t refreshRate)
{
    STD_ZEROMEM(pMode, sizeof(StdVideoMode));
    pMode->rasterInfo.width         = width;
    pMode->rasterInfo.height        = height;
    pMode->rasterInfo.colorInfo.bpp = bpp;
    pMode->refreshRate              = refreshRate;
}

static void JonesMainTest_BuildDisplayInfo(StdDisplayInfo* pDisplay, StdVideoMode* aModes, size_t numModes)
{
    STD_ZEROMEM(pDisplay, sizeof(StdDisplayInfo));
    pDisplay->numModes = numModes;
    pDisplay->aModes   = aModes;
}

TEST(JonesMain, TestFirstRunModeUsesTheDesktopForMissingKeys)
{
    StdVideoMode desktop;
    JonesMainTest_BuildMode(&desktop, 1920, 1080, 32, 60);

    int width  = 0;
    int height = 0;
    JonesDisplay_ResolveFirstRunMode(&desktop, 0, 0, 0, 0, &width, &height);

    TEST_ASSERT_EQUAL_INT(1920, width);
    TEST_ASSERT_EQUAL_INT(1080, height);
}

TEST(JonesMain, TestFirstRunModeKeepsAnExistingJonesCfgSize)
{
    StdVideoMode desktop;
    JonesMainTest_BuildMode(&desktop, 1920, 1080, 32, 60);

    int width  = 0;
    int height = 0;
    JonesDisplay_ResolveFirstRunMode(&desktop, 1, 1280, 1, 720, &width, &height);

    TEST_ASSERT_EQUAL_INT(1280, width);
    TEST_ASSERT_EQUAL_INT(720, height);

    // Each key is independent: only a missing one takes the desktop's value.
    JonesDisplay_ResolveFirstRunMode(&desktop, 1, 1280, 0, 0, &width, &height);
    TEST_ASSERT_EQUAL_INT(1280, width);
    TEST_ASSERT_EQUAL_INT(1080, height);
}

TEST(JonesMain, TestFirstRunModeWithoutADesktopKeeps640x480)
{
    int width  = 0;
    int height = 0;
    JonesDisplay_ResolveFirstRunMode(NULL, 0, 0, 0, 0, &width, &height);

    TEST_ASSERT_EQUAL_INT(640, width);
    TEST_ASSERT_EQUAL_INT(480, height);
}

TEST(JonesMain, TestExactMatchAtRequestedRateAfterOtherRate)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 800, 600, 32, 75);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 60);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(1u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestZeroRefreshRateCountsAsExact)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 800, 600, 32, 75);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 0);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(1u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestReportedMissingRefreshRateBug)
{
    StdVideoMode aModes[3] = { 0 };
    JonesMainTest_BuildMode(&aModes[0], 320, 200, 16, 165);
    JonesMainTest_BuildMode(&aModes[1], 640, 480, 32, 165);
    JonesMainTest_BuildMode(&aModes[2], 2560, 1440, 32, 165);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 2560, 1440, 32, 60);

    TEST_ASSERT_EQUAL_size_t(2u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestSameSizeClosestRate)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 800, 600, 32, 144);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 75);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(1u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestClosestRateNoUnsignedWraparound)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 800, 600, 32, 240);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 30);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 200);

    TEST_ASSERT_EQUAL_size_t(0u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestClosestRateNoUnsignedWraparound_LowFirst)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 800, 600, 32, 30);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 100);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    // A naive mode - requested unsigned distance wraps huge for the 30 Hz mode, so the 100 Hz mode wins.
    TEST_ASSERT_EQUAL_size_t(0u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestClosestRateTieKeepsFirstListed)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 800, 600, 32, 30);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 90);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(0u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestSameSizeOtherRateBeatsOtherSizeMatchRate)
{
    StdVideoMode aModes[3] = { 0 };
    JonesMainTest_BuildMode(&aModes[0], 800, 600, 32, 75);
    JonesMainTest_BuildMode(&aModes[1], 640, 480, 32, 60);
    JonesMainTest_BuildMode(&aModes[2], 640, 480, 16, 60);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(0u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestSizeAbsentRateAvailable)
{
    StdVideoMode aModes[3] = { 0 };
    JonesMainTest_BuildMode(&aModes[0], 640, 480, 32, 165);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 60);
    JonesMainTest_BuildMode(&aModes[2], 800, 600, 16, 60);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 1024, 768, 32, 60);

    TEST_ASSERT_EQUAL_size_t(1u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestSizeAbsentRateAbsent)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 640, 480, 32, 85);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 32, 165);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 1024, 768, 32, 120);

    TEST_ASSERT_EQUAL_size_t(1u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestOtherBppNotSelected)
{
    StdVideoMode aModes[3] = { 0 };
    JonesMainTest_BuildMode(&aModes[0], 640, 480, 32, 60);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 16, 60);
    JonesMainTest_BuildMode(&aModes[2], 1024, 768, 32, 60);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(2u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestNoModeAtRequestedBpp)
{
    StdVideoMode aModes[2];
    JonesMainTest_BuildMode(&aModes[0], 640, 480, 16, 60);
    JonesMainTest_BuildMode(&aModes[1], 800, 600, 16, 60);

    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, aModes, STD_ARRAYLEN(aModes));

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(0u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestEmptyModeList)
{
    StdDisplayInfo displayInfo;
    JonesMainTest_BuildDisplayInfo(&displayInfo, NULL, 0);

    StdDisplayInfo aDisplayInfos[1] = { displayInfo };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(0u, JonesMain_FindClosestVideoMode(&env, &requested, 0));
}

TEST(JonesMain, TestNullColumnNeverDefersStartModes)
{
    // Added: the Null column keeps every start-mode dialog where it always ran (ADR-0026).
    for ( int startMode = JONES_STARTMODE_STARTGAME; startMode <= JONES_STARTMODE_MAINMENU;
        ++startMode )
    {
        TEST_ASSERT_EQUAL_INT(0, jonesConfig_DefersStartMode(startMode));
    }
}

TEST(JonesMain, TestUsesRequestedDeviceModes)
{
    StdVideoMode aModesFirst[1];
    JonesMainTest_BuildMode(&aModesFirst[0], 800, 600, 32, 165);

    StdVideoMode aModesSecond[2] = { 0 };
    JonesMainTest_BuildMode(&aModesSecond[0], 640, 480, 32, 60);
    JonesMainTest_BuildMode(&aModesSecond[1], 800, 600, 32, 60);

    StdDisplayInfo displayInfoFirst;
    JonesMainTest_BuildDisplayInfo(&displayInfoFirst, aModesFirst, STD_ARRAYLEN(aModesFirst));
    StdDisplayInfo displayInfoSecond;
    JonesMainTest_BuildDisplayInfo(&displayInfoSecond, aModesSecond, STD_ARRAYLEN(aModesSecond));

    StdDisplayInfo aDisplayInfos[2] = { displayInfoFirst, displayInfoSecond };
    StdDisplayEnvironment env;
    env.numInfos      = STD_ARRAYLEN(aDisplayInfos);
    env.aDisplayInfos = aDisplayInfos;

    StdVideoMode requested;
    JonesMainTest_BuildMode(&requested, 800, 600, 32, 60);

    TEST_ASSERT_EQUAL_size_t(1u, JonesMain_FindClosestVideoMode(&env, &requested, 1));
}

TEST(JonesMain, TestPauseMenuNeedsAPlayer)
{
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());
}

TEST(JonesMain, TestPauseMenuOpensInPlay)
{
    JonesMainTest_SetPlayer(0);
    TEST_ASSERT_EQUAL_INT(1, JonesMain_CanOpenPauseMenu());
}

TEST(JonesMain, TestPauseMenuStaysClosedInEachBlockingState)
{
    JonesMainTest_SetPlayer(0);

    sithPlayerControls_g_bCutsceneMode = 1;
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());
    sithPlayerControls_g_bCutsceneMode = 0;

    sithWorld_g_bLoading = 1;
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());
    sithWorld_g_bLoading = 0;

    jonesCog_g_bMenuVisible = 1;
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());
    jonesCog_g_bMenuVisible = 0;

    JonesConsole_g_bVisible = 1;
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());
    JonesConsole_g_bVisible = 0;

    JonesHud_EnableMenu(0);
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());
    JonesHud_EnableMenu(1);

    TEST_ASSERT_EQUAL_INT(1, JonesMain_CanOpenPauseMenu());
}

TEST(JonesMain, TestNullPauseMenuAnswersAtOnce)
{
    TEST_ASSERT_EQUAL_INT(2, jonesConfig_ShowPauseMenu(NULL));
}

TEST(JonesMain, TestPauseMenuStaysClosedForDeadOrDyingPlayer)
{
    JonesMainTest_SetPlayer(SITH_TF_DYING);
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());

    JonesMainTest_SetPlayer(SITH_TF_DESTROYED);
    TEST_ASSERT_EQUAL_INT(0, JonesMain_CanOpenPauseMenu());
}

TEST(JonesMain, TestLevelStatisticTimeKeepsStoredHoursAbove255)
{
    SithLevelStatistic stats;
    memset(&stats, 0, sizeof(stats));
    stats.elapsedTime = 300u << 8; // 300 hours, 0 minutes

    jonesInventory_UpdateLevelStatisticTime(0, &stats, 0, 0);

    // Fixed: the original truncated the stored and total hours to 8 bits.
    TEST_ASSERT_EQUAL_UINT(300, stats.elapsedTime >> 8);
    TEST_ASSERT_EQUAL_UINT(0, stats.elapsedTime & 0xFF);
}

TEST(JonesMain, TestCogParserLabelsStartOverAfterReset)
{
    // The label and syntax-tree counters are file statics, so a second in-process run needs the
    // reset to bring them back to their start values.
    sithCogParse_ResetGlobals();
    TEST_ASSERT_EQUAL_UINT32(1u, sithCogParse_GetNextLabel());
    TEST_ASSERT_EQUAL_UINT32(2u, sithCogParse_GetNextLabel());
    TEST_ASSERT_EQUAL_UINT32(3u, sithCogParse_GetNextLabel());

    sithCogParse_ResetGlobals();
    TEST_ASSERT_EQUAL_UINT32(1u, sithCogParse_GetNextLabel());
}

TEST(JonesMain, TestQuickSaveTextTimerExpiresAfterOneSecondGameTime)
{
    sithTime_g_msecGameTime = 12000;
    JonesMainSys_StartQuickSaveTimer(NULL);

    // Not before one second of game time has passed.
    sithTime_g_msecGameTime = 12999;
    TEST_ASSERT_FALSE(JonesMainSys_TakeQuickSaveTimerExpired());

    // At one second the timer reports the expiry and disarms itself.
    sithTime_g_msecGameTime = 13000;
    TEST_ASSERT_TRUE(JonesMainSys_TakeQuickSaveTimerExpired());

    // It reports exactly once; later frames do not clear the flag again.
    TEST_ASSERT_FALSE(JonesMainSys_TakeQuickSaveTimerExpired());
}

// Added: the intro movie keeps its 4:3 aspect instead of stretching to the canvas. A 640x480
// bitmap fills a 4:3 canvas, pillarboxes on wider ones and letterboxes on a taller one.
static void JonesMainTest_CheckMovieDestination(uint32_t bitmapWidth, uint32_t bitmapHeight,
    uint32_t screenWidth, uint32_t screenHeight, int expectedX, int expectedY, int expectedWidth, int expectedHeight)
{
    int x = -1;
    int y = -1;
    int width = -1;
    int height = -1;
    JonesMain_GetMovieDestination(bitmapWidth, bitmapHeight, screenWidth, screenHeight, &x, &y, &width, &height);

    TEST_ASSERT_EQUAL_INT(expectedX, x);
    TEST_ASSERT_EQUAL_INT(expectedY, y);
    TEST_ASSERT_EQUAL_INT(expectedWidth, width);
    TEST_ASSERT_EQUAL_INT(expectedHeight, height);
}

TEST(JonesMain, MovieDestinationFillsAFourByThreeCanvas)
{
    JonesMainTest_CheckMovieDestination(640, 480, 1024, 768, 0, 0, 1024, 768);
}

TEST(JonesMain, MovieDestinationPillarboxesAtSixteenByNine)
{
    JonesMainTest_CheckMovieDestination(640, 480, 1280, 720, 160, 0, 960, 720);
}

TEST(JonesMain, MovieDestinationPillarboxesAtTwentyOneByNine)
{
    JonesMainTest_CheckMovieDestination(640, 480, 1680, 720, 360, 0, 960, 720);
}

TEST(JonesMain, MovieDestinationLetterboxesATallCanvas)
{
    JonesMainTest_CheckMovieDestination(640, 480, 640, 800, 0, 160, 640, 480);
}

TEST(JonesMain, MovieDestinationTreatsZeroSizesAsTheWholeCanvas)
{
    JonesMainTest_CheckMovieDestination(0, 0, 1280, 720, 0, 0, 1280, 720);
}

// Added: F8 with no quick save file does nothing and leaves saving enabled.
TEST(JonesMain, TestQuickLoadWithoutAFileKeepsSavingEnabled)
{
    JonesMainTest_BeginSaveEnv();
    jonesCog_g_bEnableGamesave = 1;

    JonesMain_OnQuickLoadKey();

    TEST_ASSERT_EQUAL_INT(1, jonesCog_g_bEnableGamesave);
    const char* pFilename = NULL;
    TEST_ASSERT_EQUAL_INT(SITHGAMESAVE_NONE, sithGamesave_GetState(&pFilename));
}

// Added: a damaged or empty quick save file is refused, never falls back to another last save,
// and restores the exact gamesave flag.
TEST(JonesMain, TestQuickLoadDamagedFileIgnoresLastSaveAndKeepsFlag)
{
    static const char* const aContents[] = { "", "damaged" };
    static SithWorld unusedWorld;

    JonesMainTest_BeginSaveEnv();
    TEST_ASSERT_EQUAL_INT(0, JONESMAIN_TEST_MKDIR("SaveGames"));
    JonesMainTest_WriteSaveHeader("SaveGames/OTHER.nds", 0);
    stdUtil_StringCopy((char*)sithGamesave_GetLastFilename(), STDUSERDIR_MAXPATH, "SaveGames/OTHER.nds");
    sithWorld_g_pCurrentWorld = &unusedWorld;

    for ( size_t i = 0; i < STD_ARRAYLEN(aContents); ++i )
    {
        JonesMainTest_WriteTextFile("SaveGames/QUICKSAVE.nds", aContents[i]);

        jonesCog_g_bEnableGamesave = 3;
        JonesMain_OnQuickLoadKey();

        TEST_ASSERT_EQUAL_INT(3, jonesCog_g_bEnableGamesave);
        const char* pFilename = NULL;
        TEST_ASSERT_EQUAL_INT(SITHGAMESAVE_NONE, sithGamesave_GetState(&pFilename));
    }
}

// Added: a Restore failure leaves the current level running and restores the exact flag.
TEST(JonesMain, TestQuickLoadFailedRestoreKeepsLevelAndFlag)
{
    JonesMainTest_BeginSaveEnv();
    TEST_ASSERT_EQUAL_INT(0, JONESMAIN_TEST_MKDIR("SaveGames"));
    JonesMainTest_WriteSaveHeader("SaveGames/QUICKSAVE.nds", 1);
    jonesCog_g_bEnableGamesave = 2;

    JonesMain_OnQuickLoadKey();

    TEST_ASSERT_EQUAL_INT(2, jonesCog_g_bEnableGamesave);
    const char* pFilename = NULL;
    TEST_ASSERT_EQUAL_INT(SITHGAMESAVE_NONE, sithGamesave_GetState(&pFilename));
}

// Added: Escape typed into the open console closes it instead of being put in the command line.
TEST(JonesMain, TestOnCharEscapeClosesTheConsole)
{
    JonesConsole_g_bVisible = 1;

    JonesMain_OnChar(0x1B);

    TEST_ASSERT_EQUAL_INT(0, JonesConsole_g_bVisible);
}

TEST_GROUP_RUNNER(JonesMain)
{
    RUN_TEST_CASE(JonesMain, TestFirstRunModeUsesTheDesktopForMissingKeys);
    RUN_TEST_CASE(JonesMain, TestFirstRunModeKeepsAnExistingJonesCfgSize);
    RUN_TEST_CASE(JonesMain, TestFirstRunModeWithoutADesktopKeeps640x480);
    RUN_TEST_CASE(JonesMain, TestExactMatchAtRequestedRateAfterOtherRate);
    RUN_TEST_CASE(JonesMain, TestZeroRefreshRateCountsAsExact);
    RUN_TEST_CASE(JonesMain, TestReportedMissingRefreshRateBug);
    RUN_TEST_CASE(JonesMain, TestSameSizeClosestRate);
    RUN_TEST_CASE(JonesMain, TestClosestRateNoUnsignedWraparound);
    RUN_TEST_CASE(JonesMain, TestClosestRateNoUnsignedWraparound_LowFirst);
    RUN_TEST_CASE(JonesMain, TestClosestRateTieKeepsFirstListed);
    RUN_TEST_CASE(JonesMain, TestSameSizeOtherRateBeatsOtherSizeMatchRate);
    RUN_TEST_CASE(JonesMain, TestSizeAbsentRateAvailable);
    RUN_TEST_CASE(JonesMain, TestSizeAbsentRateAbsent);
    RUN_TEST_CASE(JonesMain, TestOtherBppNotSelected);
    RUN_TEST_CASE(JonesMain, TestNoModeAtRequestedBpp);
    RUN_TEST_CASE(JonesMain, TestEmptyModeList);
    RUN_TEST_CASE(JonesMain, TestNullColumnNeverDefersStartModes);
    RUN_TEST_CASE(JonesMain, TestUsesRequestedDeviceModes);
    RUN_TEST_CASE(JonesMain, TestPauseMenuNeedsAPlayer);
    RUN_TEST_CASE(JonesMain, TestPauseMenuOpensInPlay);
    RUN_TEST_CASE(JonesMain, TestPauseMenuStaysClosedInEachBlockingState);
    RUN_TEST_CASE(JonesMain, TestNullPauseMenuAnswersAtOnce);
    RUN_TEST_CASE(JonesMain, TestPauseMenuStaysClosedForDeadOrDyingPlayer);
    RUN_TEST_CASE(JonesMain, TestLevelStatisticTimeKeepsStoredHoursAbove255);
    RUN_TEST_CASE(JonesMain, TestCogParserLabelsStartOverAfterReset);
    RUN_TEST_CASE(JonesMain, TestQuickSaveTextTimerExpiresAfterOneSecondGameTime);
    RUN_TEST_CASE(JonesMain, MovieDestinationFillsAFourByThreeCanvas);
    RUN_TEST_CASE(JonesMain, MovieDestinationPillarboxesAtSixteenByNine);
    RUN_TEST_CASE(JonesMain, MovieDestinationPillarboxesAtTwentyOneByNine);
    RUN_TEST_CASE(JonesMain, MovieDestinationLetterboxesATallCanvas);
    RUN_TEST_CASE(JonesMain, MovieDestinationTreatsZeroSizesAsTheWholeCanvas);
    RUN_TEST_CASE(JonesMain, TestQuickLoadWithoutAFileKeepsSavingEnabled);
    RUN_TEST_CASE(JonesMain, TestQuickLoadDamagedFileIgnoresLastSaveAndKeepsFlag);
    RUN_TEST_CASE(JonesMain, TestQuickLoadFailedRestoreKeepsLevelAndFlag);
    RUN_TEST_CASE(JonesMain, TestOnCharEscapeClosesTheConsole);
}
