// The Babylon column's menu text table; see JonesUiText.h. English is the language the menu
// screens write in code; with the German language active JonesUiText_Get answers from the table
// below. The screens resolve their labels when they are built, so a language change shows up on
// the next screen build.
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Main/JonesData.h>
#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Main/jonesString.h>

#include <std/General/std.h>
#include <std/General/stdConfig.h>
#include <std/General/stdUtil.h>

#include <cstdio>
#include <cstring>

namespace
{
    struct JonesUiTextEntry
    {
        const char* pEnglish;  // The key: the exact literal a screen passes to JonesUiText_Get.
        const char* pGerman;   // UTF-8, \x-escaped so the source stays ASCII like its neighbours.
    };

    // The German menu texts, owner-approved 2026-12-07 (informal "du" where a text addresses the
    // player). This first step covers the main menu, the pause menu and the Menu language row;
    // the other screens join in the follow-up task. Keys that the game's string table already
    // answers (JONES_STR_* through JonesUiContext_ResolveString) are not listed here; only the
    // readable English fallbacks and the texts this column writes itself are.
    //
    // The table must stay sorted by strcmp on the English key (the lookup binary-searches it)
    // and free of duplicate keys; JonesUiTextTest checks both, together with the UTF-8 of every
    // German value.
    const JonesUiTextEntry g_aTextTable[] =
    {
        { "Automatic", "Automatisch" },
        { "Continue", "Fortsetzen" },
        { "EXIT GAME", "SPIEL VERLASSEN" },
        { "Exit Game", "Spiel verlassen" },
        { "Language of the menus. Automatic follows the game data.",
            "Sprache der Men\xC3\xBCs. Automatisch folgt den Spieldaten." },
        { "Load Game", "Spielstand laden" },
        { "Menu language", "Men\xC3\xBCsprache" },
        { "New Game", "Neues Spiel" },
        { "Options", "Optionen" },
        { "RESUME", "FORTSETZEN" },
        { "STATISTICS", "STATISTIK" },
        { "Save Game", "Spielstand speichern" },
    };

    // The language JonesUiText_Get answers with. English is the state before the first
    // JonesUiText_ApplyConfig, so an untranslated or headless run shows the code text.
    JonesUiLanguage g_language = JonesUiLanguage::English;

    // The restart-chapter text of the German game's misc\jonesstrings.uni. The table stores one
    // byte per character (Latin-1); this text is plain ASCII, so the byte sequences agree.
    const char g_pGermanRestartText[] = "&Kapitel neu starten";

    const JonesUiTextEntry* LookupEntry(const char* pEnglish)
    {
        std::size_t lo  = 0;
        std::size_t num = STD_ARRAYLEN(g_aTextTable);
        while ( lo < num )
        {
            const std::size_t mid  = lo + (num - lo) / 2;
            const int comparison   = std::strcmp(g_aTextTable[mid].pEnglish, pEnglish);
            if ( comparison == 0 )
            {
                return &g_aTextTable[mid];
            }

            if ( comparison < 0 )
            {
                lo = mid + 1;
            }
            else
            {
                num = mid;
            }
        }

        return nullptr;
    }
}

const char* JonesUiText_Get(const char* pEnglish)
{
    if ( !pEnglish || g_language != JonesUiLanguage::German )
    {
        return pEnglish;
    }

    const JonesUiTextEntry* pEntry = LookupEntry(pEnglish);
    return pEntry ? pEntry->pGerman : pEnglish;
}

void JonesUiText_SetLanguage(JonesUiLanguage language)
{
    g_language = language;
}

JonesUiLanguage JonesUiText_GetLanguage(void)
{
    return g_language;
}

JonesUiLanguage JonesUiText_DetectGameLanguage(void)
{
    // The identified data release answers first: its row carries the two-letter language code.
    const char* pReleaseName = JonesMain_GetDataRelease();
    if ( pReleaseName )
    {
        const char* pLanguage = JonesData_GetReleaseLanguage(pReleaseName);
        if ( pLanguage && std::strcmp(pLanguage, "de") == 0 )
        {
            return JonesUiLanguage::German;
        }
    }

    // An unknown release: the game's own restart text tells the two languages apart. Before
    // jonesString_Startup the lookup answers NULL, which keeps the English default.
    const char* pRestart = jonesString_GetString("JONES_STR_RESTART");
    if ( pRestart && std::strcmp(pRestart, g_pGermanRestartText) == 0 )
    {
        return JonesUiLanguage::German;
    }

    return JonesUiLanguage::English;
}

void JonesUiText_ApplyConfig(void)
{
    char aLanguage[16] = { 0 };
    std::snprintf(aLanguage, sizeof(aLanguage), "%s", "auto");
    if ( stdConfig_HasStarted() )
    {
        static_cast<void>(stdConfig_GetString(JONESCONFIG_CFG_UI_LANGUAGE, aLanguage,
            sizeof(aLanguage), "auto"));
    }

    if ( std::strcmp(aLanguage, "de") == 0 )
    {
        JonesUiText_SetLanguage(JonesUiLanguage::German);
        return;
    }
    if ( std::strcmp(aLanguage, "en") == 0 )
    {
        JonesUiText_SetLanguage(JonesUiLanguage::English);
        return;
    }
    if ( std::strcmp(aLanguage, "auto") != 0 )
    {
        STDLOG_WARNING("JonesUiText: unknown ui.language value '%s', using 'auto'.\n",
            aLanguage);
    }

    JonesUiText_SetLanguage(JonesUiText_DetectGameLanguage());
}

#ifdef J3D_TEST
std::size_t JonesUiText_TableCountForTest(void)
{
    return STD_ARRAYLEN(g_aTextTable);
}

void JonesUiText_TableEntryForTest(std::size_t index, const char** pOutEnglish,
    const char** pOutGerman)
{
    if ( index < STD_ARRAYLEN(g_aTextTable) )
    {
        *pOutEnglish = g_aTextTable[index].pEnglish;
        *pOutGerman  = g_aTextTable[index].pGerman;
    }
}
#endif
