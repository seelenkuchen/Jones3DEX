// Added: the edit, assign and name screens and their lists of the Controls editor.
#include <Jones3D/Platform/Babylon/JonesUiControls.h>
#include <Jones3D/Platform/Babylon/JonesUiControlsSchemeList.h>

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
#include <Jones3D/Platform/Babylon/JonesUiControlsInternal.h>

using namespace JonesUiControlsInternal;

namespace JonesUiControlsInternal
{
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
}

namespace
{
    constexpr babylon::ui::ActionId kJonesEditActionAccept = 20;
    constexpr babylon::ui::ActionId kJonesAssignActionRemove = 30;

    // Widget indices of the Edit screen and the assignment screen.
    constexpr std::size_t kJonesEditList = 0;
    constexpr std::size_t kJonesEditOk   = 1;
    constexpr std::size_t kJonesEditBack = 2;

    constexpr std::size_t kJonesAssignCapture = 0;
    constexpr std::size_t kJonesAssignRemove  = 1;
    constexpr std::size_t kJonesAssignBack    = 2;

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

    std::string EditTitle(const JonesControlsScheme& scheme, std::size_t schemeIndex)
    {
        const std::string name = SchemeLabel(schemeIndex, scheme.aName);
        const std::string text = ResolveLabel("JONES_STR_SETTINGS", "Settings");
        if ( text.find('%') != std::string::npos )
        {
            return FormatLabel(text, name);
        }

        return text + " - " + name;
    }

    babylon::ui::Screen BuildEditScreen(const JonesControlsScheme& scheme, bool bEditable,
        std::size_t schemeIndex)
    {
        babylon::ui::Screen screen;
        screen.title = EditTitle(scheme, schemeIndex);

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
            const babylon::ui::Screen screen = BuildEditScreen(scheme, bEditable, schemeIndex);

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
}

namespace JonesUiControlsInternal
{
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

int JonesUiControls_RunEditScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
    JonesControlsScheme& scheme, std::size_t schemeIndex)
{
    return RunEditScreen(ui, pPainter, scheme, schemeIndex);
}

bool JonesUiControls_AskReassign(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
    JonesControlActions owner, JonesControlActions target, std::size_t controlId)
{
    return AskReassign(ui, pPainter, owner, target, controlId);
}

std::string JonesUiControls_GetMissingActions(const JonesControlsScheme& scheme)
{
    return MissingActions(scheme);
}

#ifdef J3D_TEST
void JonesUiControls_AppendScreensForTest(std::vector<babylon::ui::Screen>& screens)
{
    JonesUiControlsModel model{};
    model.bRumble = true;
    JonesControlsScheme scheme{};
    const JonesControlActions action = (JonesControlActions)0;

    screens.push_back(BuildMainScreen(model));
    screens.push_back(BuildEditScreen(scheme, true, 0));
    screens.push_back(BuildAssignScreen(scheme, action, true));
    screens.push_back(BuildNameScreen());
    screens.push_back(BuildReassignScreen(action, action, 0));
}
#endif
