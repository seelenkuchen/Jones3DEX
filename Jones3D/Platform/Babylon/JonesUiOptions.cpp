// Added: the Babylon column's one tabbed Options screen (ADR-0028); see JonesUiOptions.h.
//
// The screen is split into four tabs. Each tab reuses the standalone screen's builder, reader and
// apply function, so a setting keeps its cvars, config keys and save behavior. A tab switch reads
// the leaving tab's row values into its model and closes that screen with a private result; the
// outer loop builds the next tab from the retained model. Q/E, LB/RB and a click on the tab strip
// all report TabChanged from babylon::ui.
#include <Jones3D/Platform/Babylon/JonesUiOptions.h>
#include <Jones3D/Platform/Babylon/JonesUiOptionsBackground.h>
#include <Jones3D/Platform/Babylon/JonesUiOptionsHelp.h>

#include <Jones3D/Display/JonesDisplay.h>
#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Platform/Babylon/JonesBabylon.h>
#include <Jones3D/Platform/Babylon/JonesUiBrightnessCalibration.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiControls.h>
#include <Jones3D/Platform/Babylon/JonesUiDisplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiGameplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiNavigation.h>
#include <Jones3D/Platform/Babylon/JonesUiSkin.h>
#include <Jones3D/Platform/Babylon/JonesUiSoundSettings.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sound/Sound.h>

#include <std/Babylon/stdBabylon.h>
#include <std/General/stdConfig.h>

#include <babylon/ui/Screen.h>
#include <babylon/ui/Skin.h>
#include <babylon/ui/Types.h>
#include <babylon/ui/Ui.h>
#include <babylon/ui/UiEvent.h>
#include <babylon/ui/Widget.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace
{
    constexpr int kJonesOptionsOk     = 1;
    constexpr int kJonesOptionsCancel = 2;
    constexpr babylon::ui::ActionId kJonesOptionsRunSetup = 3;

    // A tab switch closes the current tab's screen with one of these results; the outer loop
    // builds that tab next. They stay clear of the dialog results 1 and 2.
    constexpr babylon::ui::ResultCode kJonesOptionsTabResultBase = 100;
    constexpr std::size_t kJonesOptionsNumTabs = 5;

    constexpr std::size_t kJonesOptionsGameplayTab = 0;
    constexpr std::size_t kJonesOptionsControlsTab = 1;
    constexpr std::size_t kJonesOptionsDisplayTab  = 2;
    constexpr std::size_t kJonesOptionsSoundTab    = 3;
    constexpr std::size_t kJonesOptionsGameDataTab = 4;

    // Added: the tab titles and the screen title. The original game has no key for plain tab
    // names, so the English text is used until one exists.
    constexpr const char* kJonesOptionsTitleText =
        "Options"; // TODO: [COMPAT] JONES_STR_SETTINGS is a format string
    constexpr const char* kJonesOptionsGameplayText = "Gameplay"; // TODO: [COMPAT]
    constexpr const char* kJonesOptionsControlsText = "Controls"; // TODO: [COMPAT]
    constexpr const char* kJonesOptionsDisplayText  = "Display";  // TODO: [COMPAT]
    constexpr const char* kJonesOptionsSoundText    = "Sound";    // TODO: [COMPAT]
    constexpr const char* kJonesOptionsGameDataText = "Game data"; // TODO: [COMPAT]

    const char* const kJonesOptionsTabNames[kJonesOptionsNumTabs] = {
        kJonesOptionsGameplayText,
        kJonesOptionsControlsText,
        kJonesOptionsDisplayText,
        kJonesOptionsSoundText,
        kJonesOptionsGameDataText,
    };

    void SetTabs(babylon::ui::Screen& screen, std::size_t active)
    {
        screen.title = JonesUiText_Get(kJonesOptionsTitleText);

        std::vector<std::string> tabs;
        tabs.reserve(kJonesOptionsNumTabs);
        for ( const char* pTabName : kJonesOptionsTabNames )
        {
            tabs.push_back(JonesUiText_Get(pTabName));
        }
        screen.tabs.assign(tabs.begin(), tabs.end());
        screen.activeTab = std::min(active, kJonesOptionsNumTabs - 1);
    }

    // Added: the row that accepts the whole Options screen. It stays for mouse users, who cannot
    // click the prompt bar's Back.
    constexpr const char* kJonesOptionsApplyText = "Apply"; // TODO: [COMPAT]

    // Altered: leaving a tab keeps its changes, as Back does in a modern game (ADR-0028). The
    // standalone builder's accept row becomes Apply and its Cancel row goes; Back closes the tab
    // with the OK result, so the caller applies the same way it does for the button.
    void KeepChangesOnBack(babylon::ui::Screen& screen, std::size_t ok, std::size_t back)
    {
        if ( ok < screen.widgets.size() )
        {
            if ( babylon::ui::Button* pButton =
                    std::get_if<babylon::ui::Button>(&screen.widgets[ok]) )
            {
                pButton->text = JonesUiText_Get(kJonesOptionsApplyText);
            }
        }

        if ( back < screen.widgets.size() )
        {
            screen.widgets.erase(screen.widgets.begin() + (std::ptrdiff_t)back);
        }

        screen.backResult = kJonesOptionsOk;
    }

    int Identity(babylon::ui::ResultCode code)
    {
        return (int)code;
    }

    // The width the tabbed screen gives a row's text, matching Ui's Top-panel layout: the help
    // column and the focus marker are removed, not only the canvas margin and panel padding.
    float OptionsTextWidth(const babylon::ui::Ui& ui, const babylon::ui::Painter* pPainter)
    {
        const babylon::ui::Skin& skin = ui.skin();
        const float canvasWidth = ui.canvasSize().width;
        const float available = std::max(0.0f, canvasWidth - 2.0f * skin.canvasMargin);
        const float panelWidth = skin.fixedPanelWidth > 0.0f
            ? std::min(canvasWidth * skin.fixedPanelWidth, available) : available;
        const float innerWidth = std::max(0.0f, panelWidth - 2.0f * skin.panelPadding);

        float rowsWidth = innerWidth;
        const float helpRatio = std::min(skin.helpColumnWidth, 0.9f);
        if ( helpRatio > 0.0f )
        {
            const float helpWidth = std::max(0.0f, innerWidth * helpRatio - 4.0f);
            rowsWidth = std::max(0.0f, innerWidth - helpWidth - 8.0f);
        }

        float markerInset = 0.0f;
        if ( pPainter && !skin.focusMarker.empty() )
        {
            markerInset = pPainter->measureText(skin.textFont, skin.focusMarker).width
                + skin.markerSpacing;
        }

        const float width = rowsWidth - markerInset;
        return width > 1.0f ? width : 1.0f;
    }

    std::size_t Utf8CodePointLength(unsigned char lead)
    {
        if ( (lead >> 5) == 0x6 )
        {
            return 2;
        }
        if ( (lead >> 4) == 0xE )
        {
            return 3;
        }
        if ( (lead >> 3) == 0x1E )
        {
            return 4;
        }
        return 1;
    }

    // Elides the middle of a long path, keeping its start and its last component. The pieces are
    // measured so the result fits maxWidth; without a painter or a width the text is unchanged.
    std::string ElideMiddle(babylon::ui::Painter* pPainter, babylon::ui::FontId font,
        const std::string& text, float maxWidth)
    {
        if ( !pPainter || text.empty() || maxWidth <= 0.0f
            || pPainter->measureText(font, text).width <= maxWidth )
        {
            return text;
        }

        const std::string ellipsis = "...";
        const float ellipsisWidth = pPainter->measureText(font, ellipsis).width;
        const std::size_t separator = text.find_last_of("/\\");
        const std::string suffix = separator == std::string::npos
            ? text : text.substr(separator + 1);

        if ( !suffix.empty()
            && pPainter->measureText(font, ellipsis + suffix).width <= maxWidth )
        {
            const float prefixBudget = maxWidth - ellipsisWidth
                - pPainter->measureText(font, suffix).width;
            std::string prefix;
            std::size_t cur = 0;
            while ( cur < text.size()
                && (separator == std::string::npos || cur < separator) )
            {
                const std::size_t length = Utf8CodePointLength(
                    static_cast<unsigned char>(text[cur]));
                const std::size_t next = std::min(text.size(), cur + length);
                const std::string candidate = text.substr(0, next);
                if ( pPainter->measureText(font, candidate).width > prefixBudget )
                {
                    break;
                }

                prefix = candidate;
                cur = next;
            }

            return prefix + ellipsis + suffix;
        }

        std::vector<std::size_t> starts;
        for ( std::size_t cur = 0; cur < text.size(); )
        {
            starts.push_back(cur);
            cur += Utf8CodePointLength(static_cast<unsigned char>(text[cur]));
        }

        for ( std::size_t index = 1; index <= starts.size(); ++index )
        {
            const std::string candidate = ellipsis + text.substr(starts[index - 1]);
            if ( pPainter->measureText(font, candidate).width <= maxWidth )
            {
                return candidate;
            }
        }

        return ellipsis;
    }

    babylon::ui::Screen BuildGameplayTab(bool bEnhancedProfile,
        const JonesUiGameplayValues& values, JonesUiGameplayLayout& layout)
    {
        babylon::ui::Screen screen = JonesUiGameplay_BuildScreen(bEnhancedProfile, values,
            layout);
        SetTabs(screen, kJonesOptionsGameplayTab);
        KeepChangesOnBack(screen, layout.ok, layout.back);
        layout.back = babylon::ui::kNoWidget;

        JonesUiOptionsHelp_Gameplay(screen, layout);
        return screen;
    }

    babylon::ui::Screen BuildControlsTab(const JonesUiControlsModel& model,
        JonesUiControlsLayout& layout, bool bEnhancedProfile)
    {
        babylon::ui::Screen screen = JonesUiControls_BuildOptionsTabScreen(model, layout);
        layout.ok = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get(kJonesOptionsApplyText), kJonesOptionsOk, true });
        layout.back = babylon::ui::kNoWidget;

        screen.backResult = kJonesOptionsOk;
        SetTabs(screen, kJonesOptionsControlsTab);

        // Added: the per-device styles are Enhanced options. The row stays visible in Retail but
        // cannot be changed, like the Profile and enhancement rows.
        if ( !bEnhancedProfile )
        {
            if ( layout.keyboardStyle < screen.widgets.size() )
            {
                if ( babylon::ui::Choice* pChoice =
                        std::get_if<babylon::ui::Choice>(&screen.widgets[layout.keyboardStyle]) )
                {
                    pChoice->enabled = false;
                }
            }
            if ( layout.gamepadStyle < screen.widgets.size() )
            {
                if ( babylon::ui::Choice* pChoice =
                        std::get_if<babylon::ui::Choice>(&screen.widgets[layout.gamepadStyle]) )
                {
                    pChoice->enabled = false;
                }
            }
        }

        JonesUiOptionsHelp_Controls(screen, layout);
        return screen;
    }

    babylon::ui::Screen BuildDisplayTab(const JonesUiDisplayModel& model,
        const JonesUiDisplayValues& values, JonesUiDisplayLayout& layout)
    {
        // ADR-0048: the Display tab has no Performance row; the game always runs at level 4.
        babylon::ui::Screen screen = JonesUiDisplay_BuildScreen(model, values, layout);
        SetTabs(screen, kJonesOptionsDisplayTab);
        KeepChangesOnBack(screen, layout.ok, layout.back);
        layout.back = babylon::ui::kNoWidget;

        JonesUiOptionsHelp_Display(screen, layout);
        return screen;
    }

    babylon::ui::Screen BuildSoundTab(const JonesUiSoundModel& model,
        const JonesUiSoundValues& values, JonesUiSoundLayout& layout)
    {
        babylon::ui::Screen screen = JonesUiSound_BuildScreen(model, values, layout);
        SetTabs(screen, kJonesOptionsSoundTab);
        KeepChangesOnBack(screen, layout.ok, layout.back);
        layout.back = babylon::ui::kNoWidget;

        JonesUiOptionsHelp_Sound(screen, layout);
        return screen;
    }

    babylon::ui::Screen BuildGameDataTab(const JonesUiOptionsData& data,
        babylon::ui::Painter* pPainter, babylon::ui::FontId font, float rowTextWidth)
    {
        babylon::ui::Screen screen;

        const char* pRelease = data.pRelease && data.pRelease[0]
            ? data.pRelease : JonesUiText_Get("Unknown");
        const char* pFolder = data.pInstallPath && data.pInstallPath[0]
            ? data.pInstallPath : JonesUiText_Get("Unknown");

        // The column-written row names go through the menu text table; the release and the
        // install path stay as the data reports them (they are names, not menu words).
        const char* pReleaseName = JonesUiText_Get("Release");
        const char* pFolderName  = JonesUiText_Get("Folder");

        // A Label draws its value right-aligned in the same row as the label, so the path may only
        // use the space left after "Folder" and the column gap.
        float folderWidth = rowTextWidth;
        if ( pPainter )
        {
            const float labelWidth = pPainter->measureText(font, pFolderName).width;
            folderWidth = std::max(1.0f, rowTextWidth - labelWidth - 8.0f);
        }

        screen.widgets.emplace_back(babylon::ui::Label{ pReleaseName, pRelease });
        screen.widgets.emplace_back(babylon::ui::Label{ pFolderName,
            ElideMiddle(pPainter, font, pFolder, folderWidth) });

        const std::size_t runSetup = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get("Run setup again..."), kJonesOptionsRunSetup,
            !data.bLevelRunning });

        const std::size_t ok = screen.widgets.size();
        screen.widgets.emplace_back(babylon::ui::Button{ JonesUiText_Get(kJonesOptionsApplyText),
            kJonesOptionsOk, true });

        screen.backResult = kJonesOptionsOk;
        SetTabs(screen, kJonesOptionsGameDataTab);

        JonesUiOptionsHelp_GameData(screen, runSetup, ok, data.bLevelRunning);
        return screen;
    }

    bool ConfirmRunSetup(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
        const JonesUiModalBackground& background)
    {
        babylon::ui::Screen screen;
        screen.title = JonesUiText_Get("Run setup again?");
        screen.widgets.emplace_back(babylon::ui::Label{
            JonesUiText_Get("Jones3D EX closes the game and opens the setup."), std::string() });
        screen.widgets.emplace_back(babylon::ui::Label{
            JonesUiText_Get("Your settings and saves are kept."), std::string() });
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get("Open setup"), 1, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get("Cancel"), 2, true });
        screen.backResult = 2;
        screen.initialFocus = 0;
        return JonesUiModal_Run(ui, pPainter, screen, Identity, background) == 1;
    }
}

int JonesUiOptions_RunOptionsScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
    const JonesUiOptionsData& data, const JonesUiModalBackground& background)
{
    JonesUiGameplayValues gameplayValues = JonesUiGameplay_LoadValues(data.bEnhancedProfile);
    JonesUiGameplayLayout gameplayLayout;

    // Without a loaded scheme list the other tabs still work; the Controls tab shows its empty
    // list and a scheme is not applied.
    JonesControlsConfig controlsFallback{};
    controlsFallback.selectedShemeIdx = -1;
    JonesControlsConfig* pControls = data.pControlsConfig ? data.pControlsConfig
        : &controlsFallback;
    JonesUiControlsModel controlsModel;
    if ( !JonesUiControls_InitModel(controlsModel, *pControls) )
    {
        return kJonesOptionsCancel;
    }
    JonesUiControlsLayout controlsLayout;

    // The standalone references keep their own fallbacks when a tab's data is missing, so the
    // runner also works from a unit test without a display or sound driver.
    JonesDisplaySettings displayFallback{};
    JonesDisplaySettings* pDisplay = data.pDisplaySettings ? data.pDisplaySettings
        : &displayFallback;
    JonesUiDisplayValues displayValues;
    const JonesUiDisplayModel displayModel = JonesUiDisplay_LoadModel(data.pDisplayEnv,
        pDisplay, displayValues);
    JonesUiDisplayLayout displayLayout;

    // Added: keep what the Display tab loaded, so OK can tell whether it changed anything.
    const JonesUiDisplayValues initialDisplayValues   = displayValues;
    const JonesDisplaySettings initialDisplaySettings = *pDisplay;

    JonesSoundSettings soundFallback{};
    JonesSoundSettings* pSound = data.pSoundSettings;
    if ( !pSound )
    {
        soundFallback.maxSoundVolume = Sound_GetMaxVolume();
        soundFallback.b3DHWSupport   = Sound_Get3DHWState();
        soundFallback.bReverseSound  = stdConfig_GetBool(JONESCONFIG_CFG_SOUND_REVERSE, false)
            ? 1 : 0;
        pSound = &soundFallback;
    }
    JonesUiSoundValues soundValues;
    const JonesUiSoundModel soundModel = JonesUiSound_LoadModel(pSound, soundValues);
    JonesUiSoundLayout soundLayout;

    std::size_t active = kJonesOptionsGameplayTab;
    int result = kJonesOptionsCancel;

    // Added: start Options on the game's map for the style its Controls model shows.
    static_cast<void>(JonesUiNavigation_ApplyStyle(ui,
        data.bEnhancedProfile && controlsModel.bKeyboardModern));

    // Reads the active tab's row values while its screen is open. Called on every value change
    // and before a tab or the whole screen closes, so Back applies the same values OK does.
    const auto readActiveTab = [&](babylon::ui::Ui& uiRef, babylon::ui::ScreenId screenId)
    {
        switch ( active )
        {
            case kJonesOptionsGameplayTab:
                JonesUiGameplay_ReadValues(uiRef, screenId, gameplayLayout, gameplayValues);
                break;

            case kJonesOptionsControlsTab:
                JonesUiControls_ReadValues(uiRef, screenId, controlsLayout, controlsModel);
                break;

            case kJonesOptionsDisplayTab:
                JonesUiDisplay_ReadValues(uiRef, screenId, displayLayout, displayValues);
                break;

            case kJonesOptionsSoundTab:
                JonesUiSound_ReadValues(uiRef, screenId, soundLayout, soundValues);
                break;

            default:
                break;
        }
    };

    const JonesUiModalEventHandler handler = [&](babylon::ui::Ui& uiRef,
        babylon::ui::ScreenId screenId, const babylon::ui::UiEvent& event) -> bool
    {
        // Added: keep the menu navigation in step with the Controls model while Options stays
        // open; JonesUiControls_Apply writes the real style only when the screen is accepted.
        const auto applyNavigation = [&]()
        {
            static_cast<void>(JonesUiNavigation_ApplyStyle(uiRef,
                data.bEnhancedProfile && controlsModel.bKeyboardModern));
        };

        // Added: keep the active tab's model current, so Back (which closes the screen without an
        // action event) still applies the values the player just changed.
        if ( const babylon::ui::ValueChanged* pChanged =
                std::get_if<babylon::ui::ValueChanged>(&event) )
        {
            if ( pChanged->screen == screenId )
            {
                readActiveTab(uiRef, screenId);
                if ( active == kJonesOptionsControlsTab )
                {
                    applyNavigation();
                }
            }
            return false;
        }

        const babylon::ui::TabChanged* pTab = std::get_if<babylon::ui::TabChanged>(&event);
        if ( pTab && pTab->screen == screenId )
        {
            // Keep the leaving tab's row values in its model; they are rebuilt when the player
            // returns, and applied only when the whole Options screen is accepted.
            readActiveTab(uiRef, screenId);
            if ( active == kJonesOptionsControlsTab )
            {
                applyNavigation();
            }

            const std::size_t next = std::min(pTab->tab, kJonesOptionsNumTabs - 1);
            static_cast<void>(uiRef.pop(
                (babylon::ui::ResultCode)(kJonesOptionsTabResultBase + next)));
            return true;
        }

        if ( const babylon::ui::ActionPressed* pAction =
                std::get_if<babylon::ui::ActionPressed>(&event) )
        {
            if ( pAction->screen != screenId )
            {
                return false;
            }

            if ( pAction->action == kJonesOptionsRunSetup )
            {
                if ( !data.bLevelRunning && ConfirmRunSetup(uiRef, pPainter, background) )
                {
                    JonesBabylon_RequestSetup();
                }
                return true;
            }

            // Added: the Display tab's "Brightness..." entry opens the calibration on top of
            // Options. It writes its own key, so the tab's apply path does not touch it.
            if ( active == kJonesOptionsDisplayTab
                && pAction->action == kJonesDisplayActionBrightness )
            {
                static_cast<void>(JonesUiBrightness_Run(uiRef, pPainter));
                return true;
            }

            // Added: the Controls tab's own rows (New, Delete, Controller, Keyboard & Mouse,
            // Reset) open their nested screens through the shared handler. Without this the modal
            // loop treats the action id as the screen's close result and Options closes at once.
            if ( active == kJonesOptionsControlsTab
                && JonesUiControls_HandleAction(uiRef, screenId, pAction->action, pPainter,
                    controlsModel, controlsLayout) )
            {
                applyNavigation();
                return true;
            }

            if ( pAction->action != kJonesOptionsOk )
            {
                return false;
            }

            // Read the accepting tab before the modal loop pops it. The other tabs were read
            // when the player left them.
            readActiveTab(uiRef, screenId);
            if ( active == kJonesOptionsControlsTab )
            {
                applyNavigation();
            }

            // The default action handling pops the screen with the action id (1).
            return false;
        }

        return false;
    };

    for ( ;; )
    {
        babylon::ui::Screen screen;
        switch ( active )
        {
            case kJonesOptionsGameplayTab:
                screen = BuildGameplayTab(data.bEnhancedProfile, gameplayValues,
                    gameplayLayout);
                break;

            case kJonesOptionsControlsTab:
                screen = BuildControlsTab(controlsModel, controlsLayout, data.bEnhancedProfile);
                break;

            case kJonesOptionsDisplayTab:
                screen = BuildDisplayTab(displayModel, displayValues, displayLayout);
                break;

            case kJonesOptionsSoundTab:
                screen = BuildSoundTab(soundModel, soundValues, soundLayout);
                break;

            default:
                screen = BuildGameDataTab(data, pPainter,
                    pPainter ? ui.skin().textFont : 0, OptionsTextWidth(ui, pPainter));
                break;
        }

        result = JonesUiModal_RunHandled(ui, pPainter, screen, Identity, handler, background);
        if ( result >= (int)kJonesOptionsTabResultBase
            && result < (int)(kJonesOptionsTabResultBase + kJonesOptionsNumTabs) )
        {
            active = (std::size_t)(result - (int)kJonesOptionsTabResultBase);
            continue;
        }
        break;
    }

    if ( result != kJonesOptionsOk )
    {
        JonesUiControls_FreeModel(controlsModel);
        // Added: restore the game's map; a cancelled Options applies no style change.
        if ( data.bEnhancedProfile )
        {
            static_cast<void>(JonesUiNavigation_Apply(ui));
        }
        else
        {
            static_cast<void>(JonesUiNavigation_ApplyStyle(ui, false));
        }
        return kJonesOptionsCancel;
    }

    JonesUiGameplay_Apply(gameplayValues, data.bEnhancedProfile);
    if ( !data.bEnhancedProfile )
    {
        // Added: the per-device styles are Enhanced options; Retail keeps both Classic.
        controlsModel.bKeyboardModern = false;
        controlsModel.bGamepadModern  = false;
    }
    if ( data.pControlsConfig )
    {
        static_cast<void>(JonesUiControls_Apply(controlsModel, *data.pControlsConfig));
    }
    bool bDisplayChanged = false;
    if ( data.pDisplaySettings )
    {
        static_cast<void>(JonesUiDisplay_Apply(displayModel, displayValues));
        // Added: only a changed Display tab (or settings it wrote) needs the render device to
        // restart; the brightness calibration writes its own key and is not counted here.
        bDisplayChanged = displayValues != initialDisplayValues
            || !JonesUiDisplay_SettingsEqual(*data.pDisplaySettings, initialDisplaySettings);
    }
    if ( data.pbDisplayChanged )
    {
        *data.pbDisplayChanged = bDisplayChanged;
    }
    if ( data.pSoundSettings )
    {
        static_cast<void>(JonesUiSound_Apply(soundModel, soundValues));
    }

    JonesUiControls_FreeModel(controlsModel);
    // Added: sync the menu navigation with the applied keyboard style.
    if ( data.bEnhancedProfile )
    {
        static_cast<void>(JonesUiNavigation_Apply(ui));
    }
    else
    {
        static_cast<void>(JonesUiNavigation_ApplyStyle(ui, false));
    }
    return kJonesOptionsOk;
}

#ifdef J3D_TEST
babylon::ui::Screen JonesUiOptions_BuildTabScreenForTest(std::size_t tab,
    const JonesUiOptionsData& data, JonesUiControlsLayout* pControlsLayout)
{
    switch ( tab )
    {
        case kJonesOptionsGameplayTab:
        {
            const JonesUiGameplayValues values = JonesUiGameplay_LoadValues(
                data.bEnhancedProfile);
            JonesUiGameplayLayout layout;
            return BuildGameplayTab(data.bEnhancedProfile, values, layout);
        }

        case kJonesOptionsControlsTab:
        {
            JonesUiControlsModel model;
            if ( data.pControlsConfig )
            {
                static_cast<void>(JonesUiControls_InitModel(model, *data.pControlsConfig));
            }
            JonesUiControlsLayout local;
            JonesUiControlsLayout& layout = pControlsLayout ? *pControlsLayout : local;
            babylon::ui::Screen screen = BuildControlsTab(model, layout, data.bEnhancedProfile);
            JonesUiControls_FreeModel(model);
            return screen;
        }

        case kJonesOptionsDisplayTab:
        {
            JonesDisplaySettings fallback{};
            JonesDisplaySettings* pSettings = data.pDisplaySettings ? data.pDisplaySettings
                : &fallback;
            JonesUiDisplayValues values;
            const JonesUiDisplayModel model = JonesUiDisplay_LoadModel(data.pDisplayEnv,
                pSettings, values);
            JonesUiDisplayLayout layout;
            return BuildDisplayTab(model, values, layout);
        }

        case kJonesOptionsSoundTab:
        {
            JonesSoundSettings fallback{};
            fallback.maxSoundVolume = 1.0f;
            JonesSoundSettings* pData = data.pSoundSettings ? data.pSoundSettings : &fallback;
            JonesUiSoundValues values;
            const JonesUiSoundModel model = JonesUiSound_LoadModel(pData, values);
            JonesUiSoundLayout layout;
            return BuildSoundTab(model, values, layout);
        }

        default:
            return BuildGameDataTab(data, nullptr, 0, 0.0f);
    }
}
#endif

int JonesUiOptions_Show(const JonesUiModalBackground* pBackground, bool bLevelRunning)
{
    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( !pContext || !pContext->pWindow || !pContext->pFileSystem )
    {
        return kJonesOptionsCancel;
    }

    JonesUiContext* pUiContext = JonesUiContext_Acquire();
    if ( !pUiContext )
    {
        return kJonesOptionsCancel;
    }

    // Cinzel for the tabs and Jost for the rows and help, from the context's one font set.
    babylon::uirender::RenderPainter& painter = pUiContext->painter;
    const babylon::ui::FontId tabFont = pUiContext->titleFont;
    const babylon::ui::FontId rowFont = pUiContext->rowFont;
    const babylon::ui::Skin previousSkin = pUiContext->pUi->skin();
    const babylon::ui::Skin optionsSkin = JonesUiSkin_CreateOptions(tabFont, rowFont,
        rowFont, &painter);
    static_cast<void>(pUiContext->pUi->setSkin(optionsSkin));

    // Gather the settings the tabs edit. The control scheme list is loaded here because the
    // standalone Controls wrapper is no longer on the menu path.
    JonesControlsConfig controlsConfig;
    memset(&controlsConfig, 0, sizeof(controlsConfig));
    controlsConfig.selectedShemeIdx = -1;
    const bool bControlsLoaded = JonesControlSchemes_LoadAllSchemes(&controlsConfig);

    JonesDisplaySettings* pDisplaySettings = JonesMain_GetDisplaySettings();
    JonesSoundSettings soundSettings;
    soundSettings.maxSoundVolume = Sound_GetMaxVolume();
    soundSettings.b3DHWSupport   = Sound_Get3DHWState();
    soundSettings.bReverseSound  = stdConfig_GetBool(JONESCONFIG_CFG_SOUND_REVERSE, false)
        ? 1 : 0;

    // The player's profile is fixed by the build, as the standalone Gameplay screen shows.
    std::string profile = J3D_QOL_VALUE("enhanced", "retail");
    if ( const std::optional<std::string> value = pContext->pCvars->getString("game.profile") )
    {
        profile = *value;
    }

    JonesUiOptionsData data;
    data.bEnhancedProfile = profile != "retail";
    data.pDisplayEnv      = JonesMain_GetDisplayEnvironment();
    data.pDisplaySettings = pDisplaySettings;
    data.pSoundSettings   = &soundSettings;
    data.pControlsConfig  = bControlsLoaded ? &controlsConfig : nullptr;

    // Added: a safe default; RunOptionsScreen lowers it on OK when the Display tab did not change.
    bool bDisplayChanged = true;
    data.pbDisplayChanged = &bDisplayChanged;
    data.pRelease         = JonesMain_GetDataRelease();
    data.pInstallPath     = JonesMain_GetInstallPath();
    data.bLevelRunning    = bLevelRunning;

    // A nested Options screen keeps the session's background; temporarily replace it with the
    // darkened version and put it back for the menu after the loop.
    JonesUiContext* pActive = JonesUiContext_GetActive();
    const bool bSessionStarted = pActive != nullptr && pActive->bModalBackgroundStarted;
    const JonesUiModalBackground savedBackground = bSessionStarted
        ? pActive->modalBackground : JonesUiModalBackground{};

    JonesUiModalBackground dark;
    if ( pBackground )
    {
        dark = JonesUiOptions_DarkenBackground(*pBackground, painter, *pUiContext->pUi);
    }
    else if ( bSessionStarted )
    {
        dark = JonesUiOptions_DarkenBackground(pActive->modalBackground, painter, *pUiContext->pUi);
    }
    if ( bSessionStarted )
    {
        pActive->modalBackground = dark;
    }

    const int result = JonesUiOptions_RunOptionsScreen(*pUiContext->pUi, &painter, data, dark);

    if ( bSessionStarted )
    {
        pActive->modalBackground = savedBackground;
    }

    if ( bControlsLoaded )
    {
        jonesConfig_FreeControlConfigEntry(&controlsConfig);
    }

    if ( result == kJonesOptionsOk )
    {
        // The same post-OK work the standalone wrappers did.
        // Altered: only restart the render device when the Display tab changed something; a
        // restart on every Options visit is wasted work and where the tester's crash happened.
        if ( pDisplaySettings && bDisplayChanged )
        {
            JonesMain_RefreshDisplayDevice();
        }
        Sound_SetMaxVolume(soundSettings.maxSoundVolume);
        Sound_Set3DHWState(soundSettings.b3DHWSupport);
        Sound_SetReverseSound(soundSettings.bReverseSound);
    }

    static_cast<void>(pUiContext->pUi->setSkin(previousSkin));
    JonesUiContext_Release(pUiContext);
    return result;
}
