// Added: the Babylon column's Gameplay settings screen; see JonesUiGameplaySettings.h.
//
// Original behavior, from (git show 82b8f607^:Jones3D/Platform/Win32/jonesConfig.c):
// - jonesConfig_ShowGamePlayOptions (line 4320) returns 1 when the dialog's OK is pressed and 2 on
//   cancel (EndDialog with the command id).
// - Its init (line 4443) checked the Show Text, Show Hints, Rotate Map and Default To Run boxes,
//   the Aim Reticle and Blood Splatter boxes added in the port, and set the difficulty slider and
//   its text from the running game.
// - Its OK handler (line 4586) called sithVoice_ShowText and wrote gameplay.showText,
//   sithOverlayMap_EnableMapRotation and wrote gameplay.mapRotation,
//   sithOverlayMap_SetShowHints and wrote gameplay.showHints, sithSetGameDifficulty and wrote
//   gameplay.difficulty, stored Default to Run and changed the control options run bit,
//   JonesReticle_Enable and sithWeapon_EnableBloodSplatter (each writes its own key on a change).
//
// The profile row shows the run's game.profile. The cvar is ReadOnly and fixed by the build's
// JONES3D_QOL_IMPROVEMENTS switch, and no game code reads it at startup (only the state trace
// reports it), so the row is disabled: a choice here cannot change the simulation.
//
// Added: the enhancements that are already Jones.cfg keys with a QOL default are toggles. Their
// modules read the keys at their own startup, so a change applies the next time that module opens
// (the next start for a normal session); Retail disables the rows and writes them off.
#include <Jones3D/Platform/Babylon/JonesUiGameplaySettings.h>

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesHudDpad.h>
#include <Jones3D/Display/JonesNewInventory.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Display/JonesReticle.h>
#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Main/JonesFixedTick.h>
#include <Jones3D/Play/jonesInventory.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiModal.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithPuppet.h>
#include <sith/Gameplay/sithFasterMoves.h>
#include <sith/Gameplay/sithLadderGrab.h>
#include <sith/Gameplay/sithMoveAssist.h>
#include <sith/Gameplay/sithOverlayMap.h>
#include <sith/Gameplay/sithPushChain.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithMaterial.h>
#include <sith/World/sithVoice.h>
#include <sith/World/sithWeapon.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/std.h>
#include <std/General/stdConfig.h>
#include <std/General/stdUtil.h>

#include <babylon/ui/Screen.h>
#include <babylon/ui/Types.h>
#include <babylon/ui/Ui.h>
#include <babylon/ui/UiEvent.h>
#include <babylon/ui/Widget.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace
{
    constexpr int kJonesDialogOk     = 1;
    constexpr int kJonesDialogCancel = 2;

    constexpr babylon::ui::ActionId kJonesGameplayActionOk   = 1;
    constexpr babylon::ui::ActionId kJonesGameplayActionBack = 2;

    // The run bit in sithControl_g_controlOptions that the original Default To Run option set.
    constexpr int kJonesGameplayRunOption = 0x02;

    // Added: the original dialog took its captions from the dialog resource, which holds no
    // JONES_STR key. The English text is used until one exists.
    constexpr const char* kJonesGameplayShowTextText       = "Show Text";            // TODO: [COMPAT]
    constexpr const char* kJonesGameplayShowHintsText      = "Show Hints";           // TODO: [COMPAT]
    constexpr const char* kJonesGameplayRotateMapText      = "Rotate Map";           // TODO: [COMPAT]
    constexpr const char* kJonesGameplayDifficultyText     = "Difficulty";           // TODO: [COMPAT]
    constexpr const char* kJonesGameplayDefaultRunText     = "Default to Run";       // TODO: [COMPAT]
    constexpr const char* kJonesGameplayReticleText        = "Aim Reticle";          // TODO: [COMPAT]
    constexpr const char* kJonesGameplayBloodText          = "Blood Splatter Effect"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayProfileText        = "Profile";              // TODO: [COMPAT]
    constexpr const char* kJonesGameplayEnhancedText       = "Enhanced";             // TODO: [COMPAT]
    constexpr const char* kJonesGameplayRetailText         = "Retail";               // TODO: [COMPAT]
    constexpr const char* kJonesGameplayProfileNoteText    =
        "Profile is fixed by this build."; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayEnhancementsText   = "Enhancements";         // TODO: [COMPAT]
    constexpr const char* kJonesGameplayInteractionPromptsText = "Interaction prompts"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayDpadDisplayText = "D-pad display"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayDpadOffText     = "Off"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayDpadFadeText    = "Fade"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayDpadAlwaysText  = "Always"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayWeaponWheelText = "Weapon wheel"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayWeaponWheelSlowMotionText =
        "Weapon wheel slow motion"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayNewInventoryText = "New inventory"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayQuickWhipText = "Quick whip"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayEasierMovesText = "Easier climbing"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayAutoGrabLaddersText = "Auto-grab ladders"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayKeepPushingText = "Keep pushing blocks"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayFasterMovesText = "Faster moves"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayFireFlashText      =
        "Weapon fire flash"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayExternalMaterialsText =
        "External CND materials"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayExternalKeyframesText =
        "External CND keyframes"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayFixedTickText =
        "Simulation tick"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayMenuLanguageText = "Menu language"; // TODO: [COMPAT]
    constexpr const char* kJonesGameplayMenuLangAutoText = "Automatic";     // TODO: [COMPAT]
    constexpr const char* kJonesGameplayMenuLangEnglishText = "English";
    constexpr const char* kJonesGameplayMenuLangGermanText = "Deutsch";

    // The ui.language value of each Menu language choice, in choice order. The "English" and
    // "Deutsch" labels stay in their own language, so JonesUiText_Get has no entry for them.
    const char* const kJonesGameplayMenuLanguageKeys[] = { "auto", "en", "de" };

    // Added: M9.23/ADR-0039. The option is a toggle: Off, or On at the game's 50 Hz physics rate.
    constexpr int kJonesGameplayFixedTickRate = JONESFIXEDTICK_RATE_HZ;

    bool JonesUiGameplay_ReadToggle(const babylon::ui::Ui& ui, babylon::ui::ScreenId screen,
        std::size_t index, bool& value)
    {
        const std::optional<babylon::ui::WidgetValue> pValue = ui.widgetValue(screen, index);
        if ( !pValue || !std::holds_alternative<bool>(*pValue) )
        {
            return false;
        }

        value = std::get<bool>(*pValue);
        return true;
    }

    bool JonesUiGameplay_ReadChoice(const babylon::ui::Ui& ui, babylon::ui::ScreenId screen,
        std::size_t index, std::size_t& value)
    {
        const std::optional<babylon::ui::WidgetValue> pValue = ui.widgetValue(screen, index);
        if ( !pValue || !std::holds_alternative<std::int64_t>(*pValue) )
        {
            return false;
        }

        value = (std::size_t)std::max<std::int64_t>(0, std::get<std::int64_t>(*pValue));
        return true;
    }

    bool JonesUiGameplay_ReadConfigBool(const char* pKey, bool defaultValue)
    {
        return stdConfig_HasStarted() ? stdConfig_GetBool(pKey, defaultValue) : defaultValue;
    }

    int JonesUiGameplay_ReadConfigInt(const char* pKey, int defaultValue)
    {
        return stdConfig_HasStarted() ? stdConfig_GetInt(pKey, defaultValue) : defaultValue;
    }

    void JonesUiGameplay_ReadConfigStr(const char* pKey, char* pDst, size_t size,
        const char* pDefault)
    {
        if ( stdConfig_HasStarted() )
        {
            static_cast<void>(stdConfig_GetString(pKey, pDst, size, pDefault));
            return;
        }

        std::snprintf(pDst, size, "%s", pDefault);
    }

    // Added: the stored key is on when it is 50 or an old positive rate; a negative value keeps
    // the build's default (on in Enhanced), and 0 is Off. Retail is always off.
    bool JonesUiGameplay_FixedTickEnabled(bool bEnhancedProfile, int rateHz)
    {
        return bEnhancedProfile && rateHz != 0;
    }

    // The Menu language choice index of a stored ui.language value. An unknown value (and a
    // missing key, which reads as "auto") is Automatic, like JonesUiText_ApplyConfig treats it.
    std::size_t JonesUiGameplay_MenuLanguageIndex(const char* pValue)
    {
        for ( std::size_t i = 0; i < STD_ARRAYLEN(kJonesGameplayMenuLanguageKeys); ++i )
        {
            if ( std::strcmp(pValue, kJonesGameplayMenuLanguageKeys[i]) == 0 )
            {
                return i;
            }
        }

        return 0;
    }

    void JonesUiGameplay_SetConfigBool(const char* pKey, bool value)
    {
        if ( stdConfig_HasStarted() )
        {
            static_cast<void>(stdConfig_SetBool(pKey, value));
        }
    }

    void JonesUiGameplay_SetConfigInt(const char* pKey, int value)
    {
        if ( stdConfig_HasStarted() )
        {
            static_cast<void>(stdConfig_SetInt(pKey, value));
        }
    }

    // Row labels this column writes in English: resolved through the menu language table and
    // then the game's string table, the path JonesUiContext_ResolveString takes for a text that
    // is not a JONES_STR_ key.
    std::string JonesUiGameplay_RowLabel(const char* pEnglish)
    {
        return JonesUiContext_ResolveString(JonesUiText_Get(pEnglish));
    }

    std::string JonesUiGameplay_DifficultyLabel(int difficulty)
    {
        char aKey[32] = { 0 };
        std::snprintf(aKey, sizeof(aKey), "JONES_STR_HARD%d", difficulty);

        const std::string text = JonesUiContext_ResolveString(aKey);
        // The string table returns the key itself when it has no entry, which is the case in a
        // unit test with no game assets.
        if ( text == aKey )
        {
            return std::to_string(difficulty);
        }

        return text;
    }

    babylon::ui::Screen BuildGameplayScreen(bool bEnhancedProfile,
        const JonesUiGameplayValues& values, JonesUiGameplayLayout& layout)
    {
        babylon::ui::Screen screen;
        screen.title = JonesUiContext_ResolveString("JONES_STR_GMPLY_OPTS");

        layout.showText = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayShowTextText), std::string(), true,
            values.bShowText });

        layout.showHints = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayShowHintsText), std::string(), true,
            values.bShowHints });

        layout.rotateMap = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayRotateMapText), std::string(), true,
            values.bRotateMap });

        std::vector<std::string> difficultyOptions;
        const int maxDifficulty = (int)jonesInventory_GetMaxDifficultyLevel();
        difficultyOptions.reserve((std::size_t)maxDifficulty + 1);
        for ( int cur = 0; cur <= maxDifficulty; ++cur )
        {
            difficultyOptions.push_back(JonesUiGameplay_DifficultyLabel(cur));
        }

        layout.difficulty = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Choice{
            JonesUiGameplay_RowLabel(kJonesGameplayDifficultyText), std::string(),
            std::move(difficultyOptions), true,
            std::min(values.difficulty, (std::size_t)maxDifficulty) });

        layout.defaultRun = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayDefaultRunText), std::string(), true,
            values.bDefaultRun });

        layout.reticle = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayReticleText), std::string(), true,
            values.bReticle });

        layout.blood = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayBloodText), std::string(), true,
            values.bBlood });

        // The profile is fixed by the build, so the row is shown but cannot be changed.
        layout.profile = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Choice{
            JonesUiGameplay_RowLabel(kJonesGameplayProfileText), std::string(),
            { JonesUiGameplay_RowLabel(kJonesGameplayEnhancedText),
                JonesUiGameplay_RowLabel(kJonesGameplayRetailText) },
            false, bEnhancedProfile ? 0u : 1u });

        screen.widgets.emplace_back(babylon::ui::Label{
            JonesUiGameplay_RowLabel(kJonesGameplayProfileNoteText), std::string() });

        screen.widgets.emplace_back(babylon::ui::Label{
            JonesUiGameplay_RowLabel(kJonesGameplayEnhancementsText), std::string() });

        layout.interactionPrompts = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayInteractionPromptsText), std::string(),
            bEnhancedProfile, values.bInteractionPrompts });

        layout.dpadDisplay = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Choice{
            JonesUiGameplay_RowLabel(kJonesGameplayDpadDisplayText), std::string(),
            { JonesUiGameplay_RowLabel(kJonesGameplayDpadOffText),
                JonesUiGameplay_RowLabel(kJonesGameplayDpadFadeText),
                JonesUiGameplay_RowLabel(kJonesGameplayDpadAlwaysText) },
            bEnhancedProfile,
            std::min(values.dpadDisplay, (std::size_t)JONESHUD_DPADMODE_ALWAYS) });

        layout.weaponWheel = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayWeaponWheelText), std::string(),
            bEnhancedProfile, values.bWeaponWheel });

        layout.weaponWheelSlowMotion = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayWeaponWheelSlowMotionText), std::string(),
            bEnhancedProfile, values.bWeaponWheelSlowMotion });

        // Added: the new inventory row sits below the wheel rows and is greyed out while the
        // wheel is off or in Retail.
        layout.newInventory = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayNewInventoryText), std::string(),
            bEnhancedProfile && values.bWeaponWheel && J3D_QOL_VALUE(true, false),
            values.bNewInventory });

        layout.quickWhip = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayQuickWhipText), std::string(),
            bEnhancedProfile, values.bQuickWhip });

        layout.easierMoves = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayEasierMovesText), std::string(),
            bEnhancedProfile, values.bEasierMoves });

        layout.autoGrabLadders = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayAutoGrabLaddersText), std::string(),
            bEnhancedProfile, values.bAutoGrabLadders });

        layout.keepPushing = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayKeepPushingText), std::string(),
            bEnhancedProfile, values.bKeepPushing });

        layout.fasterMoves = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayFasterMovesText), std::string(),
            bEnhancedProfile, values.bFasterMoves });

        layout.fireFlash = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayFireFlashText), std::string(),
            bEnhancedProfile, values.bFireFlash });

        layout.externalMaterials = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayExternalMaterialsText), std::string(),
            bEnhancedProfile, values.bExternalMaterials });

        layout.externalKeyframes = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayExternalKeyframesText), std::string(),
            bEnhancedProfile, values.bExternalKeyframes });

        // Added: M9.23/ADR-0039. Run the simulation at a fixed 50 Hz step, the game's physics
        // rate, and draw interpolated frames between ticks; Off keeps the measured frame time.
        // Read at startup, so it applies on restart.
        layout.fixedTick = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiGameplay_RowLabel(kJonesGameplayFixedTickText), std::string(),
            bEnhancedProfile, values.bFixedTick });

        // The menu language of this column's own screens. Presentation only, both profiles: it
        // writes ui.language, and applying it (below, in the OK handler) takes effect for the
        // next screen the menus build.
        layout.menuLanguage = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Choice{
            JonesUiGameplay_RowLabel(kJonesGameplayMenuLanguageText),
            std::string(),
            { JonesUiGameplay_RowLabel(kJonesGameplayMenuLangAutoText),
                JonesUiGameplay_RowLabel(kJonesGameplayMenuLangEnglishText),
                JonesUiGameplay_RowLabel(kJonesGameplayMenuLangGermanText) },
            true, values.menuLanguage });

        layout.ok = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiContext_ResolveString("OK"), kJonesGameplayActionOk, true });

        layout.back = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiContext_ResolveString("JONES_STR_CANCEL"), kJonesGameplayActionBack, true });

        screen.backResult   = kJonesDialogCancel;
        screen.initialFocus = 0;
        return screen;
    }
}

JonesUiGameplayValues JonesUiGameplay_LoadValues(bool bEnhancedProfile)
{
    const int maxDifficulty = (int)jonesInventory_GetMaxDifficultyLevel();
    const int currentDifficulty = std::clamp(sithGetGameDifficulty(), 0, maxDifficulty);

    JonesUiGameplayValues values;
    values.bShowText          = sithVoice_GetShowText() != 0;
    values.bShowHints         = sithOverlayMap_GetShowHints() != 0;
    values.bRotateMap         = sithOverlayMap_GetMapRotation() != 0;
    values.difficulty         = (std::size_t)currentDifficulty;
    // Altered: the row shows the Default to Run setting of the active keyboard style.
    const SithControlDefaultRunSetting defaultRunSetting =
        sithControl_GetDefaultRunSetting(bEnhancedProfile);
    values.bDefaultRun        = sithControl_GetDefaultRun(bEnhancedProfile);
    values.pDefaultRunKey     = defaultRunSetting.pKey;
    values.bDefaultRunLoaded  = values.bDefaultRun;
    values.bReticle           = JonesReticle_IsEnabled();
    values.bBlood             = sithWeapon_IsBloodSplatterEnabled();
    values.bInteractionPrompts = bEnhancedProfile && JonesHud_IsInteractionPromptsEnabled();
    values.dpadDisplay = bEnhancedProfile
        ? std::min((std::size_t)JonesHudDpad_GetMode(), (std::size_t)JONESHUD_DPADMODE_ALWAYS)
        : (std::size_t)JONESHUD_DPADMODE_OFF;
    values.bWeaponWheel = bEnhancedProfile && JonesWeaponWheelGame_IsEnabled();
    values.bWeaponWheelSlowMotion = bEnhancedProfile
        && JonesWeaponWheelGame_IsSlowMotionEnabled();
    values.bNewInventory      = bEnhancedProfile && JonesNewInventory_IsEnabled();
    values.bQuickWhip         = bEnhancedProfile && sithWeapon_IsQuickWhipEnabled();
    values.bEasierMoves       = bEnhancedProfile && sithMoveAssist_IsEnabled();
    values.bAutoGrabLadders   = bEnhancedProfile && sithLadderGrab_IsEnabled();
    values.bKeepPushing       = bEnhancedProfile && sithPushChain_IsEnabled();
    values.bFasterMoves       = bEnhancedProfile && sithFasterMoves_IsEnabled();
    values.bFireFlash         = bEnhancedProfile && JonesUiGameplay_ReadConfigBool(
        SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED, true);
    values.bExternalMaterials = bEnhancedProfile && JonesUiGameplay_ReadConfigBool(
        SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL, true);
    values.bExternalKeyframes = bEnhancedProfile && JonesUiGameplay_ReadConfigBool(
        SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL, true);
    values.bFixedTick = JonesUiGameplay_FixedTickEnabled(bEnhancedProfile,
        JonesUiGameplay_ReadConfigInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK,
            JONESFIXEDTICK_DEFAULT_RATE));

    char aMenuLanguage[16] = { 0 };
    JonesUiGameplay_ReadConfigStr(JONESCONFIG_CFG_UI_LANGUAGE, aMenuLanguage,
        sizeof(aMenuLanguage), "auto");
    values.menuLanguage = JonesUiGameplay_MenuLanguageIndex(aMenuLanguage);
    return values;
}

babylon::ui::Screen JonesUiGameplay_BuildScreen(bool bEnhancedProfile,
    const JonesUiGameplayValues& values, JonesUiGameplayLayout& layout)
{
    return BuildGameplayScreen(bEnhancedProfile, values, layout);
}

void JonesUiGameplay_ReadValues(const babylon::ui::Ui& ui, babylon::ui::ScreenId screen,
    const JonesUiGameplayLayout& layout, JonesUiGameplayValues& values)
{
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.showText,
        values.bShowText));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.showHints,
        values.bShowHints));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.rotateMap,
        values.bRotateMap));
    static_cast<void>(JonesUiGameplay_ReadChoice(ui, screen, layout.difficulty,
        values.difficulty));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.defaultRun,
        values.bDefaultRun));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.reticle,
        values.bReticle));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.blood,
        values.bBlood));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.interactionPrompts,
        values.bInteractionPrompts));
    static_cast<void>(JonesUiGameplay_ReadChoice(ui, screen, layout.dpadDisplay,
        values.dpadDisplay));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.weaponWheel,
        values.bWeaponWheel));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.weaponWheelSlowMotion,
        values.bWeaponWheelSlowMotion));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.newInventory,
        values.bNewInventory));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.quickWhip,
        values.bQuickWhip));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.easierMoves,
        values.bEasierMoves));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.autoGrabLadders,
        values.bAutoGrabLadders));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.keepPushing,
        values.bKeepPushing));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.fasterMoves,
        values.bFasterMoves));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.fireFlash,
        values.bFireFlash));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.externalMaterials,
        values.bExternalMaterials));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.externalKeyframes,
        values.bExternalKeyframes));
    static_cast<void>(JonesUiGameplay_ReadToggle(ui, screen, layout.fixedTick,
        values.bFixedTick));
    static_cast<void>(JonesUiGameplay_ReadChoice(ui, screen, layout.menuLanguage,
        values.menuLanguage));
}

int JonesUiGameplay_Apply(const JonesUiGameplayValues& values, bool bEnhancedProfile)
{
    const int maxDifficulty = (int)jonesInventory_GetMaxDifficultyLevel();

    // The original OK handler, in its order: show text, map rotation, hints, difficulty and the
    // Default To Run control option.
    sithVoice_ShowText(values.bShowText ? 1 : 0);
    JonesUiGameplay_SetConfigBool(SITHVOICE_CFG_GAMEPLAY_SHOWTEXT,
        sithVoice_GetShowText() != 0);

    sithOverlayMap_EnableMapRotation(values.bRotateMap ? 1 : 0);
    JonesUiGameplay_SetConfigBool(SITHOVERLAYMAP_CFG_GAMEPLAY_MAPROTATION,
        sithOverlayMap_GetMapRotation() != 0);

    sithOverlayMap_SetShowHints(values.bShowHints ? 1 : 0);
    JonesUiGameplay_SetConfigBool(SITHOVERLAYMAP_CFG_GAMEPLAY_SHOWHINTS,
        sithOverlayMap_GetShowHints() != 0);

    const int difficulty = std::clamp((int)std::min(values.difficulty,
        (std::size_t)maxDifficulty), 0, maxDifficulty);
    sithSetGameDifficulty(difficulty);
    JonesUiGameplay_SetConfigInt(SITH_CFG_GAMEPLAY_DIFFICULTY, sithGetGameDifficulty());

    // Added: only a changed row writes the setting of the style the row was loaded for. A style
    // switched since then keeps its own key untouched.
    const SithControlDefaultRunSetting currentDefaultRun =
        sithControl_GetDefaultRunSetting(bEnhancedProfile);
    const char* pRowKey = values.pDefaultRunKey ? values.pDefaultRunKey : currentDefaultRun.pKey;
    if ( values.bDefaultRun != values.bDefaultRunLoaded )
    {
        JonesUiGameplay_SetConfigBool(pRowKey, values.bDefaultRun);
    }

    const bool bRowBelongsToCurrentStyle = std::strcmp(pRowKey, currentDefaultRun.pKey) == 0;
    const bool bRun = bRowBelongsToCurrentStyle
        ? values.bDefaultRun
        : sithControl_GetDefaultRun(bEnhancedProfile);
    if ( bRun )
    {
        sithControl_g_controlOptions |= kJonesGameplayRunOption;
    }
    else
    {
        sithControl_g_controlOptions &= ~kJonesGameplayRunOption;
    }

    // Each of these writes its own key when it changes, as the original calls did.
    JonesReticle_Enable(values.bReticle);
    sithWeapon_EnableBloodSplatter(values.bBlood);

    // Added: the enhancement keys. Their modules read them when they open, so a change applies
    // then. Retail wrote them off above, so this also turns them off in the file.
    JonesHud_EnableInteractionPrompts(values.bInteractionPrompts ? 1 : 0);
    JonesHudDpad_SetMode(bEnhancedProfile
        ? (JonesHudDpadMode)std::min(values.dpadDisplay,
            (std::size_t)JONESHUD_DPADMODE_ALWAYS)
        : JONESHUD_DPADMODE_OFF);
    JonesWeaponWheelGame_SetEnabled(bEnhancedProfile && values.bWeaponWheel);
    JonesWeaponWheelGame_SetSlowMotionEnabled(bEnhancedProfile
        && values.bWeaponWheelSlowMotion);
    JonesNewInventory_SetEnabled(bEnhancedProfile && values.bNewInventory);
    sithWeapon_SetQuickWhipEnabled(values.bQuickWhip ? 1 : 0);
    JonesUiGameplay_SetConfigBool(SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP, values.bQuickWhip);
    sithMoveAssist_SetEnabled(bEnhancedProfile && values.bEasierMoves ? 1 : 0);
    sithLadderGrab_SetEnabled(bEnhancedProfile && values.bAutoGrabLadders ? 1 : 0);
    sithPushChain_SetEnabled(bEnhancedProfile && values.bKeepPushing ? 1 : 0);
    sithFasterMoves_SetEnabled(bEnhancedProfile && values.bFasterMoves ? 1 : 0);
    JonesUiGameplay_SetConfigBool(SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED,
        values.bFireFlash);
    JonesUiGameplay_SetConfigBool(SITHMATERIAL_CFG_CNDWORLDMATERIALS_LOADEXTERNAL,
        values.bExternalMaterials);
    JonesUiGameplay_SetConfigBool(SITHPUPPET_CFG_CNDWORLDKEYFRAMES_LOADEXTERNAL,
        values.bExternalKeyframes);

    // Added: M9.23/ADR-0039. JonesFixedTick_Configure reads the key at startup, so the new state
    // takes effect on the next restart, not on the next level load.
    JonesUiGameplay_SetConfigInt(JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK,
        values.bFixedTick ? kJonesGameplayFixedTickRate : 0);

    // The Menu language row writes ui.language and the menu text settles on it right away, so
    // the next screen the menus build shows the chosen language.
    const std::size_t menuLanguage = std::min(values.menuLanguage,
        STD_ARRAYLEN(kJonesGameplayMenuLanguageKeys) - 1);
    if ( stdConfig_HasStarted() )
    {
        static_cast<void>(stdConfig_SetString(JONESCONFIG_CFG_UI_LANGUAGE,
            kJonesGameplayMenuLanguageKeys[menuLanguage]));
    }
    JonesUiText_ApplyConfig();

    return kJonesDialogOk;
}

int JonesUiGameplay_RunGameplayScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
    bool bEnhancedProfile)
{
    JonesUiGameplayValues values = JonesUiGameplay_LoadValues(bEnhancedProfile);

    JonesUiGameplayLayout layout;
    const babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(bEnhancedProfile, values,
        layout);

    bool bApply = false;
    const JonesUiModalEventHandler handler = [&](babylon::ui::Ui& uiRef,
        babylon::ui::ScreenId screenId, const babylon::ui::UiEvent& event) -> bool
    {
        // Added: the New inventory row follows the Weapon wheel row at once, so turning the
        // wheel off greys it out while the screen stays open.
        if ( const babylon::ui::ValueChanged* pChanged =
                std::get_if<babylon::ui::ValueChanged>(&event) )
        {
            if ( pChanged->screen == screenId && pChanged->widget == layout.weaponWheel
                && std::holds_alternative<bool>(pChanged->value) )
            {
                const bool bWheelOn = std::get<bool>(pChanged->value);
                bool bNewInventory = values.bNewInventory;
                static_cast<void>(JonesUiGameplay_ReadToggle(uiRef, screenId,
                    layout.newInventory, bNewInventory));
                babylon::ui::Toggle updated{
                    JonesUiGameplay_RowLabel(kJonesGameplayNewInventoryText), std::string(),
                    bEnhancedProfile && bWheelOn && J3D_QOL_VALUE(true, false), bNewInventory };
                static_cast<void>(uiRef.setWidget(screenId, layout.newInventory,
                    std::move(updated)));
                return true;
            }
        }

        const babylon::ui::ActionPressed* pAction =
            std::get_if<babylon::ui::ActionPressed>(&event);
        if ( !pAction || pAction->screen != screenId || pAction->action != kJonesGameplayActionOk )
        {
            return false;
        }

        // Read the unbound widget values while the screen is still open; accepting the OK button
        // pops it right after this handler returns.
        JonesUiGameplay_ReadValues(uiRef, screenId, layout, values);
        bApply = true;
        return false;
    };

    const int result = JonesUiModal_RunHandled(ui, pPainter, screen,
        [](babylon::ui::ResultCode code) { return (int)code; }, handler);
    if ( result != kJonesDialogOk || !bApply )
    {
        return result;
    }

    return JonesUiGameplay_Apply(values, bEnhancedProfile);
}

extern "C" int J3DAPI jonesConfig_ShowGamePlayOptions(tSysWindow hWnd)
{
    (void)hWnd;

    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( !pContext || !pContext->pWindow )
    {
        // Headless: the Null stub answers cancel without blocking.
        return kJonesDialogCancel;
    }

    // Added: the profile the build fixed, as the cvar the state trace reports.
    std::string profile = J3D_QOL_VALUE("enhanced", "retail");
    if ( const std::optional<std::string> value = pContext->pCvars->getString("game.profile") )
    {
        profile = *value;
    }
    const bool bEnhancedProfile = profile != "retail";

    JonesUiContext* pUiContext = JonesUiContext_Acquire();
    if ( !pUiContext )
    {
        return kJonesDialogCancel;
    }

    const int result = JonesUiGameplay_RunGameplayScreen(*pUiContext->pUi,
        &pUiContext->painter, bEnhancedProfile);
    JonesUiContext_Release(pUiContext);
    return result;
}

#ifdef J3D_TEST
void JonesUiGameplay_AppendScreensForTest(std::vector<babylon::ui::Screen>& screens)
{
    const JonesUiGameplayValues values;
    JonesUiGameplayLayout layout;
    screens.push_back(JonesUiGameplay_BuildScreen(true, values, layout));
}
#endif
