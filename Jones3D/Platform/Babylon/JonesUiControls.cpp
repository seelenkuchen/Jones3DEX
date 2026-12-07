// Added: the Babylon column's Controls screen; see JonesUiControls.h.
//
// Original behavior, from the dialogs in
// (git show 82b8f607^:Jones3D/Platform/Win32/jonesConfig.c):
// - jonesConfig_ShowControlOptions (line 4787) loads the built-in schemes and every .kfg in
//   the key-sets directory, works on a copy, and returns 1 on OK and 2 on cancel or when the load
//   fails. On OK it writes controls.configFile, binds the selected scheme and applies controls.mouse
//   (line 4803-4829).
// - The main dialog's OK (line 5091) removes the schemes queued for deletion, writes every modified
//   custom scheme past the built-in defaults (the default schemes are never written), stores controls.mouse and
//   binds the active scheme. The gamepad is always on, so a connected pad's bindings are always
//   applied and the joystick axes stay enabled.
// - The New dialog (line 5713-5808) limits the name to 60 characters and rejects an empty name
//   (JONES_STR_NO_SCHEME), the characters /:\"?<>*|+ (JONES_STR_INVALIDFILE) and a duplicate name
//   (JONES_STR_DUP_SCHEME). A new scheme starts as a copy of default scheme 0 and is inserted among
//   the custom schemes in name order (line 5559-5678).
// - The main dialog deletes a custom scheme at once (line 5404-5472); the file is only queued and
//   removed on OK, so Cancel keeps it. A built-in scheme cannot be deleted.
// - The Edit dialog (line 5810-6371) lists the actions, disables Add/Remove/OK for a built-in
//   scheme, refuses OK while a non-weapon action has no binding (JONES_STR_NO_MAPNG), and sets
//   bModified on OK. Its Add path (Assign Key, line 6372-6440) rejects a control already bound to
//   the same action (JONES_STR_SAMEMAP), asks before moving one bound to another action
//   (Reassign Key, line 6806-6954), and refuses a ninth binding (JONES_STR_EXCEED).
//
// The standalone editor's one list holds both keyboard and controller controls, so the original's
// separate key and controller lists and its "key only"/"button only" checks do not apply. The Options
// tab opens the separate Button Layout screens (ADR-0036). The rest of the contract, the files and
// the config keys are unchanged.
#include <Jones3D/Platform/Babylon/JonesUiControls.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Play/JonesControl.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiModal.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdControlDevicesBabylon.h>
#include <std/General/std.h>
#include <std/General/stdUtil.h>
#include <std/General/stdConfig.h>
#include <std/General/stdControl.h>
#include <std/General/stdMemory.h>

#include <babylon/ui/Binding.h>
#include <babylon/ui/Screen.h>
#include <babylon/ui/Types.h>
#include <babylon/ui/Ui.h>
#include <babylon/ui/UiEvent.h>
#include <babylon/ui/Widget.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
    constexpr int kJonesDialogOk     = 1;
    constexpr int kJonesDialogCancel = 2;

    // The main screen's own controls; OK and Cancel keep the dialog result values so the modal loop
    // can close the screen with them unchanged.
    constexpr babylon::ui::ActionId kJonesControlsActionNew    = 10;
    constexpr babylon::ui::ActionId kJonesControlsActionDelete = 11;
    constexpr babylon::ui::ActionId kJonesControlsActionEdit   = 12;
    constexpr babylon::ui::ActionId kJonesControlsActionReset  = 13;
    constexpr babylon::ui::ActionId kJonesControlsActionController = 14;
    constexpr babylon::ui::ActionId kJonesControlsActionKeyboard   = 15;

    constexpr babylon::ui::ActionId kJonesEditActionAccept = 20;
    constexpr babylon::ui::ActionId kJonesAssignActionRemove = 30;

    // Widget indices of the main screen.
    constexpr std::size_t kJonesMainChoice     = 0;
    constexpr std::size_t kJonesMainNew        = 1;
    constexpr std::size_t kJonesMainDelete     = 2;
    constexpr std::size_t kJonesMainMouse      = 3;
    constexpr std::size_t kJonesMainRumble     = 4;
    constexpr std::size_t kJonesMainEdit       = 5;
    constexpr std::size_t kJonesMainReset      = 6;

    // Widget indices of the Edit screen and the assignment screen.
    constexpr std::size_t kJonesEditList = 0;
    constexpr std::size_t kJonesEditOk   = 1;
    constexpr std::size_t kJonesEditBack = 2;

    constexpr std::size_t kJonesAssignCapture = 0;
    constexpr std::size_t kJonesAssignRemove  = 1;
    constexpr std::size_t kJonesAssignBack    = 2;

    // Added: the original dialog captions came from the dialog resources, which hold no JONES_STR
    // key. The English text is used until one exists.
    constexpr const char* kJonesControlsSchemeText     = "Scheme";            // TODO: [COMPAT]
    constexpr const char* kJonesControlsNewText        = "New";               // TODO: [COMPAT]
    constexpr const char* kJonesControlsDeleteText     = "Delete";            // TODO: [COMPAT]
    constexpr const char* kJonesControlsMouseText      = "Mouse camera";      // TODO: [COMPAT]
    constexpr const char* kJonesControlsKeyboardStyleText = "Keyboard & mouse style"; // TODO: [COMPAT]
    constexpr const char* kJonesControlsGamepadStyleText  = "Gamepad style";  // TODO: [COMPAT]
    constexpr const char* kJonesControlsModernText     = "Modern";            // TODO: [COMPAT]
    constexpr const char* kJonesControlsClassicText    = "Classic";           // TODO: [COMPAT]
    constexpr const char* kJonesControlsRumbleText     = "Rumble";            // TODO: [COMPAT]
    constexpr const char* kJonesControlsResetText      = "Reset to defaults"; // TODO: [COMPAT]
    constexpr const char* kJonesControlsResetQuestionText =
        "Restore the default bindings of \"%s\"?"; // TODO: [COMPAT]
    constexpr const char* kJonesControlsNameText       = "Name";              // TODO: [COMPAT]
    constexpr const char* kJonesControlsAddText        = "Add binding";       // TODO: [COMPAT]
    constexpr const char* kJonesControlsRemoveText     = "Remove";            // TODO: [COMPAT]
    constexpr const char* kJonesControlsOkText         = "OK";
    constexpr const char* kJonesControlsFallbackTitle  = "Control Options";   // TODO: [COMPAT]
    constexpr const char* kJonesControlsControllerText = "Controller";        // TODO: [COMPAT]
    constexpr const char* kJonesControlsKeyboardText   = "Keyboard & Mouse";  // TODO: [COMPAT]

    // Added: English fallbacks for the original messages, used only when no game string table is
    // loaded (a unit test or the startup before the strings open).
    constexpr const char* kJonesControlsNoSchemeText =
        "Please enter a name."; // TODO: [COMPAT]
    constexpr const char* kJonesControlsInvalidFileText =
        "The name \"%s\" is not a valid file name."; // TODO: [COMPAT]
    constexpr const char* kJonesControlsDuplicateText =
        "A scheme with that name already exists."; // TODO: [COMPAT]
    constexpr const char* kJonesControlsNoMappingText =
        "The following actions have no keys assigned:"; // TODO: [COMPAT]
    constexpr const char* kJonesControlsExceedText =
        "The action %s already has the maximum number of keys."; // TODO: [COMPAT]
    constexpr const char* kJonesControlsSameMapText =
        "is already assigned to"; // TODO: [COMPAT]
    constexpr const char* kJonesControlsNewMapText =
        "%s is already assigned."; // TODO: [COMPAT]
    constexpr const char* kJonesControlsFromText = "From: %s"; // TODO: [COMPAT]
    constexpr const char* kJonesControlsToText   = "To: %s";   // TODO: [COMPAT]
    constexpr const char* kJonesControlsNoMemText =
        "Not enough memory for the control scheme."; // TODO: [COMPAT]

    int Identity(babylon::ui::ResultCode code)
    {
        return (int)code;
    }

    // Resolves a JONES_STR_ key through the game's string table. When the table has no such key
    // (the repo holds no game assets), the readable English text is used instead, translated
    // through the menu language table like every column-written text.
    std::string ResolveLabel(const char* pKey, const char* pFallback)
    {
        const std::string text = JonesUiContext_ResolveString(pKey);
        return text == pKey ? std::string(JonesUiText_Get(pFallback)) : text;
    }

    // Formats a resolved format string with one string argument. A string without a conversion
    // keeps its text, so an unresolved format does not drop or garble the argument.
    std::string FormatLabel(const std::string& format, const std::string& argument)
    {
        if ( format.find('%') == std::string::npos )
        {
            return format;
        }

        char aText[1024] = { 0 };
        std::snprintf(aText, sizeof(aText), format.c_str(), argument.c_str());
        return std::string(aText);
    }

    void ShowMessage(const std::string& text)
    {
        static_cast<void>(jonesConfig_ShowMessageDialog(NULL, "JONES_STR_CTRL_OPTS", text.c_str(), 145));
    }

    std::string ControlName(std::size_t controlId)
    {
        char aName[JONESCONFIG_CONTROLSTRING_MAXLEN] = { 0 };
        jonesConfig_ControlToString(controlId, aName);
        return std::string(aName);
    }

    std::string ActionName(JonesControlActions action)
    {
        const char* pName = JonesControlSchemes_GetActionName(action);
        // The name comes from the game's string table, which holds Latin-1; the ui reads UTF-8.
        return pName ? JonesUiContext_Latin1ToUtf8(pName) : std::string();
    }

    std::string CapActionName(JonesControlActions action)
    {
        const char* pName = JonesControlSchemes_GetCapActionName(action);
        return pName ? JonesUiContext_Latin1ToUtf8(pName) : std::string();
    }

    // Added: asks before a reset, with the same Yes/No modal the Button Layout screen uses.
    bool AskResetScheme(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter, const char* pName)
    {
        babylon::ui::Screen screen;
        screen.title = JonesUiText_Get(kJonesControlsResetText);
        screen.widgets.emplace_back(babylon::ui::Label{
            FormatLabel(ResolveLabel("JONES_STR_RESET_SCHEME", kJonesControlsResetQuestionText),
                pName ? pName : ""),
            std::string() });
        screen.widgets.emplace_back(babylon::ui::Button{
            ResolveLabel("JONES_STR_YES", "Yes"), kJonesDialogOk, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            ResolveLabel("JONES_STR_NO", "No"), kJonesDialogCancel, true });
        screen.backResult   = kJonesDialogCancel;
        screen.initialFocus = 1;
        return JonesUiModal_Run(ui, pPainter, screen, Identity) == kJonesDialogOk;
    }

    // Added: the default scheme for a new install follows the control style.
    std::size_t DefaultSchemeIndexInternal(void)
    {
        return JonesControlSchemes_GetDefaultSchemeIndex();
    }

    bool FindBinding(const JonesControlsScheme& scheme, std::size_t controlId,
        std::size_t& action, std::size_t& offset)
    {
        for ( std::size_t cur = 0; cur < JONESCONTROL_ACTION_NUMACTIONS; ++cur )
        {
            const std::size_t count = JonesControlSchemes_GetNumBindings(&scheme,
                (JonesControlActions)cur);
            for ( std::size_t index = 0; index < count; ++index )
            {
                std::size_t bound = 0;
                if ( JonesControlSchemes_GetBinding(&scheme, (JonesControlActions)cur, index, &bound)
                    && bound == controlId )
                {
                    action = cur;
                    offset = index;
                    return true;
                }
            }
        }

        return false;
    }

    std::vector<babylon::ui::ListItem> BuildActionItems(const JonesControlsScheme& scheme)
    {
        std::vector<babylon::ui::ListItem> items;
        items.reserve(JONESCONTROL_ACTION_NUMACTIONS);

        for ( std::size_t action = 0; action < JONESCONTROL_ACTION_NUMACTIONS; ++action )
        {
            std::string text = ActionName((JonesControlActions)action);

            const std::size_t count = JonesControlSchemes_GetNumBindings(&scheme,
                (JonesControlActions)action);
            for ( std::size_t index = 0; index < count; ++index )
            {
                std::size_t controlId = 0;
                if ( !JonesControlSchemes_GetBinding(&scheme, (JonesControlActions)action, index,
                        &controlId) )
                {
                    continue;
                }

                text += index == 0 ? "  " : ", ";
                text += ControlName(controlId);
            }

            items.push_back(babylon::ui::ListItem{ text, 0, (std::int64_t)action + 1 });
        }

        return items;
    }

    std::vector<babylon::ui::ListItem> BuildBindingItems(const JonesControlsScheme& scheme,
        JonesControlActions action)
    {
        std::vector<babylon::ui::ListItem> items;

        const std::size_t count = JonesControlSchemes_GetNumBindings(&scheme, action);
        for ( std::size_t index = 0; index < count; ++index )
        {
            std::size_t controlId = 0;
            if ( !JonesControlSchemes_GetBinding(&scheme, action, index, &controlId) )
            {
                continue;
            }

            items.push_back(babylon::ui::ListItem{ ControlName(controlId), 0,
                (std::int64_t)index + 1 });
        }

        return items;
    }

    babylon::ui::Choice BuildSchemeChoice(const JonesControlsConfig& config, std::size_t selected)
    {
        std::vector<std::string> options;
        options.reserve(config.numSchemes);
        for ( std::size_t cur = 0; cur < config.numSchemes; ++cur )
        {
            options.emplace_back(config.aSchemes[cur].aName);
        }

        if ( options.empty() )
        {
            // Ui::push rejects a Choice without options; a loaded list always has the defaults.
            options.emplace_back(JonesUiText_Get("Default")); // TODO: [COMPAT]
        }

        return babylon::ui::Choice{ JonesUiText_Get(kJonesControlsSchemeText), std::string(),
            std::move(options), true, std::min(selected, options.size() - 1) };
    }

    bool IsCustomScheme(const JonesControlsConfig& config, std::size_t selected)
    {
        return selected >= JonesControlSchemes_GetNumDefaultSchemes() && selected < config.numSchemes;
    }

    babylon::ui::Button EditButton(const JonesControlsConfig& config, std::size_t selected)
    {
        const bool bCustom = IsCustomScheme(config, selected);
        return babylon::ui::Button{
            bCustom ? ResolveLabel("JONES_STR_EDIT_SCHEME", "Edit")
                    : ResolveLabel("JONES_STR_VIEW_SCHEME", "View"),
            kJonesControlsActionEdit, selected < config.numSchemes };
    }

    babylon::ui::Screen BuildMainScreen(const JonesControlsConfig& config, std::size_t selected,
        bool bMouse, bool bRumble)
    {
        babylon::ui::Screen screen;
        screen.title = ResolveLabel("JONES_STR_CTRL_OPTS", kJonesControlsFallbackTitle);

        const bool bCustom = IsCustomScheme(config, selected);

        screen.widgets.emplace_back(BuildSchemeChoice(config, selected));
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get(kJonesControlsNewText), kJonesControlsActionNew, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get(kJonesControlsDeleteText), kJonesControlsActionDelete, bCustom });
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiText_Get(kJonesControlsMouseText), std::string(), true, bMouse });
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiText_Get(kJonesControlsRumbleText), std::string(), true, bRumble });
        screen.widgets.emplace_back(EditButton(config, selected));
        // Added: every scheme can be reset; a built-in returns to its built-in data, a custom one
        // to the style defaults.
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get(kJonesControlsResetText), kJonesControlsActionReset,
            selected < config.numSchemes });
        screen.widgets.emplace_back(babylon::ui::Button{
            kJonesControlsOkText, kJonesDialogOk, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            ResolveLabel("JONES_STR_CANCEL", "Cancel"), kJonesDialogCancel, true });

        screen.backResult   = kJonesDialogCancel;
        screen.initialFocus = kJonesMainChoice;
        return screen;
    }

    babylon::ui::List BuildBindList(const JonesControlsConfig& config, std::size_t selected)
    {
        std::vector<babylon::ui::ListItem> items;
        if ( selected < config.numSchemes )
        {
            items = BuildActionItems(config.aSchemes[selected]);
        }

        return babylon::ui::List{
            ResolveLabel("JONES_STR_FCTN", "Function"), std::move(items), 0,
            kJonesControlsActionEdit, selected < config.numSchemes };
    }

    // Rewrites the scheme-dependent widgets after a scheme was added or removed. The
    // Choice and the bind list are replaced through a Label first because setWidget keeps an
    // unbound value of the same kind; this makes them start from the new selection.
    void UpdateScreenWidgets(babylon::ui::Ui& ui, babylon::ui::ScreenId screenId,
        const JonesUiControlsModel& model, const JonesUiControlsLayout& layout)
    {
        const JonesControlsConfig& config = model.working;
        const std::size_t selected = model.selected;
        const bool bCustom = IsCustomScheme(config, selected);

        static_cast<void>(ui.setWidget(screenId, layout.scheme, babylon::ui::Label{}));
        static_cast<void>(ui.setWidget(screenId, layout.scheme,
            BuildSchemeChoice(config, selected)));
        static_cast<void>(ui.setWidget(screenId, layout.deleteScheme, babylon::ui::Button{
            JonesUiText_Get(kJonesControlsDeleteText), kJonesControlsActionDelete, bCustom }));
        if ( layout.list != babylon::ui::kNoWidget )
        {
            static_cast<void>(ui.setWidget(screenId, layout.list, babylon::ui::Label{}));
            static_cast<void>(ui.setWidget(screenId, layout.list,
                BuildBindList(config, selected)));
        }
        if ( layout.edit != babylon::ui::kNoWidget )
        {
            static_cast<void>(ui.setWidget(screenId, layout.edit,
                EditButton(config, selected)));
        }
        if ( layout.reset != babylon::ui::kNoWidget )
        {
            static_cast<void>(ui.setWidget(screenId, layout.reset, babylon::ui::Button{
                JonesUiText_Get(kJonesControlsResetText), kJonesControlsActionReset,
                selected < config.numSchemes }));
        }
    }

    JonesUiControlsLayout MainScreenLayout()
    {
        JonesUiControlsLayout layout;
        layout.scheme       = kJonesMainChoice;
        layout.newScheme    = kJonesMainNew;
        layout.deleteScheme = kJonesMainDelete;
        layout.mouse        = kJonesMainMouse;
        layout.rumble       = kJonesMainRumble;
        layout.edit         = kJonesMainEdit;
        layout.reset        = kJonesMainReset;
        layout.ok           = kJonesMainReset + 1;
        layout.back         = kJonesMainReset + 2;
        return layout;
    }

    bool ReadToggle(const babylon::ui::Ui& ui, babylon::ui::ScreenId screenId,
        std::size_t index, bool& value)
    {
        const std::optional<babylon::ui::WidgetValue> pValue = ui.widgetValue(screenId, index);
        if ( !pValue || !std::holds_alternative<bool>(*pValue) )
        {
            return false;
        }

        value = std::get<bool>(*pValue);
        return true;
    }

    bool ReadChoice(const babylon::ui::Ui& ui, babylon::ui::ScreenId screenId,
        std::size_t index, std::size_t& value)
    {
        const std::optional<babylon::ui::WidgetValue> pValue = ui.widgetValue(screenId, index);
        if ( !pValue || !std::holds_alternative<std::int64_t>(*pValue) )
        {
            return false;
        }

        value = (std::size_t)std::max<std::int64_t>(0, std::get<std::int64_t>(*pValue));
        return true;
    }

    // The selection the main screen opens with: the caller's index, else the scheme named by
    // controls.configFile, else the keyboard-and-gamepad default (original line 4952-4983).
    std::size_t InitialSelection(const JonesControlsConfig& config)
    {
        if ( config.selectedShemeIdx >= 0
            && (std::size_t)config.selectedShemeIdx < config.numSchemes )
        {
            return (std::size_t)config.selectedShemeIdx;
        }

        char aConfigured[128] = { 0 };
        stdConfig_GetString(JONESCONFIG_CFG_CONTROLS_CONFIGFILE, aConfigured,
            STD_ARRAYLEN(aConfigured), "");

        const char* pWanted = aConfigured;
        if ( !pWanted[0] )
        {
            pWanted = JonesControlSchemes_GetDefaultSchemeName(DefaultSchemeIndexInternal());
        }

        if ( pWanted )
        {
            for ( std::size_t cur = 0; cur < config.numSchemes; ++cur )
            {
                if ( std::strcmp(config.aSchemes[cur].aName, pWanted) == 0 )
                {
                    return cur;
                }
            }
        }

        return 0;
    }

    // Inserts a new custom scheme in name order among the custom schemes (original line 5598-5677).
    bool InsertSchemeAt(JonesControlsConfig& config, const JonesControlsScheme& scheme,
        std::size_t& selected)
    {
        const std::size_t numDefaults = JonesControlSchemes_GetNumDefaultSchemes();
        std::size_t index = numDefaults;
        while ( index < config.numSchemes
            && std::strcmp(scheme.aName, config.aSchemes[index].aName) >= 0 )
        {
            ++index;
        }

        // The working copy is cloned with exactly numSchemes slots
        // (jonesConfig_CopyControlConfig), so it always needs room for one more; the original
        // grew in tens only because its loaded list was allocated that way.
        JonesControlsScheme* pNew = (JonesControlsScheme*)STDREALLOC(config.aSchemes,
            sizeof(JonesControlsScheme) * (config.numSchemes + 1));
        if ( !pNew )
        {
            return false;
        }

        config.aSchemes = pNew;
        memset(&config.aSchemes[config.numSchemes], 0, sizeof(JonesControlsScheme));

        for ( std::size_t cur = config.numSchemes; cur > index; --cur )
        {
            config.aSchemes[cur] = config.aSchemes[cur - 1];
        }

        config.aSchemes[index] = scheme;
        ++config.numSchemes;
        selected = index;
        return true;
    }

    // Removes a custom scheme from the working list. Its file is queued for deletion on OK unless it
    // was only created in this screen (bModified), as the original did (line 5426-5432).
    bool DeleteSchemeAt(JonesControlsConfig& config, std::size_t index,
        std::vector<std::string>& files)
    {
        if ( index < JonesControlSchemes_GetNumDefaultSchemes() || index >= config.numSchemes )
        {
            return false;
        }

        if ( config.aSchemes[index].bModified != 1 )
        {
            files.emplace_back(config.aSchemes[index].aName);
        }

        for ( std::size_t cur = index; cur + 1 < config.numSchemes; ++cur )
        {
            config.aSchemes[cur] = config.aSchemes[cur + 1];
        }

        memset(&config.aSchemes[config.numSchemes - 1], 0, sizeof(JonesControlsScheme));
        --config.numSchemes;
        return true;
    }

    std::string EditTitle(const JonesControlsScheme& scheme)
    {
        const std::string text = ResolveLabel("JONES_STR_SETTINGS", "Settings");
        if ( text.find('%') != std::string::npos )
        {
            return FormatLabel(text, scheme.aName);
        }

        return text + " - " + scheme.aName;
    }

    babylon::ui::Screen BuildEditScreen(const JonesControlsScheme& scheme, bool bEditable)
    {
        babylon::ui::Screen screen;
        screen.title = EditTitle(scheme);

        screen.widgets.emplace_back(babylon::ui::List{
            ResolveLabel("JONES_STR_FCTN", "Function"), BuildActionItems(scheme), 0,
            kJonesEditActionAccept, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            kJonesControlsOkText, kJonesDialogOk, bEditable });
        screen.widgets.emplace_back(babylon::ui::Button{
            ResolveLabel("JONES_STR_CANCEL", "Cancel"), kJonesDialogCancel, true });

        // Altered: Back keeps the edits, as leaving the Options screen does. The explicit Cancel
        // row stays for players who want to discard them and as the mouse path out of a built-in
        // scheme's read-only view.
        screen.backResult   = kJonesDialogOk;
        screen.initialFocus = kJonesEditList;
        return screen;
    }

    void RefreshEditList(babylon::ui::Ui& ui, babylon::ui::ScreenId screenId,
        const JonesControlsScheme& scheme)
    {
        static_cast<void>(ui.setWidget(screenId, kJonesEditList, babylon::ui::List{
            ResolveLabel("JONES_STR_FCTN", "Function"), BuildActionItems(scheme), 0,
            kJonesEditActionAccept, true }));
    }

    babylon::ui::Screen BuildAssignScreen(const JonesControlsScheme& scheme,
        JonesControlActions action, bool bEditable)
    {
        babylon::ui::Screen screen;
        screen.title = CapActionName(action);
        if ( screen.title.empty() )
        {
            screen.title = ActionName(action);
        }

        const std::vector<babylon::ui::ListItem> bindings = BuildBindingItems(scheme, action);

        screen.widgets.emplace_back(babylon::ui::BindingCapture{
            JonesUiText_Get(kJonesControlsAddText), bEditable });
        screen.widgets.emplace_back(babylon::ui::List{
            JonesUiText_Get(kJonesControlsRemoveText), bindings, 0, kJonesAssignActionRemove,
            bEditable && !bindings.empty() });
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get("Back"), kJonesDialogCancel,
            true }); // TODO: [COMPAT] JONES_STR_BACK is "BACK SPACE"

        screen.backResult   = kJonesDialogCancel;
        screen.initialFocus = bEditable ? kJonesAssignCapture
            : (bindings.empty() ? kJonesAssignBack : kJonesAssignRemove);
        return screen;
    }

    void RefreshAssignList(babylon::ui::Ui& ui, babylon::ui::ScreenId screenId,
        const JonesControlsScheme& scheme, JonesControlActions action, bool bEditable)
    {
        const std::vector<babylon::ui::ListItem> bindings = BuildBindingItems(scheme, action);
        static_cast<void>(ui.setWidget(screenId, kJonesAssignRemove, babylon::ui::List{
            JonesUiText_Get(kJonesControlsRemoveText), bindings, 0, kJonesAssignActionRemove,
            bEditable && !bindings.empty() }));
    }

    void ShowExceed(JonesControlActions action)
    {
        ShowMessage(FormatLabel(ResolveLabel("JONES_STR_EXCEED", kJonesControlsExceedText),
            CapActionName(action)));
    }

    // The original Reassign Key prompt (dialog 120): the control, the action it is bound to and the
    // action it would move to. Yes returns true.
    babylon::ui::Screen BuildReassignScreen(JonesControlActions owner,
        JonesControlActions target, std::size_t controlId)
    {
        babylon::ui::Screen screen;
        screen.title = ResolveLabel("JONES_STR_CTRL_OPTS", kJonesControlsFallbackTitle);

        const std::string quoted = "\"" + ControlName(controlId) + "\"";
        screen.widgets.emplace_back(babylon::ui::Label{
            FormatLabel(ResolveLabel("JONES_STR_NEWMAP", kJonesControlsNewMapText), quoted),
            std::string() });
        screen.widgets.emplace_back(babylon::ui::Label{
            FormatLabel(ResolveLabel("JONES_STR_FROM", kJonesControlsFromText),
                CapActionName(owner)),
            std::string() });
        screen.widgets.emplace_back(babylon::ui::Label{
            FormatLabel(ResolveLabel("JONES_STR_TO", kJonesControlsToText),
                CapActionName(target)),
            std::string() });
        screen.widgets.emplace_back(babylon::ui::Button{
            ResolveLabel("JONES_STR_YES", "Yes"), kJonesDialogOk, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            ResolveLabel("JONES_STR_NO", "No"), kJonesDialogCancel, true });

        screen.backResult   = kJonesDialogCancel;
        screen.initialFocus = 3;
        return screen;
    }

    bool AskReassign(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
        JonesControlActions owner, JonesControlActions target, std::size_t controlId)
    {
        return JonesUiModal_Run(ui, pPainter, BuildReassignScreen(owner, target, controlId),
            Identity) == kJonesDialogOk;
    }

    // The assignment screen opened by accepting an action row: the capture row adds a binding, the
    // list removes one of the current bindings, and Back returns to the Edit list.
    int RunAssignScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
        JonesControlsScheme& scheme, JonesControlActions action, bool bEditable)
    {
        const babylon::ui::Screen screen = BuildAssignScreen(scheme, action, bEditable);

        const JonesUiModalEventHandler handler = [&](babylon::ui::Ui& uiRef,
            babylon::ui::ScreenId screenId, const babylon::ui::UiEvent& event) -> bool
        {
            if ( const babylon::ui::BindingCaptured* pCaptured =
                    std::get_if<babylon::ui::BindingCaptured>(&event) )
            {
                if ( pCaptured->screen != screenId || pCaptured->widget != kJonesAssignCapture )
                {
                    return false;
                }

                if ( !bEditable )
                {
                    return true;
                }

                std::size_t controlId = 0;
                if ( !JonesUiControls_MapBinding(pCaptured->binding, controlId) )
                {
                    return true;
                }

                std::size_t owner = 0;
                std::size_t offset = 0;
                if ( FindBinding(scheme, controlId, owner, offset) )
                {
                    if ( owner == (std::size_t)action )
                    {
                        // The original closed the assign dialog with the same-map message (line
                        // 6391-6423).
                        std::string text = "\"" + ControlName(controlId) + "\" ";
                        text += ResolveLabel("JONES_STR_SAMEMAP", kJonesControlsSameMapText);
                        text += " " + CapActionName(action) + ".";
                        ShowMessage(text);
                        static_cast<void>(uiRef.pop(kJonesDialogCancel));
                        return true;
                    }

                    if ( JONESCONTROL_ACTION_HASMAXBINDS(scheme.aActions[action]) )
                    {
                        ShowExceed(action);
                        return true;
                    }

                    if ( !AskReassign(uiRef, pPainter, (JonesControlActions)owner, action,
                            controlId) )
                    {
                        // No leaves the capture screen open so another control can be tried.
                        return true;
                    }

                    static_cast<void>(JonesControlSchemes_RemoveBinding(&scheme,
                        (JonesControlActions)owner, offset));
                }
                else if ( JONESCONTROL_ACTION_HASMAXBINDS(scheme.aActions[action]) )
                {
                    ShowExceed(action);
                    return true;
                }

                static_cast<void>(JonesControlSchemes_AddBinding(&scheme, action, controlId));
                RefreshAssignList(uiRef, screenId, scheme, action, bEditable);
                return true;
            }

            const babylon::ui::ActionPressed* pAction =
                std::get_if<babylon::ui::ActionPressed>(&event);
            if ( !pAction || pAction->screen != screenId
                || pAction->action != kJonesAssignActionRemove )
            {
                return false;
            }

            if ( bEditable && pAction->item > 0 )
            {
                static_cast<void>(JonesControlSchemes_RemoveBinding(&scheme, action,
                    (std::size_t)(pAction->item - 1)));
                RefreshAssignList(uiRef, screenId, scheme, action, bEditable);
            }

            return true;
        };

        return JonesUiModal_RunHandled(ui, pPainter, screen, Identity, handler);
    }

    // The original Edit OK check: every action outside the weapon range must keep a binding
    // (line 6064-6089).
    std::string MissingActions(const JonesControlsScheme& scheme)
    {
        std::string missing;
        for ( std::size_t cur = 0; cur < JONESCONTROL_ACTION_NUMACTIONS; ++cur )
        {
            // The original editor exempts the weapon keys. The artifact hot keys are optional and
            // the Modern style drives the movement actions from a stick, so neither is required.
            const bool bWeapon = cur >= JONESCONTROL_ACTION_FISTS
                && cur <= JONESCONTROL_ACTION_BAZOOKA;
            const bool bArtifactHotKey = cur >= JONESCONTROL_ACTION_IMP1
                && cur <= JONESCONTROL_ACTION_IMP5;
            const bool bStickOwned =
                JonesUiControls_GetModernStickOwnership((JonesControlActions)cur)
                    != JonesUiStickOwnership::None;
            if ( !bWeapon && !bArtifactHotKey && !bStickOwned
                && JonesControlSchemes_GetNumBindings(&scheme, (JonesControlActions)cur) == 0 )
            {
                missing += CapActionName((JonesControlActions)cur);
                missing += "\n";
            }
        }

        return missing;
    }

    // The Edit screen. scheme is a working copy the caller takes back only after OK.
    int RunEditScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
        JonesControlsScheme& scheme, std::size_t schemeIndex)
    {
        const bool bEditable = schemeIndex >= JonesControlSchemes_GetNumDefaultSchemes();

        for ( ;; )
        {
            const babylon::ui::Screen screen = BuildEditScreen(scheme, bEditable);

            const JonesUiModalEventHandler handler = [&](babylon::ui::Ui& uiRef,
                babylon::ui::ScreenId screenId, const babylon::ui::UiEvent& event) -> bool
            {
                const babylon::ui::ActionPressed* pAction =
                    std::get_if<babylon::ui::ActionPressed>(&event);
                if ( !pAction || pAction->screen != screenId )
                {
                    return false;
                }

                if ( pAction->action == kJonesEditActionAccept )
                {
                    const std::size_t row = pAction->item > 0 ? (std::size_t)(pAction->item - 1)
                        : kJonesEditList;
                    if ( row < JONESCONTROL_ACTION_NUMACTIONS )
                    {
                        static_cast<void>(RunAssignScreen(uiRef, pPainter, scheme,
                            (JonesControlActions)row, bEditable));
                        RefreshEditList(uiRef, screenId, scheme);
                    }

                    return true;
                }

                if ( pAction->action != kJonesDialogOk )
                {
                    return false;
                }

                if ( !bEditable )
                {
                    return true;
                }

                const std::string missing = MissingActions(scheme);
                if ( !missing.empty() )
                {
                    std::string text = ResolveLabel("JONES_STR_NO_MAPNG",
                        kJonesControlsNoMappingText);
                    text += "\n";
                    text += missing;
                    ShowMessage(text);
                    return true;
                }

                scheme.bModified = 1;
                static_cast<void>(uiRef.pop(kJonesDialogOk));
                return true;
            };

            const int result = JonesUiModal_RunHandled(ui, pPainter, screen, Identity, handler);
            if ( result != kJonesDialogOk )
            {
                return result;
            }

            if ( !bEditable )
            {
                return kJonesDialogOk;
            }

            // Back closes with the OK result and skips the handler; run its missing-binding check
            // now. A failed check shows the message and opens the editor again.
            const std::string missing = MissingActions(scheme);
            if ( !missing.empty() )
            {
                std::string text = ResolveLabel("JONES_STR_NO_MAPNG", kJonesControlsNoMappingText);
                text += "\n";
                text += missing;
                ShowMessage(text);
                continue;
            }

            scheme.bModified = 1;
            return kJonesDialogOk;
        }
    }

    // Added: clears a TextEntry through a Label because setWidget keeps an unbound value of the
    // same kind (the original cleared the field after a bad or duplicate name).
    void ClearNameEntry(babylon::ui::Ui& ui, babylon::ui::ScreenId screenId)
    {
        static_cast<void>(ui.setWidget(screenId, 0, babylon::ui::Label{}));
        static_cast<void>(ui.setWidget(screenId, 0, babylon::ui::TextEntry{
            kJonesControlsNameText, std::string(), std::string(), true }));
    }

    babylon::ui::Screen BuildNameScreen(void)
    {
        babylon::ui::Screen screen;
        screen.title = ResolveLabel("JONES_STR_CTRL_OPTS", kJonesControlsFallbackTitle);
        screen.widgets.emplace_back(babylon::ui::TextEntry{
            kJonesControlsNameText, std::string(), std::string(), true });
        screen.widgets.emplace_back(babylon::ui::Button{
            kJonesControlsOkText, kJonesDialogOk, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            ResolveLabel("JONES_STR_CANCEL", "Cancel"), kJonesDialogCancel, true });
        screen.backResult   = kJonesDialogCancel;
        screen.initialFocus = 0;
        return screen;
    }

    // The original New Scheme dialog (line 5713-5808): a single-line name field, checked in place so
    // the dialog stays open on an error.
    bool RunNameScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
        const JonesControlsConfig& config, std::string& name)
    {
        const babylon::ui::Screen screen = BuildNameScreen();

        bool bAccepted = false;

        const JonesUiModalEventHandler handler = [&](babylon::ui::Ui& uiRef,
            babylon::ui::ScreenId screenId, const babylon::ui::UiEvent& event) -> bool
        {
            std::string text;
            if ( const babylon::ui::TextSubmitted* pText =
                    std::get_if<babylon::ui::TextSubmitted>(&event) )
            {
                if ( pText->screen != screenId || pText->widget != 0 )
                {
                    return false;
                }

                text = pText->text;
            }
            else
            {
                const babylon::ui::ActionPressed* pAction =
                    std::get_if<babylon::ui::ActionPressed>(&event);
                if ( !pAction || pAction->screen != screenId
                    || pAction->action != kJonesDialogOk )
                {
                    return false;
                }

                const std::optional<babylon::ui::WidgetValue> pValue =
                    uiRef.widgetValue(screenId, 0);
                if ( pValue && std::holds_alternative<std::string>(*pValue) )
                {
                    text = std::get<std::string>(*pValue);
                }
            }

            // The original limit was Edit_LimitText(1052, 60).
            if ( text.size() > 60 )
            {
                text.resize(60);
            }

            switch ( JonesUiControls_ValidateSchemeName(text.c_str(), config) )
            {
                case JonesUiControlsNameStatus::Ok:
                    name = text;
                    bAccepted = true;
                    static_cast<void>(uiRef.pop(kJonesDialogOk));
                    return true;

                case JonesUiControlsNameStatus::Empty:
                    ShowMessage(ResolveLabel("JONES_STR_NO_SCHEME", kJonesControlsNoSchemeText));
                    return true;

                case JonesUiControlsNameStatus::Invalid:
                    ShowMessage(FormatLabel(
                        ResolveLabel("JONES_STR_INVALIDFILE", kJonesControlsInvalidFileText), text));
                    ClearNameEntry(uiRef, screenId);
                    return true;

                case JonesUiControlsNameStatus::Duplicate:
                    ShowMessage(ResolveLabel("JONES_STR_DUP_SCHEME", kJonesControlsDuplicateText));
                    ClearNameEntry(uiRef, screenId);
                    return true;
            }

            return true;
        };

        static_cast<void>(JonesUiModal_RunHandled(ui, pPainter, screen, Identity, handler));
        return bAccepted;
    }
}

JonesUiControlsNameStatus JonesUiControls_ValidateSchemeName(const char* pName,
    const JonesControlsConfig& config)
{
    if ( !pName || !pName[0] )
    {
        return JonesUiControlsNameStatus::Empty;
    }

    // The original strcspn() set, exactly (jonesConfig.c line 5761).
    if ( std::strcspn(pName, "/:\\\"?<>*|+") != std::strlen(pName) )
    {
        return JonesUiControlsNameStatus::Invalid;
    }

    for ( std::size_t cur = 0; cur < config.numSchemes; ++cur )
    {
        if ( std::strcmp(pName, config.aSchemes[cur].aName) == 0 )
        {
            return JonesUiControlsNameStatus::Duplicate;
        }
    }

    return JonesUiControlsNameStatus::Ok;
}

bool JonesUiControls_MapBinding(const babylon::ui::Binding& binding, std::size_t& pControlId)
{
    using babylon::ui::BindingKind;
    using babylon::ui::Binding;

    std::size_t controlId = (std::size_t)-1;

    switch ( binding.kind )
    {
        case BindingKind::Key:
        {
            const int engineKeyId = stdControlDevicesBabylon_EngineIdFromKey(binding.key);
            if ( engineKeyId < 0 )
            {
                return false;
            }

            controlId = (std::size_t)engineKeyId;
            break;
        }

        case BindingKind::MouseButton:
        {
            // The engine ids use the adapter's mouse order: left, right, middle, X1.
            switch ( binding.mouseButton )
            {
                case babylon::platform::MouseButton::Left:
                    controlId = STDCONTROL_KID_MOUSE_LBUTTON;
                    break;
                case babylon::platform::MouseButton::Right:
                    controlId = STDCONTROL_KID_MOUSE_RBUTTON;
                    break;
                case babylon::platform::MouseButton::Middle:
                    controlId = STDCONTROL_KID_MOUSE_MBUTTON;
                    break;
                case babylon::platform::MouseButton::X1:
                    controlId = STDCONTROL_KID_MOUSE_XBUTTON;
                    break;
                default:
                    return false; // X2 has no engine id.
            }
            break;
        }

        case BindingKind::GamepadButton:
        {
            // The d-pad drives POV 0; the rest use the adapter's button indices.
            switch ( binding.button )
            {
                case babylon::platform::GamepadButton::DpadLeft:
                    controlId = STDCONTROL_JOYSTICK_GETPOVLEFT(0, 0);
                    break;
                case babylon::platform::GamepadButton::DpadRight:
                    controlId = STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0);
                    break;
                case babylon::platform::GamepadButton::DpadUp:
                    controlId = STDCONTROL_JOYSTICK_GETPOVUP(0, 0);
                    break;
                case babylon::platform::GamepadButton::DpadDown:
                    controlId = STDCONTROL_JOYSTICK_GETPOVDOWN(0, 0);
                    break;

                case babylon::platform::GamepadButton::South:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 0);
                    break;
                case babylon::platform::GamepadButton::East:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 1);
                    break;
                case babylon::platform::GamepadButton::West:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 2);
                    break;
                case babylon::platform::GamepadButton::North:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
                    break;
                case babylon::platform::GamepadButton::LeftShoulder:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 4);
                    break;
                case babylon::platform::GamepadButton::RightShoulder:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 5);
                    break;
                case babylon::platform::GamepadButton::Back:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 6);
                    break;
                case babylon::platform::GamepadButton::Start:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 7);
                    break;
                case babylon::platform::GamepadButton::LeftStick:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 8);
                    break;
                case babylon::platform::GamepadButton::RightStick:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 9);
                    break;
                case babylon::platform::GamepadButton::Guide:
                    controlId = STDCONTROL_JOYSTICK_GETBUTTON(0, 10);
                    break;
                default:
                    return false;
            }
            break;
        }

        case BindingKind::GamepadAxis:
        {
            if ( binding.axisDirection == 0.0f )
            {
                return false;
            }

            std::size_t axis = 0;
            switch ( binding.axis )
            {
                case babylon::platform::GamepadAxis::LeftX:        axis = STDCONTROL_JOYSTICK_AXIS_X;  break;
                case babylon::platform::GamepadAxis::LeftY:        axis = STDCONTROL_JOYSTICK_AXIS_Y;  break;
                case babylon::platform::GamepadAxis::LeftTrigger:  axis = STDCONTROL_JOYSTICK_AXIS_Z;  break;
                case babylon::platform::GamepadAxis::RightX:       axis = STDCONTROL_JOYSTICK_AXIS_RX; break;
                case babylon::platform::GamepadAxis::RightY:       axis = STDCONTROL_JOYSTICK_AXIS_RY; break;
                case babylon::platform::GamepadAxis::RightTrigger: axis = STDCONTROL_JOYSTICK_AXIS_RZ; break;
                default:
                    return false;
            }

            const std::size_t engineAxis = STDCONTROL_GET_JOYSTICK_AXIS(0, axis)
                | (binding.axisDirection > 0.0f ? STDCONTROL_AID_POSITIVE_AXIS
                                                : STDCONTROL_AID_NEGATIVE_AXIS);
            controlId = JonesControlSchemes_MapAxisControl(engineAxis);
            if ( controlId == (std::size_t)-1 )
            {
                return false;
            }
            break;
        }

        default:
            return false;
    }

    // A control the scheme format cannot name would be written as an empty quoted string.
    char aName[JONESCONFIG_CONTROLSTRING_MAXLEN] = { 0 };
    jonesConfig_ControlToString(controlId, aName);
    if ( !aName[0] )
    {
        return false;
    }

    pControlId = controlId;
    return true;
}

bool JonesUiControls_InitModel(JonesUiControlsModel& model, JonesControlsConfig& config)
{
    model = JonesUiControlsModel{};
    if ( !jonesConfig_CopyControlConfig(&config, &model.working) )
    {
        jonesConfig_FreeControlConfigEntry(&model.working);
        return false;
    }

    // The original main init cleared every loaded scheme's modified flag (line 4992).
    for ( std::size_t cur = 0; cur < model.working.numSchemes; ++cur )
    {
        model.working.aSchemes[cur].bModified = 0;
    }

    model.selected = InitialSelection(model.working);
    model.working.selectedShemeIdx = (int)model.selected;
    // Added: the same Enhanced first-run default as JonesControl_Startup reads, so the row shows
    // the value the game actually starts with. An existing value wins.
    model.bMouse   = stdConfig_Contains(JONESCONTROL_CFG_CONTROLS_MOUSE)
        ? stdConfig_GetBool(JONESCONTROL_CFG_CONTROLS_MOUSE, false)
        : J3D_QOL_VALUE(true, false);
    model.bRumble  = stdControl_IsRumbleEnabled();
    model.bKeyboardModern = sithControl_IsModernKeyboardStyle();
    model.bGamepadModern  = sithControl_IsModernGamepadStyle();
    return true;
}

void JonesUiControls_FreeModel(JonesUiControlsModel& model)
{
    jonesConfig_FreeControlConfigEntry(&model.working);
    model.deleteFiles.clear();
}

babylon::ui::Screen JonesUiControls_BuildOptionsTabScreen(const JonesUiControlsModel& model,
    JonesUiControlsLayout& layout)
{
    babylon::ui::Screen screen;
    screen.title = ResolveLabel("JONES_STR_CTRL_OPTS", kJonesControlsFallbackTitle);

    const JonesControlsConfig& config = model.working;
    const std::size_t selected = model.selected;
    const bool bCustom = IsCustomScheme(config, selected);

    layout = JonesUiControlsLayout{};
    layout.list = babylon::ui::kNoWidget;
    layout.edit = babylon::ui::kNoWidget;
    layout.reset = babylon::ui::kNoWidget;
    layout.scheme = screen.widgets.size();
    screen.widgets.emplace_back(BuildSchemeChoice(config, selected));

    layout.newScheme = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Button{
        JonesUiText_Get(kJonesControlsNewText), kJonesControlsActionNew, true });

    layout.deleteScheme = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Button{
        JonesUiText_Get(kJonesControlsDeleteText), kJonesControlsActionDelete, bCustom });

    layout.controller = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Button{
        kJonesControlsControllerText, kJonesControlsActionController,
        selected < config.numSchemes });

    layout.keyboard = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Button{
        JonesUiText_Get(kJonesControlsKeyboardText), kJonesControlsActionKeyboard,
        selected < config.numSchemes });

    layout.mouse = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Toggle{
        JonesUiText_Get(kJonesControlsMouseText), std::string(), true, model.bMouse });

    // Added: the two per-device control styles live next to the mouse camera row. They are
    // Enhanced options, so a Retail profile or a non-QOL build locks them.
#ifdef J3D_QOL_IMPROVEMENTS
    const bool bStyleEnabled = true;
#else
    const bool bStyleEnabled = false;
#endif
    layout.keyboardStyle = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Choice{
        JonesUiText_Get(kJonesControlsKeyboardStyleText), std::string(),
        { kJonesControlsModernText, JonesUiText_Get(kJonesControlsClassicText) }, bStyleEnabled,
        model.bKeyboardModern ? 0u : 1u });

    layout.gamepadStyle = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Choice{
        JonesUiText_Get(kJonesControlsGamepadStyleText), std::string(),
        { kJonesControlsModernText, JonesUiText_Get(kJonesControlsClassicText) }, bStyleEnabled,
        model.bGamepadModern ? 0u : 1u });

    layout.rumble = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Toggle{
        JonesUiText_Get(kJonesControlsRumbleText), std::string(), true, model.bRumble });

    // Added: the Options tab also offers the reset, so a built-in scheme with a stale user copy can
    // be cleaned up from the tab as well as from the standalone screen.
    layout.reset = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Button{
        JonesUiText_Get(kJonesControlsResetText), kJonesControlsActionReset,
        selected < config.numSchemes });

    screen.initialFocus = layout.scheme;
    return screen;
}

bool JonesUiControls_HandleAction(babylon::ui::Ui& ui, babylon::ui::ScreenId screenId,
    babylon::ui::ActionId action, babylon::ui::Painter* pPainter,
    JonesUiControlsModel& model, const JonesUiControlsLayout& layout)
{
    switch ( action )
    {
        case kJonesControlsActionNew:
        {
            std::string name;
            if ( !RunNameScreen(ui, pPainter, model.working, name) )
            {
                return true;
            }

            JonesControlsScheme scheme;
            memset(&scheme, 0, sizeof(scheme));
            if ( !JonesControlSchemes_CreateScheme(name.c_str(), &scheme) )
            {
                ShowMessage(ResolveLabel("JONES_STR_NO_MEM_SCHEME", kJonesControlsNoMemText));
                return true;
            }

            // A new scheme is custom, so its index (one past the list) enables editing.
            if ( JonesUiControls_RunEditScreen(ui, pPainter, scheme,
                    model.working.numSchemes) != kJonesDialogOk )
            {
                return true;
            }

            std::size_t inserted = 0;
            if ( InsertSchemeAt(model.working, scheme, inserted) )
            {
                model.selected = inserted;
                model.working.selectedShemeIdx = (int)model.selected;
                UpdateScreenWidgets(ui, screenId, model, layout);
            }
            else
            {
                ShowMessage(ResolveLabel("JONES_STR_NO_MEM_SCHEME", kJonesControlsNoMemText));
            }
            return true;
        }

        case kJonesControlsActionDelete:
        {
            if ( DeleteSchemeAt(model.working, model.selected, model.deleteFiles) )
            {
                if ( model.selected >= model.working.numSchemes )
                {
                    model.selected = model.working.numSchemes
                        ? model.working.numSchemes - 1 : 0;
                }
                model.working.selectedShemeIdx = (int)model.selected;
                UpdateScreenWidgets(ui, screenId, model, layout);
            }
            return true;
        }

        case kJonesControlsActionEdit:
        {
            if ( model.selected >= model.working.numSchemes )
            {
                return true;
            }

            JonesControlsScheme scheme = model.working.aSchemes[model.selected];
            if ( JonesUiControls_RunEditScreen(ui, pPainter, scheme,
                    model.selected) == kJonesDialogOk )
            {
                scheme.bModified = 1;
                model.working.aSchemes[model.selected] = scheme;
            }
            return true;
        }

        case kJonesControlsActionReset:
        {
            if ( model.selected >= model.working.numSchemes )
            {
                return true;
            }

            JonesControlsScheme& scheme = model.working.aSchemes[model.selected];
            if ( !AskResetScheme(ui, pPainter, scheme.aName) )
            {
                return true;
            }

            if ( model.selected < JonesControlSchemes_GetNumDefaultSchemes() )
            {
                // Added: a built-in scheme returns to its own built-in data. Its stale user copy is
                // removed on OK, so later default changes reach this player automatically.
                static_cast<void>(JonesControlSchemes_SetDefaultScheme(&scheme, model.selected));
                model.deleteFiles.emplace_back(scheme.aName);
            }
            else
            {
                JonesControlSchemes_ResetToDefault(&scheme, DefaultSchemeIndexInternal());
                scheme.bModified = 1;
            }

            UpdateScreenWidgets(ui, screenId, model, layout);
            return true;
        }

        case kJonesControlsActionController:
        case kJonesControlsActionKeyboard:
        {
            if ( model.selected >= model.working.numSchemes )
            {
                return true;
            }

            JonesUiButtonLayoutModel layoutModel;
            layoutModel.pConfig = &model.working;
            layoutModel.schemeIndex = model.selected;
            layoutModel.device = action == kJonesControlsActionController
                ? JonesUiButtonLayoutDevice::Controller
                : JonesUiButtonLayoutDevice::KeyboardMouse;
            static_cast<void>(JonesUiButtonLayout_RunScreen(ui, pPainter, layoutModel));
            if ( layoutModel.schemeIndex != model.selected )
            {
                model.selected = layoutModel.schemeIndex;
                model.working.selectedShemeIdx = (int)model.selected;
            }
            UpdateScreenWidgets(ui, screenId, model, layout);
            return true;
        }

        default:
            return false;
    }
}

void JonesUiControls_ReadValues(const babylon::ui::Ui& ui, babylon::ui::ScreenId screen,
    const JonesUiControlsLayout& layout, JonesUiControlsModel& model)
{
    static_cast<void>(ReadToggle(ui, screen, layout.rumble, model.bRumble));
    if ( layout.mouse != babylon::ui::kNoWidget )
    {
        static_cast<void>(ReadToggle(ui, screen, layout.mouse, model.bMouse));
    }

    if ( layout.keyboardStyle != babylon::ui::kNoWidget )
    {
        std::size_t style = model.bKeyboardModern ? 0u : 1u;
        if ( ReadChoice(ui, screen, layout.keyboardStyle, style) )
        {
            model.bKeyboardModern = style == 0;
        }
    }

    if ( layout.gamepadStyle != babylon::ui::kNoWidget )
    {
        std::size_t style = model.bGamepadModern ? 0u : 1u;
        if ( ReadChoice(ui, screen, layout.gamepadStyle, style) )
        {
            model.bGamepadModern = style == 0;
        }
    }
}

bool JonesUiControls_SchemeMatchesDefault(const JonesControlsScheme& scheme,
    std::size_t defaultIndex)
{
    JonesControlsScheme defaults;
    memset(&defaults, 0, sizeof(defaults));
    if ( !JonesControlSchemes_SetDefaultScheme(&defaults, defaultIndex) )
    {
        return false;
    }

    for ( std::size_t action = 0; action < JONESCONTROL_ACTION_NUMACTIONS; ++action )
    {
        const std::size_t count = JonesControlSchemes_GetNumBindings(&scheme,
            (JonesControlActions)action);
        if ( count != JonesControlSchemes_GetNumBindings(&defaults,
                (JonesControlActions)action) )
        {
            return false;
        }

        for ( std::size_t index = 0; index < count; ++index )
        {
            std::size_t bound = 0;
            std::size_t expected = 0;
            if ( !JonesControlSchemes_GetBinding(&scheme, (JonesControlActions)action, index,
                    &bound)
                || !JonesControlSchemes_GetBinding(&defaults, (JonesControlActions)action,
                    index, &expected)
                || bound != expected )
            {
                return false;
            }
        }
    }

    return true;
}

int JonesUiControls_Apply(JonesUiControlsModel& model, JonesControlsConfig& config)
{
    // The main dialog's OK (line 5091-5161).
    for ( const std::string& name : model.deleteFiles )
    {
        static_cast<void>(JonesControlSchemes_DeleteScheme(name.c_str()));
    }

    const std::size_t numDefaults = JonesControlSchemes_GetNumDefaultSchemes();

    // Added: a built-in scheme that still matches its built-in data keeps no user copy. Removing
    // one left behind by an older install lets later default changes reach this player.
    for ( std::size_t cur = 0; cur < numDefaults && cur < model.working.numSchemes; ++cur )
    {
        if ( JonesUiControls_SchemeMatchesDefault(model.working.aSchemes[cur], cur) )
        {
            static_cast<void>(JonesControlSchemes_DeleteScheme(
                model.working.aSchemes[cur].aName));
        }
    }

    for ( std::size_t cur = numDefaults; cur < model.working.numSchemes; ++cur )
    {
        if ( model.working.aSchemes[cur].bModified == 1
            && !jonesConfig_ControlOptions_WriteScheme(&model.working.aSchemes[cur]) )
        {
            ShowMessage(ResolveLabel("JONES_STR_NO_MEM_SCHEME", kJonesControlsNoMemText));
        }
    }

    if ( model.selected >= model.working.numSchemes )
    {
        model.selected = 0;
    }

    static_cast<void>(stdConfig_SetBool(JONESCONTROL_CFG_CONTROLS_MOUSE, model.bMouse));
    static_cast<void>(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_RUMBLE, model.bRumble));
    stdControl_EnableRumble(model.bRumble);

#ifdef J3D_QOL_IMPROVEMENTS
    // Added: the per-device styles are stored individually; the old single key is no longer
    // written and stays only as a migration source. A key is written only when the player changed
    // that style here, so opening Options and pressing Apply never rewrites a config that still
    // relies on the old key.
    const bool bKeyboardChanged = model.bKeyboardModern != sithControl_IsModernKeyboardStyle();
    const bool bGamepadChanged  = model.bGamepadModern != sithControl_IsModernGamepadStyle();
    sithControl_SetModernKeyboardStyle(model.bKeyboardModern);
    sithControl_SetModernGamepadStyle(model.bGamepadModern);
    if ( bKeyboardChanged )
    {
        static_cast<void>(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE,
            model.bKeyboardModern ? "modern" : "classic"));
    }
    if ( bGamepadChanged )
    {
        static_cast<void>(stdConfig_SetString(SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE,
            model.bGamepadModern ? "modern" : "classic"));
    }
#else
    sithControl_SetModernControlStyle(false);
#endif

    JonesControl_EnableJoystickAxes();

    if ( model.working.numSchemes > 0 && model.selected < model.working.numSchemes )
    {
        static_cast<void>(JonesControlSchemes_SetActiveScheme(
            &model.working.aSchemes[model.selected]));
    }

    // Adopt the applied list; the caller's old arrays are released and the working copy moved.
    jonesConfig_FreeControlConfigEntry(&config);
    config = model.working;
    memset(&model.working, 0, sizeof(model.working));
    model.deleteFiles.clear();
    return kJonesDialogOk;
}

int JonesUiControls_RunEditScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
    JonesControlsScheme& scheme, std::size_t schemeIndex)
{
    return RunEditScreen(ui, pPainter, scheme, schemeIndex);
}

int JonesUiControls_RunControlOptionsScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
    JonesControlsConfig& config)
{
    JonesUiControlsModel model;
    if ( !JonesUiControls_InitModel(model, config) )
    {
        return kJonesDialogCancel;
    }

    const JonesUiControlsLayout layout = MainScreenLayout();
    const babylon::ui::Screen screen = BuildMainScreen(model.working, model.selected,
        model.bMouse, model.bRumble);
    bool bApply = false;

    const JonesUiModalEventHandler handler = [&](babylon::ui::Ui& uiRef,
        babylon::ui::ScreenId screenId, const babylon::ui::UiEvent& event) -> bool
    {
        // Added: the Rumble row takes effect and is stored as soon as it is toggled; the OK path
        // repeats the write from the final value, like the screen's other settings.
        if ( const babylon::ui::ValueChanged* pChanged =
                std::get_if<babylon::ui::ValueChanged>(&event) )
        {
            if ( pChanged->screen == screenId && pChanged->widget == layout.rumble
                && std::holds_alternative<bool>(pChanged->value) )
            {
                model.bRumble = std::get<bool>(pChanged->value);
                stdControl_EnableRumble(model.bRumble);
                static_cast<void>(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_RUMBLE,
                    model.bRumble));
            }
            return false;
        }

        const babylon::ui::ActionPressed* pAction =
            std::get_if<babylon::ui::ActionPressed>(&event);
        if ( !pAction || pAction->screen != screenId )
        {
            return false;
        }

        if ( pAction->action == kJonesDialogOk )
        {
            // Read the unbound toggles while the screen is still open; the modal loop then pops
            // it with this action's value.
            JonesUiControls_ReadValues(uiRef, screenId, layout, model);
            bApply = true;
            return false;
        }

        return JonesUiControls_HandleAction(uiRef, screenId, pAction->action, pPainter, model,
            layout);
    };

    const int result = JonesUiModal_RunHandled(ui, pPainter, screen, Identity, handler);
    if ( result != kJonesDialogOk || !bApply )
    {
        JonesUiControls_FreeModel(model);
        return kJonesDialogCancel;
    }

    const int applyResult = JonesUiControls_Apply(model, config);
    JonesUiControls_FreeModel(model);
    return applyResult;
}

extern "C" int J3DAPI jonesConfig_ShowControlOptions(tSysWindow hWnd)
{
    (void)hWnd;

    StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( !pContext || !pContext->pWindow || !pContext->pFileSystem )
    {
        // Headless: the Null stub answers cancel without blocking.
        return kJonesDialogCancel;
    }

    JonesControlsConfig config;
    memset(&config, 0, sizeof(config));
    config.selectedShemeIdx = -1;
    if ( !JonesControlSchemes_LoadAllSchemes(&config) )
    {
        return kJonesDialogCancel;
    }

    JonesUiContext* pUiContext = JonesUiContext_Acquire();
    if ( !pUiContext )
    {
        jonesConfig_FreeControlConfigEntry(&config);
        return kJonesDialogCancel;
    }

    const int result = JonesUiControls_RunControlOptionsScreen(*pUiContext->pUi,
        &pUiContext->painter, config);
    JonesUiContext_Release(pUiContext);
    jonesConfig_FreeControlConfigEntry(&config);
    return result;
}

bool JonesUiControls_AskReassign(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
    JonesControlActions owner, JonesControlActions target, std::size_t controlId)
{
    return AskReassign(ui, pPainter, owner, target, controlId);
}

JonesUiStickOwnership JonesUiControls_GetModernStickOwnership(JonesControlActions action)
{
    // Added: only the Modern gamepad style drives actions from a stick. Modern keyboard and mouse
    // still reads the real key bindings, so its rows stay normal.
    if ( !sithControl_IsModernGamepadStyle() )
    {
        return JonesUiStickOwnership::None;
    }

    switch ( action )
    {
        case JONESCONTROL_ACTION_WALKFORWARD:
        case JONESCONTROL_ACTION_WALKBACK:
        case JONESCONTROL_ACTION_TURNLEFT:
        case JONESCONTROL_ACTION_TURNRIGHT:
        case JONESCONTROL_ACTION_STEPLEFT:
        case JONESCONTROL_ACTION_STEPRIGHT:
        case JONESCONTROL_ACTION_RUN:
            return JonesUiStickOwnership::Left;

        case JONESCONTROL_ACTION_LOOK:
            return JonesUiStickOwnership::Right;

        default:
            return JonesUiStickOwnership::None;
    }
}

std::string JonesUiControls_GetMissingActions(const JonesControlsScheme& scheme)
{
    return MissingActions(scheme);
}

void JonesUiControls_ShowControlMessage(const std::string& text)
{
    ShowMessage(text);
}

bool JonesUiControls_InsertScheme(JonesControlsConfig& config,
    const JonesControlsScheme& scheme, std::size_t& selected)
{
    return InsertSchemeAt(config, scheme, selected);
}

std::size_t JonesUiControls_DefaultSchemeIndex(void)
{
    return JonesControlSchemes_GetDefaultSchemeIndex();
}

#ifdef J3D_TEST
void JonesUiControls_AppendScreensForTest(std::vector<babylon::ui::Screen>& screens)
{
    JonesControlsConfig config{};
    JonesControlsScheme scheme{};
    const JonesControlActions action = (JonesControlActions)0;

    screens.push_back(BuildMainScreen(config, 0, false, true));
    screens.push_back(BuildEditScreen(scheme, true));
    screens.push_back(BuildAssignScreen(scheme, action, true));
    screens.push_back(BuildNameScreen());
    screens.push_back(BuildReassignScreen(action, action, 0));
}
#endif
