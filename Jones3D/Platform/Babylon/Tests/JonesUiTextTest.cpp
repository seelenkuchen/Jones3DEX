// The tests of the Babylon column's menu text table: translation lookup, table sanity, game
// language detection and the ui.language config. They run in the shared settings test executable,
// whose jonesString_GetString stub answers from JonesUiTest_SetString and whose
// JonesMain_GetDataRelease stub answers from JonesUiTest_SetDataRelease (support file).
// The last two cases migrate-proof: they build every screen with German active and fail when a
// widget still shows a text that the table holds as an English key.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiEndScreens.h>
#include <Jones3D/Platform/Babylon/JonesUiMainMenu.h>
#include <Jones3D/Platform/Babylon/JonesUiPauseMenu.h>
#include <Jones3D/Platform/Babylon/JonesUiSaveLoad.h>
#include <Jones3D/Platform/Babylon/JonesUiSkin.h>
#include <Jones3D/Platform/Babylon/JonesUiStore.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

extern "C" void JonesUiTest_SetString(const char* pKey, const char* pValue);
extern "C" void JonesUiTest_SetDataRelease(const char* pRelease);

// The message screen builder has no header of its own; only the action-id audit and the German
// screen walk use its screens.
void JonesUiModalMessage_AppendScreensForTest(std::vector<babylon::ui::Screen>& screens);

namespace
{
    using namespace JonesUiSettingsTest;

    // The language is process-wide state; a case switches it and this always leaves English.
    struct LanguageGuard
    {
        LanguageGuard()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }

        ~LanguageGuard()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            JonesUiTest_SetString(nullptr, nullptr);
            JonesUiTest_SetDataRelease(nullptr);
        }
    };

    bool IsValidUtf8(const char* pText)
    {
        const unsigned char* pCur = (const unsigned char*)pText;
        while ( *pCur )
        {
            std::size_t numExtra = 0;
            if ( *pCur < 0x80 )
            {
                ++pCur;
                continue;
            }
            if ( (*pCur & 0xE0) == 0xC0 )
            {
                if ( *pCur < 0xC2 )
                {
                    return false;   // overlong two-byte lead
                }
                numExtra = 1;
            }
            else if ( (*pCur & 0xF0) == 0xE0 )
            {
                numExtra = 2;
            }
            else if ( (*pCur & 0xF8) == 0xF0 )
            {
                numExtra = 3;
            }
            else
            {
                return false;       // stray continuation byte or too-long lead
            }

            ++pCur;
            for ( std::size_t i = 0; i < numExtra; ++i, ++pCur )
            {
                if ( (*pCur & 0xC0) != 0x80 )
                {
                    return false;
                }
            }
        }

        return true;
    }
}

TEST_CASE("the menu text lookup answers English until German is active")
{
    LanguageGuard language;

    // English is active: a known key and an unknown one both come back unchanged.
    CHECK(JonesUiText_Get("Options") == std::string("Options"));
    CHECK(JonesUiText_Get("Not in the table") == std::string("Not in the table"));
    CHECK(JonesUiText_Get(NULL) == nullptr);
    CHECK(JonesUiText_Get("") == std::string(""));

    JonesUiText_SetLanguage(JonesUiLanguage::German);
    CHECK(JonesUiText_Get("Options") == std::string("Optionen"));
    CHECK(JonesUiText_Get("RESUME") == std::string("FORTSETZEN"));
    CHECK(JonesUiText_Get("Not in the table") == std::string("Not in the table"));
    CHECK(JonesUiText_Get(NULL) == nullptr);
}

TEST_CASE("the menu text table is sorted, unique and valid UTF-8")
{
    const std::size_t numEntries = JonesUiText_TableCountForTest();
    CHECK(numEntries > 0u);

    for ( std::size_t i = 0; i < numEntries; ++i )
    {
        const char* pEnglish = nullptr;
        const char* pGerman = nullptr;
        JonesUiText_TableEntryForTest(i, &pEnglish, &pGerman);
        REQUIRE(pEnglish != nullptr);
        REQUIRE(pGerman != nullptr);

        // German values are non-empty and valid UTF-8.
        CHECK(pGerman[0] != '\0');
        CHECK_MESSAGE(IsValidUtf8(pEnglish), pEnglish);
        CHECK_MESSAGE(IsValidUtf8(pGerman), pGerman);

        // Keys are sorted (the lookup binary-searches the table) and unique.
        if ( i > 0 )
        {
            const char* pPrevious = nullptr;
            const char* pPreviousGerman = nullptr;
            JonesUiText_TableEntryForTest(i - 1, &pPrevious, &pPreviousGerman);
            REQUIRE(pPrevious != nullptr);
            CHECK_MESSAGE(std::strcmp(pPrevious, pEnglish) < 0, pEnglish);
        }
    }
}

TEST_CASE("the menu language detection follows the game data")
{
    LanguageGuard language;

    // The release table decides first: the German community patch row says "de".
    JonesUiTest_SetDataRelease("GOG.com, English");
    CHECK(JonesUiText_DetectGameLanguage() == JonesUiLanguage::English);

    JonesUiTest_SetDataRelease("German community patch (INDY5_DE)");
    CHECK(JonesUiText_DetectGameLanguage() == JonesUiLanguage::German);

    // An unknown release: the German restart-chapter text from the string table.
    JonesUiTest_SetDataRelease("Some future release");
    JonesUiTest_SetString("JONES_STR_RESTART", "&Kapitel neu starten");
    CHECK(JonesUiText_DetectGameLanguage() == JonesUiLanguage::German);

    // Nothing known: English.
    JonesUiTest_SetString(nullptr, nullptr);
    JonesUiTest_SetDataRelease(nullptr);
    CHECK(JonesUiText_DetectGameLanguage() == JonesUiLanguage::English);
}

TEST_CASE("the menu language config overrides the detection")
{
    SettingsTestContext testContext;
    ConfigTest config;
    LanguageGuard language;

    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "de"));
    JonesUiText_ApplyConfig();
    CHECK(JonesUiText_GetLanguage() == JonesUiLanguage::German);
    CHECK(JonesUiText_Get("Options") == std::string("Optionen"));

    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "en"));
    JonesUiText_ApplyConfig();
    CHECK(JonesUiText_GetLanguage() == JonesUiLanguage::English);

    // auto follows the detected game language: the German release row.
    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "auto"));
    JonesUiTest_SetDataRelease("German community patch (INDY5_DE)");
    JonesUiText_ApplyConfig();
    CHECK(JonesUiText_GetLanguage() == JonesUiLanguage::German);
    JonesUiTest_SetDataRelease(nullptr);

    // An unknown value warns and acts as auto, which detects English here.
    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "fr"));
    JonesUiText_ApplyConfig();
    CHECK(JonesUiText_GetLanguage() == JonesUiLanguage::English);

    // A missing key counts as auto too.
    REQUIRE(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE, "en"));
    stdConfig_Shutdown();
    stdJSON_Shutdown();
    REQUIRE(stdJSON_Startup());
    REQUIRE(stdConfig_Startup(kConfigPath));
    JonesUiText_ApplyConfig();
    CHECK(JonesUiText_GetLanguage() == JonesUiLanguage::English);
}

namespace
{
    // Restores English whatever the case does inside.
    struct GermanActive
    {
        GermanActive()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::German);
        }

        ~GermanActive()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }
    };

    // Fails when the screen shows a text that the table holds as an English key: the call site
    // wrote it without JonesUiText_Get. Empty texts, format results and the JONES_STR_ keys that
    // the game's own string table answers are not table texts and pass.
    void CheckNotKey(const std::string& text, const std::string& context)
    {
        if ( text.empty() || text.rfind("JONES_STR_", 0) == 0 )
        {
            return;
        }

        // The message is parenthesized so doctest treats the whole concatenation as one.
        CHECK_MESSAGE(JonesUiText_Get(text.c_str()) == text,
            (context + ": shows the untranslated table key '" + text + "'"));
    }

    void CheckScreenTranslated(const babylon::ui::Screen& screen, const char* pName)
    {
        const std::string where = std::string("screen ") + pName;
        CheckNotKey(screen.title, where + " title");
        for ( const std::string& tab : screen.tabs )
        {
            CheckNotKey(tab, where + " tab");
        }
        for ( const std::string& help : screen.help )
        {
            CheckNotKey(help, where + " help");
        }

        for ( std::size_t i = 0; i < screen.widgets.size(); ++i )
        {
            const std::string row = where + " widget " + std::to_string(i);
            if ( const babylon::ui::Label* pLabel =
                    std::get_if<babylon::ui::Label>(&screen.widgets[i]) )
            {
                // Label.value carries data (paths, numbers, table-resolved names), not a
                // column-written word; only the row name is checked.
                CheckNotKey(pLabel->text, row + " label");
            }
            else if ( const babylon::ui::Button* pButton =
                    std::get_if<babylon::ui::Button>(&screen.widgets[i]) )
            {
                CheckNotKey(pButton->text, row + " button");
            }
            else if ( const babylon::ui::Toggle* pToggle =
                    std::get_if<babylon::ui::Toggle>(&screen.widgets[i]) )
            {
                CheckNotKey(pToggle->text, row + " toggle");
            }
            else if ( const babylon::ui::Slider* pSlider =
                    std::get_if<babylon::ui::Slider>(&screen.widgets[i]) )
            {
                CheckNotKey(pSlider->text, row + " slider");
            }
            else if ( const babylon::ui::Choice* pChoice =
                    std::get_if<babylon::ui::Choice>(&screen.widgets[i]) )
            {
                CheckNotKey(pChoice->text, row + " choice");
                for ( const std::string& option : pChoice->options )
                {
                    CheckNotKey(option, row + " choice option");
                }
            }
            else if ( const babylon::ui::List* pList =
                    std::get_if<babylon::ui::List>(&screen.widgets[i]) )
            {
                CheckNotKey(pList->text, row + " list heading");
                for ( const babylon::ui::ListItem& item : pList->items )
                {
                    CheckNotKey(item.text, row + " list row");
                }
            }
            else if ( const babylon::ui::BindingCapture* pCapture =
                    std::get_if<babylon::ui::BindingCapture>(&screen.widgets[i]) )
            {
                CheckNotKey(pCapture->text, row + " capture");
            }
            else if ( const babylon::ui::TextEntry* pEntry =
                    std::get_if<babylon::ui::TextEntry>(&screen.widgets[i]) )
            {
                CheckNotKey(pEntry->text, row + " entry label");
            }
        }
    }
}

TEST_CASE("the German table carries one text of every migrated screen")
{
    LanguageGuard language;
    JonesUiText_SetLanguage(JonesUiLanguage::German);

    // Options shell: tabs, buttons, shared help.
    CHECK(JonesUiText_Get("Gameplay") == std::string("Spiel"));
    CHECK(JonesUiText_Get("Controls") == std::string("Steuerung"));
    CHECK(JonesUiText_Get("Display") == std::string("Grafik"));
    CHECK(JonesUiText_Get("Game data") == std::string("Spieldaten"));
    CHECK(JonesUiText_Get("Sound") == std::string("Sound")); // no entry: stays as written
    CHECK(JonesUiText_Get("Apply") == std::string("\xC3\x9C" "bernehmen"));
    CHECK(JonesUiText_Get("Save and close.") ==
        std::string("Speichern und schlie\xC3\x9F" "en."));

    // Gameplay rows and help.
    CHECK(JonesUiText_Get("Difficulty") == std::string("Schwierigkeitsgrad"));
    CHECK(JonesUiText_Get("Blood Splatter Effect") == std::string("Bluteffekte"));
    CHECK(JonesUiText_Get("Set by this build.") ==
        std::string("In dieser Version fest eingestellt."));
    CHECK(JonesUiText_Get("Smoother motion on fast screens. Takes effect after a restart.") ==
        std::string("Fl\xC3\xBC" "ssigere Bewegung auf schnellen Bildschirmen. "
            "Ben\xC3\xB6" "tigt Neustart."));

    // Controls rows and a format-message key.
    CHECK(JonesUiText_Get("Scheme") == std::string("Schema"));
    CHECK(JonesUiText_Get("Keyboard & Mouse") == std::string("Tastatur & Maus"));
    CHECK(JonesUiText_Get("The name \"%s\" is not a valid file name.") ==
        std::string("\xE2\x80\x9E" "%s\xE2\x80\x9C ist kein g\xC3\xBC" "ltiger Dateiname."));

    // Button Layout screen.
    CHECK(JonesUiText_Get("BUTTON LAYOUT") == std::string("TASTENBELEGUNG"));
    CHECK(JonesUiText_Get("Bind") == std::string("Belegen"));
    CHECK(JonesUiText_Get("Press a key...") ==
        std::string("Taste dr\xC3\xBC" "cken \xE2\x80\xA6"));
    CHECK(JonesUiText_Get("Not bound") == std::string("Nicht belegt"));

    // Display rows and the restart-suffix rule.
    // Display rows and the restart-suffix rule. "Higher is stronger." only occurs inside the
    // full help sentences below, so it is not a key of its own.
    CHECK(JonesUiText_Get("Resolution") == std::string("Aufl\xC3\xB6" "sung"));
    CHECK(JonesUiText_Get("Anti-aliasing") == std::string("Kantengl\xC3\xA4" "ttung"));
    CHECK(JonesUiText_Get("Off") == std::string("Aus"));
    CHECK(JonesUiText_Get("Higher is stronger.") == std::string("Higher is stronger."));
    CHECK(JonesUiText_Get("Soft glow around bright light. Higher is stronger. Takes effect "
            "after a restart.") ==
        std::string("Weiches Leuchten um helles Licht. H\xC3\xB6" "her ist intensiver. "
            "Ben\xC3\xB6" "tigt Neustart."));

    // Brightness calibration.
    CHECK(JonesUiText_Get("Brightness...") == std::string("Helligkeit \xE2\x80\xA6"));
    CHECK(JonesUiText_Get("Default") == std::string("Standard"));

    // Sound rows (the tab name stays Sound, decided 2026-12-07).
    CHECK(JonesUiText_Get("Sound settings") == std::string("Soundeinstellungen"));
    CHECK(JonesUiText_Get("Volume") == std::string("Lautst\xC3\xA4" "rke"));

    // Game data tab.
    CHECK(JonesUiText_Get("Release") == std::string("Version"));
    CHECK(JonesUiText_Get("Folder") == std::string("Ordner"));
    CHECK(JonesUiText_Get("Unknown") == std::string("Unbekannt"));

    // Save/load, end screens, modal messages and prompts.
    CHECK(JonesUiText_Get("New save") == std::string("Neuer Spielstand"));
    CHECK(JonesUiText_Get("Chapter") == std::string("Kapitel"));
    CHECK(JonesUiText_Get("Insert CD 1") == std::string("CD 1 einlegen"));
    CHECK(JonesUiText_Get("Select") == std::string("Ausw\xC3\xA4" "hlen"));
    CHECK(JonesUiText_Get("Tabs") == std::string("Reiter"));
    CHECK(JonesUiText_Get("  %d  (%d held)") == std::string("  %d  (%d im Besitz)"));
    CHECK(JonesUiText_Get("Use") == std::string("Benutzen"));
    CHECK(JonesUiText_Get("Push | Pull") == std::string("Schieben | Ziehen"));
    CHECK(JonesUiText_Get(
            "You must quit and restart the game for the high poly option to take effect.") ==
        std::string("Die Option f\xC3\xBC" "r viele Polygone wirkt erst nach Beenden und "
            "Neustart des Spiels."));

    // The skins carry the Toggle value words of the language active at their creation; the
    // walk case cannot see them because babylon::ui draws them, not the Screen widgets.
    CHECK(JonesUiText_Get("On") == std::string("Ein"));
    const babylon::ui::Skin germanSkin = JonesUiSkin_Create(0, 0, nullptr, 0);
    CHECK(germanSkin.toggleOnText == std::string("Ein"));
    CHECK(germanSkin.toggleOffText == std::string("Aus"));
    const babylon::ui::Skin germanList = JonesUiSkin_CreateMainMenu(0, nullptr);
    CHECK(germanList.toggleOnText == std::string("Ein"));
    CHECK(germanList.toggleOffText == std::string("Aus"));
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    const babylon::ui::Skin englishSkin = JonesUiSkin_Create(0, 0, nullptr, 0);
    CHECK(englishSkin.toggleOnText == std::string("On"));
    CHECK(englishSkin.toggleOffText == std::string("Off"));
}

TEST_CASE("screens built in German show no untranslated table key")
{
    SettingsTestContext testContext;
    ConfigTest config;
    GermanActive german;

    std::vector<babylon::ui::Screen> screens;

    JonesUiMainMenu_AppendScreensForTest(screens);
    JonesUiModalMessage_AppendScreensForTest(screens);
    JonesUiSaveLoad_AppendScreensForTest(screens);
    JonesUiStore_AppendScreensForTest(screens);
    JonesUiControls_AppendScreensForTest(screens);
    JonesUiDisplay_AppendScreensForTest(screens);
    JonesUiBrightness_AppendScreensForTest(screens);
    JonesUiGameplay_AppendScreensForTest(screens);
    JonesUiSound_AppendScreensForTest(screens);

    screens.push_back(JonesUiPauseMenu_BuildScreen());

    const JonesUiOptionsData optionsData{};
    for ( std::size_t tab = 0; tab < 5; ++tab )
    {
        screens.push_back(JonesUiOptions_BuildTabScreenForTest(tab, optionsData));
    }

    const SithGameStatistics statistics{};
    screens.push_back(JonesUiStatistics_BuildScreen(statistics, 0));
    screens.push_back(JonesUiLevelCompleted_BuildScreen(0, 0, 0, 0, 0));
    screens.push_back(JonesUiGameOver_BuildScreen(true));

    REQUIRE(screens.size() >= 17u);
    for ( const babylon::ui::Screen& screen : screens )
    {
        CheckScreenTranslated(screen, screen.title.empty() ? "(list)" : screen.title.c_str());
    }

    // The prompt bars: the modal loop's and the Button Layout screen's own.
    const babylon::input::LastDevice keyboard;
    const JonesUiPromptAssets assets;
    for ( const babylon::ui::Prompt& prompt :
            JonesUiPrompts_Build(assets, keyboard, true, true, true) )
    {
        CheckNotKey(prompt.label, "prompt bar");
    }

    const JonesUiPromptIcons icons;
    for ( const babylon::ui::Prompt& prompt : JonesUiButtonLayout_BuildPromptsForTest(icons) )
    {
        CheckNotKey(prompt.label, "button layout prompt");
    }
}

TEST_CASE("the menu uppercasing keeps UTF-8 umlauts uppercase")
{
    // The list style of the main and pause menu uppercases the shown text; German texts and the
    // game's umlaut strings arrive here as UTF-8.
    CHECK(JonesUiMainMenu_UppercaseForTest("resume") == std::string("RESUME"));
    CHECK(JonesUiMainMenu_UppercaseForTest("Men\xC3\xBC") == std::string("MEN\xC3\x9C"));
    CHECK(JonesUiMainMenu_UppercaseForTest("Optionen") == std::string("OPTIONEN"));
    // The sharp s keeps its single-character form, like the old Latin-1 pass decided.
    CHECK(JonesUiMainMenu_UppercaseForTest("Gro\xC3\x9F" "e") == std::string("GRO\xC3\x9F" "E"));
    // Three-byte sequences (the ellipsis) and the division sign stay untouched.
    CHECK(JonesUiMainMenu_UppercaseForTest("dr\xC3\xBC" "cken \xE2\x80\xA6") ==
        std::string("DR\xC3\x9C" "CKEN \xE2\x80\xA6"));
    CHECK(JonesUiMainMenu_UppercaseForTest("a\xC3\xB7" "b") == std::string("A\xC3\xB7" "B"));
}
