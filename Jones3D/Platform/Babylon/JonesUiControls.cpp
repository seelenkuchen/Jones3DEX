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
#include <sith/Engine/sithModernCamera.h>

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
    // Added: the default scheme for a new install follows the control style.
    std::size_t DefaultSchemeIndexInternal(void)
    {
        return JonesControlSchemes_GetDefaultSchemeIndex();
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
}

namespace
{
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

        // The original presets are hidden from the picker, so fall back to the style default.
        const std::size_t defaultIndex = DefaultSchemeIndexInternal();
        return defaultIndex < config.numSchemes ? defaultIndex : 0;
    }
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
    model.openedScheme = model.selected;
    model.working.selectedShemeIdx = (int)model.selected;
    // Added: the same Enhanced first-run default as JonesControl_Startup reads, so the row shows
    // the value the game actually starts with. An existing value wins.
    model.bMouse   = stdConfig_Contains(JONESCONTROL_CFG_CONTROLS_MOUSE)
        ? stdConfig_GetBool(JONESCONTROL_CFG_CONTROLS_MOUSE, false)
        : J3D_QOL_VALUE(true, false);
    model.bRumble  = stdControl_IsRumbleEnabled();
    model.bInvertX = sithModernCamera_GetInvertX();
    model.bInvertY = sithModernCamera_GetInvertY();
    model.bInvertMouseX = sithModernCamera_GetInvertMouseX();
    model.bInvertMouseY = sithModernCamera_GetInvertMouseY();
    model.bKeyboardModern = sithControl_IsModernKeyboardStyle();
    model.bGamepadModern  = sithControl_IsModernGamepadStyle();
    return true;
}

void JonesUiControls_FreeModel(JonesUiControlsModel& model)
{
    jonesConfig_FreeControlConfigEntry(&model.working);
    model.deleteFiles.clear();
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
    // Added: the invert rows write their keys only when the row changed, so a missing key stays
    // absent until the player changes it.
    const bool bInvertXChanged = model.bInvertX != sithModernCamera_GetInvertX();
    const bool bInvertYChanged = model.bInvertY != sithModernCamera_GetInvertY();
    const bool bInvertMouseXChanged = model.bInvertMouseX != sithModernCamera_GetInvertMouseX();
    const bool bInvertMouseYChanged = model.bInvertMouseY != sithModernCamera_GetInvertMouseY();
#endif
    sithModernCamera_SetInvertStick(model.bInvertX, model.bInvertY);
    sithModernCamera_SetInvertMouse(model.bInvertMouseX, model.bInvertMouseY);
#ifdef J3D_QOL_IMPROVEMENTS
    if ( bInvertXChanged )
    {
        static_cast<void>(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAX,
            model.bInvertX));
    }
    if ( bInvertYChanged )
    {
        static_cast<void>(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTCAMERAY,
            model.bInvertY));
    }
    if ( bInvertMouseXChanged )
    {
        static_cast<void>(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEX,
            model.bInvertMouseX));
    }
    if ( bInvertMouseYChanged )
    {
        static_cast<void>(stdConfig_SetBool(JONESCONTROL_CFG_ENGINE_INPUT_INVERTMOUSEY,
            model.bInvertMouseY));
    }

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
        // Added: re-evaluate the missing-key Default to Run default only while the key is absent.
        if ( !stdConfig_HasStarted()
            || !stdConfig_Contains(SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN) )
        {
            sithControl_ApplyDefaultRunOption(true);
        }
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

bool JonesUiControls_InsertScheme(JonesControlsConfig& config,
    const JonesControlsScheme& scheme, std::size_t& selected)
{
    return InsertSchemeAt(config, scheme, selected);
}

std::size_t JonesUiControls_DefaultSchemeIndex(void)
{
    return JonesControlSchemes_GetDefaultSchemeIndex();
}
