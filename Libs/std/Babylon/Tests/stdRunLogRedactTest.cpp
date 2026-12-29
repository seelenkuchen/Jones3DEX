// The run log's removal of home folders and user names, with made-up accounts only.
#include <unity_fixture.h>

#include <string>
#include <string_view>

#include <std/Babylon/stdRunLogRedact.h>

TEST_GROUP(stdRunLogRedact);

namespace
{
    StdRunLogRedact MakeLinux()
    {
        StdRunLogRedact redact;
        redact.AddPath("/home/player1/", "<home>");
        redact.AddPath("/home/player1/.local/share/Game/", "<user-dir>");
        redact.AddUserName("player1");
        return redact;
    }

    StdRunLogRedact MakeWindows()
    {
        StdRunLogRedact redact;
        redact.AddPath("C:/Users/Some Player/", "<home>");
        redact.AddPath("C:\\Users\\Some Player\\AppData\\Roaming\\Game", "<user-dir>");
        redact.AddUserName("Some Player");
        return redact;
    }

    void AssertText(const char* pExpected, const StdRunLogRedact& redact, std::string_view text)
    {
        TEST_ASSERT_EQUAL_STRING(pExpected, redact.Apply(text).c_str());
    }
}

TEST_SETUP(stdRunLogRedact)
{}

TEST_TEAR_DOWN(stdRunLogRedact)
{}

TEST(stdRunLogRedact, TheLongestLinuxPathWins)
{
    const StdRunLogRedact redact = MakeLinux();
    AssertText("<home>", redact, "/home/player1");
    AssertText("<home>/", redact, "/home/player1/");
    AssertText("<home>/games/a.gob", redact, "/home/player1/games/a.gob");
    AssertText("<user-dir>/Jones.cfg", redact, "/home/player1/.local/share/Game/Jones.cfg");
    AssertText("<home>/.local/share/Games/x", redact, "/home/player1/.local/share/Games/x");
}

TEST(stdRunLogRedact, PathsInTheMiddleOfALineGoToo)
{
    const StdRunLogRedact redact = MakeLinux();
    AssertText("cannot open '<home>/a b' (or <home>), <home>.", redact,
        "cannot open '/home/player1/a b' (or /home/player1), /home/player1.");
    AssertText("path=<user-dir>/x:<home>/y", redact,
        "path=/home/player1/.local/share/Game/x:/home/player1/y");
}

TEST(stdRunLogRedact, WindowsPathsMatchInBothSlashStylesAndAnyCase)
{
    const StdRunLogRedact redact = MakeWindows();
    AssertText("open <home>\\Saved Games\\x.nds failed", redact,
        "open C:\\Users\\Some Player\\Saved Games\\x.nds failed");
    AssertText("open <home>/x failed", redact, "open c:/USERS/some player/x failed");
    AssertText("<user-dir>\\Jones.cfg", redact, "c:\\users\\Some Player/appdata\\Roaming\\\\game\\Jones.cfg");
    AssertText("\\\\?\\<home>\\x", redact, "\\\\?\\C:\\Users\\Some Player\\x");
    AssertText("{\"dir\": \"<home>\\\\x\"}", redact, "{\"dir\": \"C:\\\\Users\\\\Some Player\\\\x\"}");
}

TEST(stdRunLogRedact, OtherAccountsAndOtherWaysToTheHomeAreCaught)
{
    const StdRunLogRedact redact = MakeWindows();
    AssertText("C:\\Users\\<user>\\AppData", redact, "C:\\Users\\SOMEPL~1\\AppData");
    AssertText("D:/users/<user>/x", redact, "D:/users/Someone Else/x");
    AssertText("C:\\Documents and Settings\\<user>\\x", redact, "C:\\Documents and Settings\\Else\\x");
    AssertText("'C:\\Users\\<user>'", redact, "'C:\\Users\\Else'");
    AssertText("Z:\\home\\<user>\\game", redact, "Z:\\home\\other\\game");
    AssertText("/home/<user> is missing", redact, "/home/other is missing");
    AssertText("/run/media/<user>/disk", MakeLinux(), "/run/media/player1/disk");
}

TEST(stdRunLogRedact, TextThatOnlyLooksSimilarStays)
{
    const StdRunLogRedact redact = MakeLinux();
    AssertText("/home/", redact, "/home/");
    AssertText("/homepage/index", redact, "/homepage/index");
    AssertText("1/2 of player1", redact, "1/2 of player1");
    AssertText("/run/media/player12/disk", redact, "/run/media/player12/disk");
    AssertText("misc\\homestead\\x.3do", redact, "misc\\homestead\\x.3do");
    AssertText("", redact, "");
}

TEST(stdRunLogRedact, PathsThatNameNoFolderAreIgnored)
{
    StdRunLogRedact redact;
    for ( const std::string_view path : { "", ".", "/", "//", "C:\\", "C:/", "./", "../.." } )
    {
        redact.AddPath(path, "<bad>");
    }
    redact.AddUserName("");
    AssertText("C:\\x /y ./z ../../w", redact, "C:\\x /y ./z ../../w");
}

TEST_GROUP_RUNNER(stdRunLogRedact)
{
    RUN_TEST_CASE(stdRunLogRedact, TheLongestLinuxPathWins);
    RUN_TEST_CASE(stdRunLogRedact, PathsInTheMiddleOfALineGoToo);
    RUN_TEST_CASE(stdRunLogRedact, WindowsPathsMatchInBothSlashStylesAndAnyCase);
    RUN_TEST_CASE(stdRunLogRedact, OtherAccountsAndOtherWaysToTheHomeAreCaught);
    RUN_TEST_CASE(stdRunLogRedact, TextThatOnlyLooksSimilarStays);
    RUN_TEST_CASE(stdRunLogRedact, PathsThatNameNoFolderAreIgnored);
}
