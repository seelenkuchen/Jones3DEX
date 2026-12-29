// The run log's repeat counter: what is written, what is only counted, and when counts come out.
#include <unity_fixture.h>

#include <format>
#include <string>
#include <vector>

#include <std/Babylon/stdRunLogRepeats.h>

TEST_GROUP(stdRunLogRepeats);

namespace
{
    using Counts = std::vector<StdRunLogRepeats::Count>;
}

TEST_SETUP(stdRunLogRepeats)
{}

TEST_TEAR_DOWN(stdRunLogRepeats)
{}

TEST(stdRunLogRepeats, ARepeatIsCountedAndTheCountComesBeforeTheNextMessage)
{
    StdRunLogRepeats repeats;
    Counts counts;
    TEST_ASSERT_TRUE(repeats.Accept("a", 0.0, counts));
    TEST_ASSERT_FALSE(repeats.Accept("a", 0.1, counts));
    TEST_ASSERT_FALSE(repeats.Accept("a", 0.2, counts));
    TEST_ASSERT_TRUE(counts.empty());

    TEST_ASSERT_TRUE(repeats.Accept("b", 0.3, counts));
    TEST_ASSERT_EQUAL_UINT64(1, counts.size());
    TEST_ASSERT_EQUAL_STRING("a", counts[0].message.c_str());
    TEST_ASSERT_EQUAL_UINT64(2, counts[0].numRepeats);
}

TEST(stdRunLogRepeats, EightMessagesTakingTurnsAreWrittenOnce)
{
    StdRunLogRepeats repeats;
    Counts counts;
    int numWritten = 0;
    for ( int i = 0; i < 800; ++i )
    {
        numWritten += repeats.Accept(std::format("message {}", i % 8), i * 0.01, counts) ? 1 : 0;
    }

    TEST_ASSERT_EQUAL_INT(8, numWritten);
    TEST_ASSERT_TRUE(counts.empty());
    repeats.TakeCounts(counts);
    TEST_ASSERT_EQUAL_UINT64(8, counts.size());
    for ( const StdRunLogRepeats::Count& count : counts )
    {
        TEST_ASSERT_EQUAL_UINT64(99, count.numRepeats);
    }
}

TEST(stdRunLogRepeats, AMessageThatKeepsComingIsReportedEveryThirtySeconds)
{
    StdRunLogRepeats repeats;
    Counts counts;
    TEST_ASSERT_TRUE(repeats.Accept("a", 0.0, counts));
    for ( int second = 1; second <= 30; ++second )
    {
        TEST_ASSERT_FALSE(repeats.Accept("a", second, counts));
    }
    TEST_ASSERT_TRUE(counts.empty());

    TEST_ASSERT_FALSE(repeats.Accept("a", 31.0, counts));
    TEST_ASSERT_EQUAL_UINT64(1, counts.size());
    TEST_ASSERT_EQUAL_UINT64(31, counts[0].numRepeats);
}

TEST(stdRunLogRepeats, AMessageThatReturnsLaterIsWrittenAgain)
{
    StdRunLogRepeats repeats;
    Counts counts;
    TEST_ASSERT_TRUE(repeats.Accept("a", 0.0, counts));
    TEST_ASSERT_FALSE(repeats.Accept("a", 10.0, counts));
    TEST_ASSERT_TRUE(repeats.Accept("a", 20.5, counts));
    TEST_ASSERT_EQUAL_UINT64(1, counts.size());
    TEST_ASSERT_EQUAL_UINT64(1, counts[0].numRepeats);
}

TEST(stdRunLogRepeats, TakingTheCountsEmptiesThem)
{
    StdRunLogRepeats repeats;
    Counts counts;
    repeats.TakeCounts(counts);
    TEST_ASSERT_TRUE(counts.empty());

    repeats.Accept("a", 0.0, counts);
    repeats.Accept("a", 0.0, counts);
    repeats.TakeCounts(counts);
    TEST_ASSERT_EQUAL_UINT64(1, counts.size());
    repeats.TakeCounts(counts);
    TEST_ASSERT_EQUAL_UINT64(1, counts.size());
}

TEST_GROUP_RUNNER(stdRunLogRepeats)
{
    RUN_TEST_CASE(stdRunLogRepeats, ARepeatIsCountedAndTheCountComesBeforeTheNextMessage);
    RUN_TEST_CASE(stdRunLogRepeats, EightMessagesTakingTurnsAreWrittenOnce);
    RUN_TEST_CASE(stdRunLogRepeats, AMessageThatKeepsComingIsReportedEveryThirtySeconds);
    RUN_TEST_CASE(stdRunLogRepeats, AMessageThatReturnsLaterIsWrittenAgain);
    RUN_TEST_CASE(stdRunLogRepeats, TakingTheCountsEmptiesThem);
}
