// The run log as a whole: line format, early messages, rotation, repeats, privacy, failures and
// several threads at once.
#include <unity_fixture.h>

#include <filesystem>
#include <format>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <std/Babylon/stdRunLogWriter.h>

#include "stdRunLogTestSupport.h"

TEST_GROUP(stdRunLogWriter);

namespace
{
    std::filesystem::path directory;
    double                seconds = 0.0;

    std::string ReadLog()
    {
        return stdRunLogTest_ReadFile(directory / "JonesLog.txt");
    }

    double GetTestSeconds()
    {
        return seconds;
    }
}

TEST_SETUP(stdRunLogWriter)
{
    directory = stdRunLogTest_MakeDirectory();
    seconds   = 0.0;
}

TEST_TEAR_DOWN(stdRunLogWriter)
{
    stdRunLogTest_RemoveDirectory();
}

TEST(stdRunLogWriter, LinesCarryTimeAndLevel)
{
    StdRunLogWriter writer({}, GetTestSeconds);
    TEST_ASSERT_TRUE(writer.Open(directory));
    writer.Write(STDRUNLOG_STATUS, "started\n");
    seconds = 1.5;
    writer.Write(STDRUNLOG_WARNING, "odd");
    seconds = 12345.678;
    writer.Write(STDRUNLOG_ERROR, "bad");
    writer.Write(STDRUNLOG_DEBUG, "detail");
    writer.Write(STDRUNLOG_STATUS, "\n");

    TEST_ASSERT_EQUAL_STRING(
        "[    0.000] info: started\n"
        "[    1.500] warning: odd\n"
        "[12345.678] error: bad\n"
        "[12345.678] debug: detail\n", ReadLog().c_str());

    writer.Close();
    TEST_ASSERT_TRUE(ReadLog().ends_with("[12345.678] info: The game closed without a crash.\n"));
}

TEST(stdRunLogWriter, EarlyMessagesKeepTheirTimeAndLoseTheirPaths)
{
    StdRunLogWriter writer({}, GetTestSeconds);
    TEST_ASSERT_EQUAL_STRING("", writer.GetPath());
    writer.Write(STDRUNLOG_STATUS, "first, in /games/me/x");
    seconds = 2.0;
    writer.Write(STDRUNLOG_WARNING, "second");
    seconds = 5.0;
    writer.AddPrivatePath("/games/me", "<user-dir>");
    TEST_ASSERT_TRUE(writer.Open(directory));
    TEST_ASSERT_TRUE(writer.Open(directory / "other"));

    TEST_ASSERT_EQUAL_STRING(
        "[    0.000] info: first, in <user-dir>/x\n"
        "[    2.000] warning: second\n", ReadLog().c_str());
    TEST_ASSERT_FALSE(std::filesystem::exists(directory / "other"));
}

TEST(stdRunLogWriter, TooManyEarlyMessagesAreCounted)
{
    StdRunLogWriter writer({}, GetTestSeconds);
    for ( size_t i = 0; i < StdRunLogWriter::kMaxEarlyMessages + 3; ++i )
    {
        writer.Write(STDRUNLOG_STATUS, std::format("early {}", i));
    }
    TEST_ASSERT_TRUE(writer.Open(directory));

    const std::vector<std::string> lines = stdRunLogTest_SplitLines(ReadLog());
    TEST_ASSERT_EQUAL_UINT64(StdRunLogWriter::kMaxEarlyMessages + 1, lines.size());
    TEST_ASSERT_EQUAL_STRING("[    0.000] info: early 0", lines.front().c_str());
    TEST_ASSERT_EQUAL_STRING("[    0.000] warning: 3 messages from before the log was open were dropped",
        lines.back().c_str());
}

TEST(stdRunLogWriter, ThePathIsAbsoluteAndTheDirectoryIsCreated)
{
    // A relative path starts in the working directory of the moment, whatever that becomes later.
    const std::filesystem::path workingDirectory = std::filesystem::current_path();
    std::filesystem::current_path(directory);
    StdRunLogWriter writer;
    const bool bOpened = writer.Open(std::filesystem::path(".") / "new" / "dir");
    std::filesystem::current_path(workingDirectory);

    TEST_ASSERT_TRUE(bOpened);
    TEST_ASSERT_EQUAL_STRING((directory / "new" / "dir" / "JonesLog.txt").string().c_str(), writer.GetPath());
    TEST_ASSERT_TRUE(std::filesystem::exists(writer.GetPath()));

    writer.Close();
    TEST_ASSERT_TRUE(std::filesystem::exists(writer.GetPath()));
}

TEST(stdRunLogWriter, ThreeRunsLeaveExactlyTwoFiles)
{
    for ( const char* pRun : { "run one", "run two", "run three" } )
    {
        StdRunLogWriter writer({}, GetTestSeconds);
        TEST_ASSERT_TRUE(writer.Open(directory));
        writer.Write(STDRUNLOG_STATUS, pRun);
    }

    const std::vector<std::string> expected{ "JonesLog-previous.txt", "JonesLog.txt" };
    TEST_ASSERT_TRUE(expected == stdRunLogTest_ListFiles(directory));
    TEST_ASSERT_EQUAL_UINT64(1, stdRunLogTest_Count(ReadLog(), "run three"));
    TEST_ASSERT_EQUAL_UINT64(1,
        stdRunLogTest_Count(stdRunLogTest_ReadFile(directory / "JonesLog-previous.txt"), "run two"));
}

TEST(stdRunLogWriter, RepeatsAreCountedAndNotLostAtTheEnd)
{
    StdRunLogWriter writer({}, GetTestSeconds);
    TEST_ASSERT_TRUE(writer.Open(directory));
    for ( int i = 0; i < 5; ++i )
    {
        writer.Write(STDRUNLOG_WARNING, "again");
    }
    // The first is there at once, before anything else is logged.
    TEST_ASSERT_EQUAL_STRING("[    0.000] warning: again\n", ReadLog().c_str());

    writer.Write(STDRUNLOG_STATUS, "other");
    writer.Write(STDRUNLOG_WARNING, "again");
    writer.Write(STDRUNLOG_STATUS, "other");
    writer.Close();
    TEST_ASSERT_EQUAL_STRING(
        "[    0.000] warning: again\n"
        "[    0.000] (repeated 4 more times) warning: again\n"
        "[    0.000] info: other\n"
        "[    0.000] (repeated 1 more times) warning: again\n"
        "[    0.000] (repeated 1 more times) info: other\n"
        "[    0.000] info: The game closed without a crash.\n", ReadLog().c_str());
}

TEST(stdRunLogWriter, OnlyTheFirstGraphicsProblemIsMarked)
{
    StdRunLogWriter writer({}, GetTestSeconds);
    writer.Write(STDRUNLOG_WARNING, "harmless");
    writer.Write(STDRUNLOG_ERROR, "device lost", true);
    TEST_ASSERT_TRUE(writer.Open(directory));
    writer.Write(STDRUNLOG_ERROR, "still lost", true);

    TEST_ASSERT_EQUAL_STRING(
        "[    0.000] warning: harmless\n"
        "[    0.000] FIRST GRAPHICS ERROR: error: device lost\n"
        "[    0.000] error: still lost\n", ReadLog().c_str());
}

TEST(stdRunLogWriter, TheFirstGraphicsProblemOutlivesAFlood)
{
    const StdRunLogFileLimits limits{ 20000, 4000, 6000, 200 };
    StdRunLogWriter writer(limits, GetTestSeconds);
    TEST_ASSERT_TRUE(writer.Open(directory));
    for ( int i = 0; i < 5000; ++i )
    {
        writer.Write(STDRUNLOG_STATUS, std::format("message {}", i));
        if ( i == 400 )
        {
            writer.Write(STDRUNLOG_ERROR, "device lost", true);
        }
        TEST_ASSERT_TRUE(std::filesystem::file_size(directory / "JonesLog.txt") <= limits.maxBytes);
    }

    TEST_ASSERT_EQUAL_UINT64(1, stdRunLogTest_Count(ReadLog(), "FIRST GRAPHICS ERROR: error: device lost\n"));
}

TEST(stdRunLogWriter, AnUnwritableDirectoryOnlyTurnsTheLogOff)
{
    // A file where the directory should be: nobody, not even an administrator, can write there.
    stdRunLogTest_WriteFile(directory / "a file", "x");
    StdRunLogWriter writer;
    writer.Write(STDRUNLOG_STATUS, "early");
    TEST_ASSERT_FALSE(writer.Open(directory / "a file" / "dir"));
    TEST_ASSERT_FALSE(writer.Open(directory));
    writer.Write(STDRUNLOG_STATUS, "late");
    TEST_ASSERT_EQUAL_STRING("", writer.GetPath());
    writer.Close();
    writer.Close();

    const std::vector<std::string> expected{ "a file" };
    TEST_ASSERT_TRUE(expected == stdRunLogTest_ListFiles(directory));
}

#ifndef _WIN32
TEST(stdRunLogWriter, AReadOnlyDirectoryKeepsItsFiles)
{
    stdRunLogTest_WriteFile(directory / "JonesLog.txt", "old\n");
    std::filesystem::permissions(directory, std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec);
    std::filesystem::permissions(directory / "JonesLog.txt", std::filesystem::perms::owner_read);

    StdRunLogWriter writer;
    const bool bOpened = writer.Open(directory);
    writer.Write(STDRUNLOG_STATUS, "text");
    std::filesystem::permissions(directory, std::filesystem::perms::owner_all);
    if ( bOpened )
    {
        TEST_IGNORE_MESSAGE("this user may write everywhere");
    }
    TEST_ASSERT_EQUAL_STRING("old\n", ReadLog().c_str());
}
#endif

TEST(stdRunLogWriter, ThreadsNeverMixTheirLines)
{
    constexpr int kNumThreads = 8;
    constexpr int kNumLines   = 2000;

    StdRunLogWriter writer;
    std::vector<std::thread> threads;
    for ( int thread = 0; thread < kNumThreads; ++thread )
    {
        threads.emplace_back([&writer, thread] {
            for ( int line = 0; line < kNumLines; ++line )
            {
                writer.Write(STDRUNLOG_STATUS, std::format("thread {} line {} end", thread, line));
            }
        });
    }
    // Opened while they already write.
    TEST_ASSERT_TRUE(writer.Open(directory));
    for ( std::thread& thread : threads )
    {
        thread.join();
    }
    writer.Close();

    // Every line is whole, and each thread's lines are in order.
    std::vector<std::string> lines = stdRunLogTest_SplitLines(ReadLog());
    TEST_ASSERT_TRUE(lines.back().ends_with("info: The game closed without a crash."));
    lines.pop_back();
    std::vector<int> lastLine(kNumThreads, -1);
    size_t numDropped = 0;
    for ( const std::string& line : lines )
    {
        int thread = -1;
        int number = -1;
        std::string word;
        std::istringstream text(line.substr(line.find(']') + 1));
        if ( stdRunLogTest_Count(line, "from before the log was open were dropped") == 1 )
        {
            text >> word >> numDropped; // "warning: 12 messages ..."
            TEST_ASSERT_FALSE(text.fail());
            continue;
        }
        text >> word >> word >> thread >> word >> number; // "info: thread 1 line 2 end"
        TEST_ASSERT_FALSE(text.fail());
        TEST_ASSERT_TRUE(line.ends_with(std::format("info: thread {} line {} end", thread, number)));
        TEST_ASSERT_TRUE(thread >= 0 && thread < kNumThreads);
        TEST_ASSERT_TRUE(number > lastLine[static_cast<size_t>(thread)]);
        lastLine[static_cast<size_t>(thread)] = number;
    }
    // The threads may have written more early messages than are kept; those are counted.
    const size_t numTextLines = lines.size() - (numDropped > 0 ? 1 : 0);
    TEST_ASSERT_EQUAL_UINT64(kNumThreads * kNumLines, numTextLines + numDropped);
}

TEST_GROUP_RUNNER(stdRunLogWriter)
{
    RUN_TEST_CASE(stdRunLogWriter, LinesCarryTimeAndLevel);
    RUN_TEST_CASE(stdRunLogWriter, EarlyMessagesKeepTheirTimeAndLoseTheirPaths);
    RUN_TEST_CASE(stdRunLogWriter, TooManyEarlyMessagesAreCounted);
    RUN_TEST_CASE(stdRunLogWriter, ThePathIsAbsoluteAndTheDirectoryIsCreated);
    RUN_TEST_CASE(stdRunLogWriter, ThreeRunsLeaveExactlyTwoFiles);
    RUN_TEST_CASE(stdRunLogWriter, RepeatsAreCountedAndNotLostAtTheEnd);
    RUN_TEST_CASE(stdRunLogWriter, OnlyTheFirstGraphicsProblemIsMarked);
    RUN_TEST_CASE(stdRunLogWriter, TheFirstGraphicsProblemOutlivesAFlood);
    RUN_TEST_CASE(stdRunLogWriter, AnUnwritableDirectoryOnlyTurnsTheLogOff);
#ifndef _WIN32
    RUN_TEST_CASE(stdRunLogWriter, AReadOnlyDirectoryKeepsItsFiles);
#endif
    RUN_TEST_CASE(stdRunLogWriter, ThreadsNeverMixTheirLines);
}
