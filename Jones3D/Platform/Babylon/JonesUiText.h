// The Babylon column's menu text table (German menus). The menu screens write their labels in
// English in code; JonesUiText_Get translates them when the German language is active. The key is
// the exact English text, gettext style. See the function comments below for the contract.
#ifndef JONES3D_PLATFORM_BABYLON_JONESUITEXT_H
#define JONES3D_PLATFORM_BABYLON_JONESUITEXT_H
#ifndef __cplusplus
#error "JonesUiText.h is C++ only: it names enum class."
#endif

#include <cstddef>

// The menu languages the text table can render. English is the language written in code and the
// fallback for every untranslated text.
enum class JonesUiLanguage
{
    English,
    German,
};

// Translates one English menu label. pEnglish is the key: the exact text the caller shows. When
// German is active and the table holds the key, returns the German UTF-8 text; otherwise returns
// pEnglish unchanged. A null pEnglish yields null. Never allocates: every returned pointer is
// static storage that lives for the whole process. May be called any time after startup.
const char* JonesUiText_Get(const char* pEnglish);

// Sets the active language. Screens read it when they are built, so an already-open screen keeps
// its labels until it is rebuilt; callers that change the language re-run the screen. Safe at any
// time; the language is process-wide and not thread-local.
void JonesUiText_SetLanguage(JonesUiLanguage language);

// The language JonesUiText_Get currently answers with. English until SetLanguage or ApplyConfig
// says otherwise.
JonesUiLanguage JonesUiText_GetLanguage(void);

// Picks the language of the installed game data: German when the identified data release says
// German (JonesMain_GetDataRelease through the JonesData table), otherwise German when the game's
// string table holds its German "restart chapter" text, otherwise English. Reads the string table,
// so call it only after jonesString_Startup. Returns a value; changes nothing.
JonesUiLanguage JonesUiText_DetectGameLanguage(void);

// Reads the config key ui.language ("auto", "en" or "de"; anything else warns and acts as "auto")
// and sets the active language, with "auto" resolving through JonesUiText_DetectGameLanguage.
// Call once the string table is loaded and the data release is known, before any menu is built,
// and again whenever the Menu language option changes. Safe when the config is not open, which
// then counts as "auto".
void JonesUiText_ApplyConfig(void);

#ifdef J3D_TEST
// Test surface: the translation table, for its sanity checks. The count is the number of entries;
// entry fills the two outputs with the entry's static strings, index out of range leaves them
// untouched.
std::size_t JonesUiText_TableCountForTest(void);
void JonesUiText_TableEntryForTest(std::size_t index, const char** pOutEnglish,
    const char** pOutGerman);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESUITEXT_H
