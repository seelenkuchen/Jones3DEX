// Added: the standalone Controls screen and the Options tab screen of the Controls page.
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
    int Identity(babylon::ui::ResultCode code)
    {
        return (int)code;
    }
}

namespace
{
    // The main screen's own controls; OK and Cancel keep the dialog result values so the modal loop
    // can close the screen with them unchanged.
    constexpr babylon::ui::ActionId kJonesControlsActionNew    = 10;
    constexpr babylon::ui::ActionId kJonesControlsActionDelete = 11;
    constexpr babylon::ui::ActionId kJonesControlsActionEdit   = 12;
    constexpr babylon::ui::ActionId kJonesControlsActionReset  = 13;
    constexpr babylon::ui::ActionId kJonesControlsActionController = 14;
    constexpr babylon::ui::ActionId kJonesControlsActionKeyboard   = 15;

    // Widget indices of the main screen.
    constexpr std::size_t kJonesMainChoice     = 0;
    constexpr std::size_t kJonesMainNew        = 1;
    constexpr std::size_t kJonesMainDelete     = 2;
    constexpr std::size_t kJonesMainMouse      = 3;
    constexpr std::size_t kJonesMainRumble     = 4;
    constexpr std::size_t kJonesMainEdit       = 5;
    constexpr std::size_t kJonesMainReset      = 6;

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

    babylon::ui::Choice BuildSchemeChoice(const JonesUiControlsModel& model)
    {
        const std::vector<std::size_t> schemes = VisibleSchemes(model);
        std::vector<std::string> options;
        options.reserve(schemes.size());
        for ( std::size_t schemeIndex : schemes )
        {
            options.emplace_back(SchemeLabel(model.working, schemeIndex));
        }

        if ( options.empty() )
        {
            // Ui::push rejects a Choice without options; a loaded list always has the defaults.
            options.emplace_back(JonesUiText_Get("Default")); // TODO: [COMPAT]
        }

        std::size_t selectedRow = RowForSchemeIndex(model, model.selected);
        if ( selectedRow == kNoScheme || selectedRow >= options.size() )
        {
            selectedRow = 0;
        }

        return babylon::ui::Choice{ JonesUiText_Get(kJonesControlsSchemeText), std::string(),
            std::move(options), true, selectedRow };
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
        static_cast<void>(ui.setWidget(screenId, layout.scheme, BuildSchemeChoice(model)));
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

    babylon::ui::Choice BuildStyleChoice(const char* pText, bool bModern, bool bEnabled)
    {
        return babylon::ui::Choice{
            JonesUiText_Get(pText), std::string(),
            { kJonesControlsModernText, JonesUiText_Get(kJonesControlsClassicText) }, bEnabled,
            bModern ? 0u : 1u };
    }

#ifdef J3D_QOL_IMPROVEMENTS
    bool IsModernDefaultScheme(const JonesControlsConfig& config, std::size_t selected)
    {
        return selected == kModernScheme
            && selected < JonesControlSchemes_GetNumDefaultSchemes()
            && selected < config.numSchemes;
    }

    bool StyleRowsEnabled(void)
    {
        std::string profile = J3D_QOL_VALUE("enhanced", "retail");
        if ( StdBabylonContext* pContext = stdBabylon_GetContext() )
        {
            if ( pContext->pCvars )
            {
                const std::optional<std::string> value =
                    pContext->pCvars->getString("game.profile");
                if ( value.has_value() )
                {
                    profile = *value;
                }
            }
        }
        return profile != "retail";
    }

    void SetStyleChoice(babylon::ui::Ui& ui, babylon::ui::ScreenId screenId,
        std::size_t index, const char* pText, bool bModern, bool bEnabled)
    {
        // Replace through a Label first so setWidget starts from the new selected value instead
        // of keeping the old same-kind local choice.
        static_cast<void>(ui.setWidget(screenId, index, babylon::ui::Label{}));
        static_cast<void>(ui.setWidget(screenId, index,
            BuildStyleChoice(pText, bModern, bEnabled)));
    }
#endif
}

namespace JonesUiControlsInternal
{
    babylon::ui::Screen BuildMainScreen(const JonesUiControlsModel& model)
    {
        const JonesControlsConfig& config = model.working;
        const std::size_t selected = model.selected;
        babylon::ui::Screen screen;
        screen.title = ResolveLabel("JONES_STR_CTRL_OPTS", kJonesControlsFallbackTitle);

        const bool bCustom = IsCustomScheme(config, selected);

        screen.widgets.emplace_back(BuildSchemeChoice(model));
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get(kJonesControlsNewText), kJonesControlsActionNew, true });
        screen.widgets.emplace_back(babylon::ui::Button{
            JonesUiText_Get(kJonesControlsDeleteText), kJonesControlsActionDelete, bCustom });
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiText_Get(kJonesControlsMouseText), std::string(), true, model.bMouse });
        screen.widgets.emplace_back(babylon::ui::Toggle{
            JonesUiText_Get(kJonesControlsRumbleText), std::string(), true, model.bRumble });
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
    screen.widgets.emplace_back(BuildSchemeChoice(model));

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
    const bool bInvertEnabled = true;
#else
    const bool bStyleEnabled = false;
    const bool bInvertEnabled = false;
#endif
    layout.keyboardStyle = screen.widgets.size();
    screen.widgets.emplace_back(BuildStyleChoice(kJonesControlsKeyboardStyleText,
        model.bKeyboardModern, bStyleEnabled));

    // Added: the mouse look invert rows sit under the keyboard and mouse style. They are QOL
    // options, disabled in a non-QOL build like the style rows and never locked in Retail.
    layout.invertMouseY = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Toggle{
        JonesUiText_Get(kJonesControlsInvertMouseYText), std::string(), bInvertEnabled,
        model.bInvertMouseY });

    layout.invertMouseX = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Toggle{
        JonesUiText_Get(kJonesControlsInvertMouseXText), std::string(), bInvertEnabled,
        model.bInvertMouseX });

    layout.gamepadStyle = screen.widgets.size();
    screen.widgets.emplace_back(BuildStyleChoice(kJonesControlsGamepadStyleText,
        model.bGamepadModern, bStyleEnabled));

    // Added: the right stick camera invert rows sit under the gamepad style. They are QOL
    // options, disabled in a non-QOL build like the style rows and never locked in Retail.
    layout.invertY = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Toggle{
        JonesUiText_Get(kJonesControlsInvertYText), std::string(), bInvertEnabled,
        model.bInvertY });

    layout.invertX = screen.widgets.size();
    screen.widgets.emplace_back(babylon::ui::Toggle{
        JonesUiText_Get(kJonesControlsInvertXText), std::string(), bInvertEnabled,
        model.bInvertX });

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
                if ( RowForSchemeIndex(model, model.selected) == kNoScheme )
                {
                    const std::size_t defaultIndex = DefaultSchemeIndexInternal();
                    model.selected = defaultIndex < model.working.numSchemes
                        ? defaultIndex : 0;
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
            const std::string schemeLabel = SchemeLabel(model.working, model.selected);
            if ( !AskResetScheme(ui, pPainter, schemeLabel.c_str()) )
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

#ifdef J3D_QOL_IMPROVEMENTS
            // Added: resetting the built-in Modern scheme also moves both style rows to Modern;
            // the change is still stored only on Apply.
            if ( IsModernDefaultScheme(model.working, model.selected)
                && layout.keyboardStyle != babylon::ui::kNoWidget
                && layout.gamepadStyle != babylon::ui::kNoWidget
                && StyleRowsEnabled() )
            {
                model.bKeyboardModern = true;
                model.bGamepadModern  = true;
                SetStyleChoice(ui, screenId, layout.keyboardStyle,
                    kJonesControlsKeyboardStyleText, true, true);
                SetStyleChoice(ui, screenId, layout.gamepadStyle,
                    kJonesControlsGamepadStyleText, true, true);
            }
#endif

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

void JonesUiControls_ReadValues(babylon::ui::Ui& ui, babylon::ui::ScreenId screen,
    const JonesUiControlsLayout& layout, JonesUiControlsModel& model)
{
    std::size_t row = 0;
    if ( layout.scheme != babylon::ui::kNoWidget
        && ReadChoice(ui, screen, layout.scheme, row) )
    {
        const std::size_t selected = SchemeIndexAtRow(model, row);
        if ( selected != kNoScheme )
        {
            const bool bSchemeChanged = selected != model.selected;
            model.selected = selected;
            model.working.selectedShemeIdx = (int)model.selected;
#ifdef J3D_QOL_IMPROVEMENTS
            // Added: picking the built-in Modern scheme moves the keyboard and mouse style row to
            // Modern at once, so the player sees it and can still change it back before Apply.
            if ( bSchemeChanged && IsModernDefaultScheme(model.working, model.selected)
                && layout.keyboardStyle != babylon::ui::kNoWidget
                && !model.bKeyboardModern && StyleRowsEnabled() )
            {
                model.bKeyboardModern = true;
                SetStyleChoice(ui, screen, layout.keyboardStyle,
                    kJonesControlsKeyboardStyleText, true, true);
            }
#endif
        }
    }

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

    if ( layout.invertMouseY != babylon::ui::kNoWidget )
    {
        static_cast<void>(ReadToggle(ui, screen, layout.invertMouseY, model.bInvertMouseY));
    }
    if ( layout.invertMouseX != babylon::ui::kNoWidget )
    {
        static_cast<void>(ReadToggle(ui, screen, layout.invertMouseX, model.bInvertMouseX));
    }

    if ( layout.invertY != babylon::ui::kNoWidget )
    {
        static_cast<void>(ReadToggle(ui, screen, layout.invertY, model.bInvertY));
    }
    if ( layout.invertX != babylon::ui::kNoWidget )
    {
        static_cast<void>(ReadToggle(ui, screen, layout.invertX, model.bInvertX));
    }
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
    const babylon::ui::Screen screen = BuildMainScreen(model);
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
