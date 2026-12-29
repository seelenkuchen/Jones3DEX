// The run log's bounded file: the size limit at every moment, what stays when the middle goes, the
// rotation and the single-line form of a message.
#include <unity_fixture.h>

#include <algorithm>
#include <filesystem>
#include <format>
#include <string>
#include <vector>

#include <std/Babylon/stdRunLogFile.h>

#include "stdRunLogTestSupport.h"

TEST_GROUP(stdRunLogFile);

namespace
{
    std::filesystem::path directory;

    std::filesystem::path LogPath()
    {
        return directory / "log.txt";
    }

    std::filesystem::path PreviousPath()
    {
        return directory / "previous.txt";
    }

    // Small limits, so a few hundred lines fill the file.
    constexpr StdRunLogFileLimits kSmallLimits{ 20000, 4000, 6000, 200 };

    std::string NumberedLine(int number)
    {
        return std::format("line {:06} of the flood", number);
    }
}

TEST_SETUP(stdRunLogFile)
{
    directory = stdRunLogTest_MakeDirectory();
}

TEST_TEAR_DOWN(stdRunLogFile)
{
    stdRunLogTest_RemoveDirectory();
}

TEST(stdRunLogFile, EveryLineIsInTheFileAtOnce)
{
    StdRunLogFile file;
    TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
    TEST_ASSERT_TRUE(file.WriteLine("one"));
    TEST_ASSERT_EQUAL_STRING("one\n", stdRunLogTest_ReadFile(LogPath()).c_str());
    TEST_ASSERT_TRUE(file.WriteLine("two"));
    TEST_ASSERT_EQUAL_STRING("one\ntwo\n", stdRunLogTest_ReadFile(LogPath()).c_str());
    TEST_ASSERT_EQUAL_UINT64(8, file.GetSize());
}

TEST(stdRunLogFile, TheDefaultLimitIsTwoMegabytes)
{
    StdRunLogFile file;
    TEST_ASSERT_EQUAL_UINT64(2000000, file.GetLimits().maxBytes);
    TEST_ASSERT_EQUAL_UINT64(256000, file.GetLimits().headBytes);
    TEST_ASSERT_EQUAL_UINT64(800000, file.GetLimits().tailBytes);
    TEST_ASSERT_EQUAL_UINT64(4000, file.GetLimits().maxLineBytes);
}

TEST(stdRunLogFile, AFloodStaysUnderTheLimitAndKeepsBothEnds)
{
    StdRunLogFile file;
    TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));

    // About 14 MB, seven times the limit.
    const std::string padding(100, 'x');
    constexpr int kNumLines = 120000;
    size_t numShrunk = 0;
    size_t largest   = 0;
    size_t lastSize  = 0;
    for ( int i = 0; i < kNumLines; ++i )
    {
        TEST_ASSERT_TRUE(file.WriteLine(NumberedLine(i) + padding));
        const size_t size = std::filesystem::file_size(LogPath());
        largest = std::max(largest, size);
        numShrunk += size < lastSize ? 1 : 0;
        lastSize = size;
        if ( size != file.GetSize() )
        {
            TEST_FAIL_MESSAGE("GetSize() does not match the file");
        }
    }

    TEST_ASSERT_TRUE(largest <= 2000000);
    TEST_ASSERT_TRUE(largest > 1900000);
    // The middle is dropped once per 900 KB written or so, not once per line.
    TEST_ASSERT_TRUE(numShrunk >= 5);
    TEST_ASSERT_TRUE(numShrunk <= 20);

    const std::vector<std::string> lines = stdRunLogTest_SplitLines(stdRunLogTest_ReadFile(LogPath()));
    TEST_ASSERT_EQUAL_STRING((NumberedLine(0) + padding).c_str(), lines.front().c_str());
    TEST_ASSERT_EQUAL_STRING((NumberedLine(kNumLines - 1) + padding).c_str(), lines.back().c_str());

    // One gap, whole lines on both sides, and the number of dropped lines adds up.
    size_t gapLine = 0;
    for ( size_t i = 0; i < lines.size(); ++i )
    {
        if ( lines[i].starts_with("----") )
        {
            TEST_ASSERT_EQUAL_UINT64(0, gapLine);
            gapLine = i;
        }
    }
    TEST_ASSERT_TRUE(gapLine > 1000);
    for ( size_t i = 0; i < gapLine; ++i )
    {
        TEST_ASSERT_EQUAL_STRING((NumberedLine(static_cast<int>(i)) + padding).c_str(), lines[i].c_str());
    }
    const size_t numBehind = lines.size() - gapLine - 1;
    for ( size_t i = 0; i < numBehind; ++i )
    {
        TEST_ASSERT_EQUAL_STRING((NumberedLine(static_cast<int>(kNumLines - numBehind + i)) + padding).c_str(),
            lines[gapLine + 1 + i].c_str());
    }
    const std::string expectedGap = std::format(
        "---- {} lines dropped here to keep this file under 2000000 bytes ----",
        kNumLines - gapLine - numBehind);
    TEST_ASSERT_EQUAL_STRING(expectedGap.c_str(), lines[gapLine].c_str());
}

TEST(stdRunLogFile, LongestLinesStayUnderTheLimitToo)
{
    StdRunLogFile file(kSmallLimits);
    TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
    for ( int i = 0; i < 1000; ++i )
    {
        TEST_ASSERT_TRUE(file.WriteLine(NumberedLine(i) + std::string(5000, 'y')));
        TEST_ASSERT_TRUE(std::filesystem::file_size(LogPath()) <= kSmallLimits.maxBytes);
    }

    for ( const std::string& line : stdRunLogTest_SplitLines(stdRunLogTest_ReadFile(LogPath())) )
    {
        TEST_ASSERT_TRUE(line.size() < kSmallLimits.maxLineBytes);
    }
}

TEST(stdRunLogFile, OddLimitsAreMadeToFit)
{
    for ( const StdRunLogFileLimits limits : { StdRunLogFileLimits{ 0, 0, 0, 0 },
              StdRunLogFileLimits{ 9000, 9000, 9000, 9000 }, StdRunLogFileLimits{ 30000, 0, 30000, 1 } } )
    {
        StdRunLogFile file(limits);
        const size_t maxBytes = file.GetLimits().maxBytes;
        TEST_ASSERT_TRUE(maxBytes >= limits.maxBytes);
        TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
        for ( int i = 0; i < 3000; ++i )
        {
            TEST_ASSERT_TRUE(file.WriteLine(NumberedLine(i)));
            TEST_ASSERT_TRUE(std::filesystem::file_size(LogPath()) <= maxBytes);
        }

        const std::string text = stdRunLogTest_ReadFile(LogPath());
        TEST_ASSERT_TRUE(text.ends_with(NumberedLine(2999) + "\n"));
        TEST_ASSERT_EQUAL_UINT64(1, stdRunLogTest_Count(text, "lines dropped here"));
    }
}

TEST(stdRunLogFile, ThePinnedLineIsRepeatedAtTheGapWhenItIsDropped)
{
    StdRunLogFile file(kSmallLimits);
    TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
    for ( int i = 0; i < 300; ++i )
    {
        TEST_ASSERT_TRUE(file.WriteLine(NumberedLine(i)));
    }

    TEST_ASSERT_TRUE(file.WritePinnedLine("the first problem"));
    TEST_ASSERT_TRUE(file.WritePinnedLine("the second problem"));
    for ( int i = 300; i < 3000; ++i )
    {
        TEST_ASSERT_TRUE(file.WriteLine(NumberedLine(i)));
        // It is there once at every moment, whether in its place or at the gap.
        const std::string text = stdRunLogTest_ReadFile(LogPath());
        TEST_ASSERT_EQUAL_UINT64(1, stdRunLogTest_Count(text, "the first problem\n"));
        TEST_ASSERT_TRUE(text.size() <= kSmallLimits.maxBytes);
    }

    const std::string text = stdRunLogTest_ReadFile(LogPath());
    TEST_ASSERT_EQUAL_UINT64(0, stdRunLogTest_Count(text, "the second problem"));
    TEST_ASSERT_EQUAL_UINT64(1, stdRunLogTest_Count(text,
        "bytes; one of them was: ----\nthe first problem\n---- the newest lines follow ----\n"));
}

TEST(stdRunLogFile, APinnedLineInTheHeadIsNotRepeated)
{
    StdRunLogFile file(kSmallLimits);
    TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
    TEST_ASSERT_TRUE(file.WritePinnedLine("the first problem"));
    for ( int i = 0; i < 3000; ++i )
    {
        TEST_ASSERT_TRUE(file.WriteLine(NumberedLine(i)));
    }

    const std::string text = stdRunLogTest_ReadFile(LogPath());
    TEST_ASSERT_TRUE(text.starts_with("the first problem\n"));
    TEST_ASSERT_EQUAL_UINT64(1, stdRunLogTest_Count(text, "the first problem"));
    TEST_ASSERT_EQUAL_UINT64(0, stdRunLogTest_Count(text, "one of them was"));
}

TEST(stdRunLogFile, OpeningMovesTheLastFileAsideAndLeavesTwo)
{
    for ( const char* pRun : { "first", "second", "third" } )
    {
        StdRunLogFile file;
        TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
        TEST_ASSERT_TRUE(file.WriteLine(pRun));
    }

    const std::vector<std::string> expected{ "log.txt", "previous.txt" };
    TEST_ASSERT_TRUE(expected == stdRunLogTest_ListFiles(directory));
    TEST_ASSERT_EQUAL_STRING("third\n", stdRunLogTest_ReadFile(LogPath()).c_str());
    TEST_ASSERT_EQUAL_STRING("second\n", stdRunLogTest_ReadFile(PreviousPath()).c_str());
}

TEST(stdRunLogFile, AnEmptyOrOversizedOldFileIsNotKept)
{
    stdRunLogTest_WriteFile(PreviousPath(), "useful\n");
    stdRunLogTest_WriteFile(LogPath(), "");
    {
        StdRunLogFile file;
        TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
    }
    TEST_ASSERT_EQUAL_STRING("useful\n", stdRunLogTest_ReadFile(PreviousPath()).c_str());

    // Written by an older version of the game, which had no limit.
    stdRunLogTest_WriteFile(LogPath(), std::string(2000001, 'z'));
    StdRunLogFile file;
    TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
    TEST_ASSERT_EQUAL_UINT64(0, std::filesystem::file_size(LogPath()));
    TEST_ASSERT_EQUAL_STRING("useful\n", stdRunLogTest_ReadFile(PreviousPath()).c_str());
}

TEST(stdRunLogFile, AFailedRotationStillStartsAFile)
{
    // A directory with something in it cannot be replaced by the old log.
    std::filesystem::create_directory(PreviousPath());
    stdRunLogTest_WriteFile(PreviousPath() / "in the way", "x");
    stdRunLogTest_WriteFile(LogPath(), "old\n");

    StdRunLogFile file;
    TEST_ASSERT_TRUE(file.Open(LogPath(), PreviousPath()));
    TEST_ASSERT_TRUE(file.WriteLine("new"));
    TEST_ASSERT_EQUAL_STRING("new\n", stdRunLogTest_ReadFile(LogPath()).c_str());
}

TEST(stdRunLogFile, WithoutAFileNothingHappens)
{
    StdRunLogFile file;
    file.Close();
    TEST_ASSERT_FALSE(file.IsOpen());
    TEST_ASSERT_FALSE(file.WriteLine("nowhere"));
    TEST_ASSERT_FALSE(file.WritePinnedLine("nowhere"));
    TEST_ASSERT_FALSE(file.Open(directory / "missing" / "log.txt", directory / "missing" / "previous.txt"));
    TEST_ASSERT_FALSE(file.IsOpen());
    TEST_ASSERT_FALSE(file.WriteLine("nowhere"));
    TEST_ASSERT_EQUAL_UINT64(0, file.GetSize());
}

#ifdef __linux__
TEST(stdRunLogFile, AFullDiskClosesTheFile)
{
    // Linux has a device that is always full.
    StdRunLogFile file;
    std::filesystem::create_symlink("/dev/full", directory / "full.txt");
    TEST_ASSERT_TRUE(file.Open(directory / "full.txt", PreviousPath()));
    TEST_ASSERT_FALSE(file.WriteLine("does not fit"));
    TEST_ASSERT_FALSE(file.IsOpen());
}
#endif

TEST(stdRunLogFile, AMessageBecomesOneLine)
{
    TEST_ASSERT_EQUAL_STRING("a | b c", stdRunLogFile_ToSingleLine("a\nb\tc\r\n\n ", 100).c_str());
    TEST_ASSERT_EQUAL_STRING("", stdRunLogFile_ToSingleLine("\n \r\n", 100).c_str());
    TEST_ASSERT_EQUAL_STRING("a b", stdRunLogFile_ToSingleLine("a\x1b" "b", 100).c_str());
    TEST_ASSERT_EQUAL_STRING(std::string(100, 'x').c_str(),
        stdRunLogFile_ToSingleLine(std::string(100, 'x'), 100).c_str());
}

TEST(stdRunLogFile, ALongMessageIsCutBetweenCharactersAndSaysSo)
{
    TEST_ASSERT_EQUAL_STRING((std::string(52, 'x') + " ... [cut, 101 bytes in all]").c_str(),
        stdRunLogFile_ToSingleLine(std::string(101, 'x'), 100).c_str());

    // The cut would fall between the two bytes of the u umlaut, so it goes as a whole.
    const std::string text = std::string(51, 'x') + "\xC3\xBC" + std::string(100, 'x');
    TEST_ASSERT_EQUAL_STRING((std::string(51, 'x') + " ... [cut, 153 bytes in all]").c_str(),
        stdRunLogFile_ToSingleLine(text, 100).c_str());

    TEST_ASSERT_TRUE(stdRunLogFile_ToSingleLine(std::string(50000000, 'x'), 4000).size() <= 4000);
}

TEST_GROUP_RUNNER(stdRunLogFile)
{
    RUN_TEST_CASE(stdRunLogFile, EveryLineIsInTheFileAtOnce);
    RUN_TEST_CASE(stdRunLogFile, TheDefaultLimitIsTwoMegabytes);
    RUN_TEST_CASE(stdRunLogFile, AFloodStaysUnderTheLimitAndKeepsBothEnds);
    RUN_TEST_CASE(stdRunLogFile, LongestLinesStayUnderTheLimitToo);
    RUN_TEST_CASE(stdRunLogFile, OddLimitsAreMadeToFit);
    RUN_TEST_CASE(stdRunLogFile, ThePinnedLineIsRepeatedAtTheGapWhenItIsDropped);
    RUN_TEST_CASE(stdRunLogFile, APinnedLineInTheHeadIsNotRepeated);
    RUN_TEST_CASE(stdRunLogFile, OpeningMovesTheLastFileAsideAndLeavesTwo);
    RUN_TEST_CASE(stdRunLogFile, AnEmptyOrOversizedOldFileIsNotKept);
    RUN_TEST_CASE(stdRunLogFile, AFailedRotationStillStartsAFile);
    RUN_TEST_CASE(stdRunLogFile, WithoutAFileNothingHappens);
#ifdef __linux__
    RUN_TEST_CASE(stdRunLogFile, AFullDiskClosesTheFile);
#endif
    RUN_TEST_CASE(stdRunLogFile, AMessageBecomesOneLine);
    RUN_TEST_CASE(stdRunLogFile, ALongMessageIsCutBetweenCharactersAndSaysSo);
}
