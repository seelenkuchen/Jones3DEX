// Unity Fixture suite for the Babylon log's adapter sink: every record the game log has a level
// for reaches the matching host-services print function with one trailing newline, and lower
// levels are dropped. The stdBabylonTests executable does not link General/std.c, so the suite
// supplies the same minimal stdPrintf the real one runs and captures what it ends up printing.
#include <unity_fixture.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <format>
#include <string>

#include <babylon/log/Log.h>

#include <j3dcore/Tests/j3dTest.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonLogSink.h>
#include <std/General/std.h>
#include <std/types.h>

TEST_GROUP(stdBabylonLogSink);

// The sink calls the game's STDLOG macros, which go through stdPrintf. The test executable compiles
// the sink but not General/std.c, so this definition stands in for it: no file/line prefix, the
// formatted text passed on unchanged, which is exactly the sink's format string.
extern "C" void J3DAPI stdPrintf(tPrintfFunc pfPrint, const char* pFilePath, unsigned int linenum,
    const char* format, ...)
{
    (void)pFilePath;
    (void)linenum;

    if ( !pfPrint || !format )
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

namespace
{
    char aStatusLog[16384];
    char aMessageLog[16384];
    char aWarningLog[16384];
    char aErrorLog[16384];
    char aDebugLog[16384];
    bool bWarningWasForwarded = false; // stdBabylon_IsForwardingLog() during the last warning

    void Append(char* pDst, size_t dstSize, const char* pFormat, va_list args)
    {
        const size_t len = strlen(pDst);
        if ( len + 1 < dstSize )
        {
            vsnprintf(&pDst[len], dstSize - len, pFormat, args);
        }
    }

    int J3DAPI CaptureStatus(const char* pFormat, ...)
    {
        va_list args;
        va_start(args, pFormat);
        Append(aStatusLog, sizeof(aStatusLog), pFormat, args);
        va_end(args);
        return 0;
    }

    int J3DAPI CaptureMessage(const char* pFormat, ...)
    {
        va_list args;
        va_start(args, pFormat);
        Append(aMessageLog, sizeof(aMessageLog), pFormat, args);
        va_end(args);
        return 0;
    }

    int J3DAPI CaptureWarning(const char* pFormat, ...)
    {
        va_list args;
        va_start(args, pFormat);
        Append(aWarningLog, sizeof(aWarningLog), pFormat, args);
        va_end(args);
        bWarningWasForwarded = stdBabylon_IsForwardingLog();
        return 0;
    }

    int J3DAPI CaptureError(const char* pFormat, ...)
    {
        va_list args;
        va_start(args, pFormat);
        Append(aErrorLog, sizeof(aErrorLog), pFormat, args);
        va_end(args);
        return 0;
    }

    int J3DAPI CaptureDebug(const char* pFormat, ...)
    {
        va_list args;
        va_start(args, pFormat);
        Append(aDebugLog, sizeof(aDebugLog), pFormat, args);
        va_end(args);
        return 0;
    }

    void ResetCaptures(void)
    {
        aStatusLog[0]  = '\0';
        aMessageLog[0] = '\0';
        aWarningLog[0] = '\0';
        aErrorLog[0]   = '\0';
        aDebugLog[0]   = '\0';
    }
}

TEST_SETUP(stdBabylonLogSink)
{
    J3DTest_Startup();
    std_g_pHS = J3DTest_GetHostServices();

    std_g_pHS->pStatusPrint  = CaptureStatus;
    std_g_pHS->pMessagePrint = CaptureMessage;
    std_g_pHS->pWarningPrint = CaptureWarning;
    std_g_pHS->pErrorPrint   = CaptureError;
    std_g_pHS->pDebugPrint   = CaptureDebug;

    ResetCaptures();
    stdBabylon_DetachLogSink();
}

TEST_TEAR_DOWN(stdBabylonLogSink)
{
    stdBabylon_DetachLogSink();
    std_g_pHS = nullptr;
    J3DTest_Shutdown();
}

TEST(stdBabylonLogSink, WarningReachesTheWarningLogWithOneNewline)
{
    stdBabylon_AttachLogSink();

    babylon::log::warning("engine warning {}", 7);

    TEST_ASSERT_EQUAL_STRING("engine warning 7\n", aWarningLog);
    TEST_ASSERT_EQUAL_STRING("", aStatusLog);
    TEST_ASSERT_EQUAL_STRING("", aErrorLog);
}

TEST(stdBabylonLogSink, ErrorAndInfoReachTheirOwnLogs)
{
    stdBabylon_AttachLogSink();

    babylon::log::error("engine error");
    babylon::log::info("engine info");

    TEST_ASSERT_EQUAL_STRING("engine error\n", aErrorLog);
    TEST_ASSERT_EQUAL_STRING("engine info\n", aStatusLog);
    TEST_ASSERT_EQUAL_STRING("", aWarningLog);
}

TEST(stdBabylonLogSink, AnAlreadyTerminatedMessageIsNotDoubled)
{
    stdBabylon_AttachLogSink();

    babylon::log::warning("already terminated\n");

    TEST_ASSERT_EQUAL_STRING("already terminated\n", aWarningLog);
}

TEST(stdBabylonLogSink, TraceAndDebugAreDropped)
{
    const babylon::log::Level previousLevel = babylon::log::minimumLevel();
    babylon::log::setMinimumLevel(babylon::log::Level::Trace);

    stdBabylon_AttachLogSink();
    babylon::log::debug("hidden debug");
    babylon::log::trace("hidden trace");

    babylon::log::setMinimumLevel(previousLevel);

    TEST_ASSERT_EQUAL_STRING("", aDebugLog);
    TEST_ASSERT_EQUAL_STRING("", aStatusLog);
    TEST_ASSERT_EQUAL_STRING("", aWarningLog);
    TEST_ASSERT_EQUAL_STRING("", aErrorLog);
}

TEST(stdBabylonLogSink, AttachTwiceForwardsOnceAndDetachTwiceIsSafe)
{
    stdBabylon_AttachLogSink();
    stdBabylon_AttachLogSink();

    babylon::log::warning("once");
    TEST_ASSERT_EQUAL_STRING("once\n", aWarningLog);

    ResetCaptures();
    stdBabylon_DetachLogSink();
    stdBabylon_DetachLogSink();

    babylon::log::warning("after detach");
    TEST_ASSERT_EQUAL_STRING("", aWarningLog);
}

TEST(stdBabylonLogSink, RecordsBeforeTheGameLogIsReadyAreBufferedAndFlushedInOrder)
{
    stdBabylon_AttachLogSink();
    std_g_pHS = nullptr;

    babylon::log::warning("early one");
    babylon::log::warning("early two");

    // Buffered, not written: the game log does not exist yet.
    TEST_ASSERT_EQUAL_STRING("", aWarningLog);

    std_g_pHS = J3DTest_GetHostServices();
    stdBabylon_FlushLogSink();

    TEST_ASSERT_EQUAL_STRING("early one\nearly two\n", aWarningLog);
}

TEST(stdBabylonLogSink, TheFirstRecordAfterStartupFlushesTheBuffer)
{
    stdBabylon_AttachLogSink();
    std_g_pHS = nullptr;

    babylon::log::warning("early");
    TEST_ASSERT_EQUAL_STRING("", aWarningLog);

    std_g_pHS = J3DTest_GetHostServices();
    babylon::log::warning("late");

    TEST_ASSERT_EQUAL_STRING("early\nlate\n", aWarningLog);
}

TEST(stdBabylonLogSink, OverflowWritesOneDroppedLineAfterTheBufferedRecords)
{
    stdBabylon_AttachLogSink();
    std_g_pHS = nullptr;

    std::string expected;
    for ( int i = 0; i < 128; ++i )
    {
        babylon::log::warning("early {}", i);
        expected += std::format("early {}\n", i);
    }

    // The buffer is full: these never make it in, but their number is reported once.
    babylon::log::warning("dropped zero");
    babylon::log::warning("dropped one");
    babylon::log::warning("dropped two");
    expected += "3 early engine messages were dropped\n";

    std_g_pHS = J3DTest_GetHostServices();
    stdBabylon_FlushLogSink();

    TEST_ASSERT_EQUAL_STRING(expected.c_str(), aWarningLog);
}

TEST(stdBabylonLogSink, FlushBeforeTheGameLogIsReadyKeepsTheRecordsBuffered)
{
    stdBabylon_AttachLogSink();
    std_g_pHS = nullptr;

    babylon::log::warning("kept");
    stdBabylon_FlushLogSink();
    TEST_ASSERT_EQUAL_STRING("", aWarningLog);

    std_g_pHS = J3DTest_GetHostServices();
    stdBabylon_FlushLogSink();

    TEST_ASSERT_EQUAL_STRING("kept\n", aWarningLog);
}

TEST(stdBabylonLogSink, DetachDropsBufferedRecords)
{
    stdBabylon_AttachLogSink();
    std_g_pHS = nullptr;

    babylon::log::warning("discarded");
    stdBabylon_DetachLogSink();

    std_g_pHS = J3DTest_GetHostServices();
    stdBabylon_FlushLogSink();

    TEST_ASSERT_EQUAL_STRING("", aWarningLog);
}

TEST(stdBabylonLogSink, ForwardingIsOnlyReportedForBabylonRecords)
{
    stdBabylon_AttachLogSink();
    TEST_ASSERT_FALSE(stdBabylon_IsForwardingLog());

    babylon::log::warning("from Babylon");
    TEST_ASSERT_TRUE(bWarningWasForwarded);
    TEST_ASSERT_FALSE(stdBabylon_IsForwardingLog());

    STDLOG_WARNING("from the game\n");
    TEST_ASSERT_FALSE(bWarningWasForwarded);

    // Buffered records are the same when they are written later.
    std_g_pHS = nullptr;
    babylon::log::warning("early");
    std_g_pHS = J3DTest_GetHostServices();
    stdBabylon_FlushLogSink();
    TEST_ASSERT_TRUE(bWarningWasForwarded);
}

TEST_GROUP_RUNNER(stdBabylonLogSink)
{
    RUN_TEST_CASE(stdBabylonLogSink, WarningReachesTheWarningLogWithOneNewline);
    RUN_TEST_CASE(stdBabylonLogSink, ErrorAndInfoReachTheirOwnLogs);
    RUN_TEST_CASE(stdBabylonLogSink, AnAlreadyTerminatedMessageIsNotDoubled);
    RUN_TEST_CASE(stdBabylonLogSink, TraceAndDebugAreDropped);
    RUN_TEST_CASE(stdBabylonLogSink, AttachTwiceForwardsOnceAndDetachTwiceIsSafe);
    RUN_TEST_CASE(stdBabylonLogSink, RecordsBeforeTheGameLogIsReadyAreBufferedAndFlushedInOrder);
    RUN_TEST_CASE(stdBabylonLogSink, TheFirstRecordAfterStartupFlushesTheBuffer);
    RUN_TEST_CASE(stdBabylonLogSink, OverflowWritesOneDroppedLineAfterTheBufferedRecords);
    RUN_TEST_CASE(stdBabylonLogSink, FlushBeforeTheGameLogIsReadyKeepsTheRecordsBuffered);
    RUN_TEST_CASE(stdBabylonLogSink, DetachDropsBufferedRecords);
    RUN_TEST_CASE(stdBabylonLogSink, ForwardingIsOnlyReportedForBabylonRecords);
}
