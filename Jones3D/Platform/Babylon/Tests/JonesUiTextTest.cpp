// The tests of the Babylon column's menu text table: translation lookup, table sanity, game
// language detection and the ui.language config. They run in the shared settings test executable,
// whose jonesString_GetString stub answers from JonesUiTest_SetString and whose
// JonesMain_GetDataRelease stub answers from JonesUiTest_SetDataRelease (support file).
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiText.h>

extern "C" void JonesUiTest_SetString(const char* pKey, const char* pValue);
extern "C" void JonesUiTest_SetDataRelease(const char* pRelease);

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
