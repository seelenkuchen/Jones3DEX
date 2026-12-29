// The program's run log with everything that feeds it: Babylon's log, the game log and the lines
// about system, device and display. A program has one such log, so one test runs a whole session.
#include <unity_fixture.h>

#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include <babylon/files/NullFileSystem.h>
#include <babylon/log/Log.h>
#include <babylon/render/Device.h>

#include <j3dcore/Tests/j3dTest.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdRunLogBabylon.h>
#include <std/General/std.h>
#include <std/General/stdRunLog.h>
#include <std/types.h>

#include "stdRunLogTestSupport.h"

TEST_GROUP(stdRunLogBabylon);

// The executable compiles the run log and the log sink, but not the display, the adapter context and
// General/std.c; these stand in for them.
extern "C"
{
    tHostServices* std_g_pHS = nullptr;
}

extern "C" void J3DAPI stdPrintf(tPrintfFunc pfPrint, const char*, unsigned int, const char* format, ...)
{
    if ( !pfPrint )
    {
        return;
    }

    char aBuffer[2048];
    va_list args;
    va_start(args, format);
    vsnprintf(aBuffer, sizeof(aBuffer), format, args);
    va_end(args);
    pfPrint("%s", aBuffer);
}

extern "C" void J3DAPI stdDisplay_GetBackBufferSize(uint32_t* pWidth, uint32_t* pHeight)
{
    *pWidth  = 640;
    *pHeight = 480;
}

StdBabylonContext* stdBabylon_GetContext()
{
    return nullptr;
}

namespace
{
    std::filesystem::path directory;
    int                   numGameWarnings = 0;

    // The game log's writer, which passes everything on to the run log as the game's does.
    int J3DAPI PrintWarning(const char* pFormat, ...)
    {
        char aBuffer[2048];
        va_list args;
        va_start(args, pFormat);
        vsnprintf(aBuffer, sizeof(aBuffer), pFormat, args);
        va_end(args);
        ++numGameWarnings;
        stdRunLog_Write(STDRUNLOG_WARNING, aBuffer);
        return 0;
    }
}

TEST_SETUP(stdRunLogBabylon)
{
    directory = stdRunLogTest_MakeDirectory();
    J3DTest_Startup();
    std_g_pHS = J3DTest_GetHostServices();
    std_g_pHS->pWarningPrint = PrintWarning;
}

TEST_TEAR_DOWN(stdRunLogBabylon)
{
    stdBabylon_DetachLogSink();
    std_g_pHS = nullptr;
    J3DTest_Shutdown();
    stdRunLogTest_RemoveDirectory();
}

TEST(stdRunLogBabylon, ASessionCollectsEverySourceOnce)
{
    TEST_ASSERT_EQUAL_STRING("", stdRunLog_GetPath());
    {
        babylon::files::NullFileSystem fileSystem; // its home is /user/
        StdRunLogSession session(fileSystem);
        stdBabylon_AttachLogSink();

        babylon::log::warning("platform: early, in /user/x");
        session.Open(directory.string());
        TEST_ASSERT_EQUAL_STRING((directory / "JonesLog.txt").string().c_str(), stdRunLog_GetPath());

        babylon::log::warning("render: the draw is refused");
        babylon::log::debug("render: not for the log");
        STDLOG_WARNING("from the game, in %s/save.nds\n", directory.string().c_str());
        stdRunLog_Write(STDRUNLOG_STATUS, NULL);
        stdRunLog_Write(STDRUNLOG_STATUS, "");

        babylon::render::DeviceInfo info;
        info.backend       = "test";
        info.adapterName   = "Card 9000";
        info.driverVersion = "1.2";
        stdRunLog_WriteDevice(info);
        stdRunLog_WriteDisplay();
    }

    // The game log got the three warnings; the run log has each of them once.
    TEST_ASSERT_EQUAL_INT(3, numGameWarnings);

    // Without the time stamps, "[    0.000] ".
    std::vector<std::string> lines = stdRunLogTest_SplitLines(stdRunLogTest_ReadFile(directory / "JonesLog.txt"));
    for ( std::string& line : lines )
    {
        TEST_ASSERT_TRUE(line.size() > 12 && line[0] == '[' && line[10] == ']');
        line.erase(0, 12);
    }

    TEST_ASSERT_EQUAL_UINT64(10, lines.size());
    TEST_ASSERT_TRUE(lines[0].starts_with("info: " J3D_VERSION_FULL ", started 20"));
    TEST_ASSERT_TRUE(lines[0].ends_with(" UTC"));
    TEST_ASSERT_TRUE(lines[1].starts_with("info: System: "));
    TEST_ASSERT_EQUAL_STRING("warning: platform: early, in <home>/x", lines[2].c_str());
    TEST_ASSERT_EQUAL_STRING("FIRST GRAPHICS ERROR: warning: render: the draw is refused", lines[3].c_str());
    TEST_ASSERT_EQUAL_STRING("warning: from the game, in <user-dir>/save.nds", lines[4].c_str());
    TEST_ASSERT_EQUAL_STRING("info: Graphics backend: test", lines[5].c_str());
    TEST_ASSERT_EQUAL_STRING("info: Graphics card: Card 9000", lines[6].c_str());
    TEST_ASSERT_EQUAL_STRING("info: Graphics driver: unknown, version 1.2", lines[7].c_str());
    TEST_ASSERT_EQUAL_STRING("info: Display: the game renders 640x480, no window", lines[8].c_str());
    TEST_ASSERT_EQUAL_STRING("info: The game closed without a crash.", lines[9].c_str());

    // After the session nothing is written any more.
    stdRunLog_Write(STDRUNLOG_ERROR, "too late");
    babylon::log::error("too late");
    TEST_ASSERT_EQUAL_UINT64(0,
        stdRunLogTest_Count(stdRunLogTest_ReadFile(directory / "JonesLog.txt"), "too late"));
}

TEST_GROUP_RUNNER(stdRunLogBabylon)
{
    RUN_TEST_CASE(stdRunLogBabylon, ASessionCollectsEverySourceOnce);
}

static void runAllTests(void)
{
    RUN_TEST_GROUP(stdRunLogFile);
    RUN_TEST_GROUP(stdRunLogRepeats);
    RUN_TEST_GROUP(stdRunLogRedact);
    RUN_TEST_GROUP(stdRunLogWriter);
    RUN_TEST_GROUP(stdRunLogLastLine);
    RUN_TEST_GROUP(stdRunLogBabylon);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, runAllTests);
}
