// The end of the run log when the program itself says why it closes.
#include <unity_fixture.h>

#include <filesystem>

#include <std/Babylon/stdRunLogWriter.h>

#include "stdRunLogTestSupport.h"

TEST_GROUP(stdRunLogLastLine);

namespace
{
    std::filesystem::path directory;

    double GetTestSeconds()
    {
        return 0.0;
    }
}

TEST_SETUP(stdRunLogLastLine)
{
    directory = stdRunLogTest_MakeDirectory();
}

TEST_TEAR_DOWN(stdRunLogLastLine)
{
    stdRunLogTest_RemoveDirectory();
}

TEST(stdRunLogLastLine, AnotherEndReplacesTheNormalLastLine)
{
    {
        StdRunLogWriter writer({}, GetTestSeconds);
        TEST_ASSERT_TRUE(writer.Open(directory));
        writer.Write(STDRUNLOG_WARNING, "again");
        writer.Write(STDRUNLOG_WARNING, "again");
        writer.Close("The game closed because of a test.");
        writer.Write(STDRUNLOG_ERROR, "too late");
        writer.Close();
    } // the destructor closes once more
    TEST_ASSERT_EQUAL_STRING(
        "[    0.000] warning: again\n"
        "[    0.000] (repeated 1 more times) warning: again\n"
        "[    0.000] info: The game closed because of a test.\n",
        stdRunLogTest_ReadFile(directory / "JonesLog.txt").c_str());
}

TEST_GROUP_RUNNER(stdRunLogLastLine)
{
    RUN_TEST_CASE(stdRunLogLastLine, AnotherEndReplacesTheNormalLastLine);
}
