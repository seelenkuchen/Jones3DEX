// Added: private declarations shared by the split JonesUiControls translation units.
#pragma once

#include <Jones3D/Platform/Babylon/JonesUiControls.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Screen.h>
#include <babylon/ui/Types.h>
#include <babylon/ui/Ui.h>
#include <babylon/ui/Widget.h>

#include <cstddef>
#include <string>
#include <vector>

namespace JonesUiControlsInternal
{
    inline constexpr int kJonesDialogOk     = 1;
    inline constexpr int kJonesDialogCancel = 2;

    // Added: the original dialog captions came from the dialog resources, which hold no JONES_STR
    // key. The English text is used until one exists.
    inline constexpr const char* kJonesControlsSchemeText     = "Scheme";            // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsNewText        = "New";               // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsDeleteText     = "Delete";            // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsMouseText      = "Mouse camera";      // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsKeyboardStyleText = "Keyboard & mouse style"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsGamepadStyleText  = "Gamepad style";  // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsModernText     = "Modern";            // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsClassicText    = "Classic";           // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsInvertYText    = "Invert Y axis";     // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsInvertXText    = "Invert X axis";     // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsInvertMouseYText = "Invert mouse Y axis"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsInvertMouseXText = "Invert mouse X axis"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsRumbleText     = "Rumble";            // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsResetText      = "Reset to defaults"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsResetQuestionText =
        "Restore the default bindings of \"%s\"?"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsNameText       = "Name";              // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsAddText        = "Add binding";       // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsRemoveText     = "Remove";            // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsOkText         = "OK";
    inline constexpr const char* kJonesControlsFallbackTitle  = "Control Options";   // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsControllerText = "Controller";        // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsKeyboardText   = "Keyboard & Mouse";  // TODO: [COMPAT]

    // Added: English fallbacks for the original messages, used only when no game string table is
    // loaded (a unit test or the startup before the strings open).
    inline constexpr const char* kJonesControlsNoSchemeText =
        "Please enter a name."; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsInvalidFileText =
        "The name \"%s\" is not a valid file name."; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsDuplicateText =
        "A scheme with that name already exists."; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsNoMappingText =
        "The following actions have no keys assigned:"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsExceedText =
        "The action %s already has the maximum number of keys."; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsSameMapText =
        "is already assigned to"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsNewMapText =
        "%s is already assigned."; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsFromText = "From: %s"; // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsToText   = "To: %s";   // TODO: [COMPAT]
    inline constexpr const char* kJonesControlsNoMemText =
        "Not enough memory for the control scheme."; // TODO: [COMPAT]

    int Identity(babylon::ui::ResultCode code);

    std::string ResolveLabel(const char* pKey, const char* pFallback);
    std::string FormatLabel(const std::string& format, const std::string& argument);
    void ShowMessage(const std::string& text);

    std::string ControlName(std::size_t controlId);
    std::string ActionName(JonesControlActions action);
    std::string CapActionName(JonesControlActions action);

    std::vector<babylon::ui::ListItem> BuildActionItems(const JonesControlsScheme& scheme);

    babylon::ui::Screen BuildMainScreen(const JonesControlsConfig& config, std::size_t selected,
        bool bMouse, bool bRumble);
    bool RunNameScreen(babylon::ui::Ui& ui, babylon::ui::Painter* pPainter,
        const JonesControlsConfig& config, std::string& name);

    bool InsertSchemeAt(JonesControlsConfig& config, const JonesControlsScheme& scheme,
        std::size_t& selected);
    bool DeleteSchemeAt(JonesControlsConfig& config, std::size_t index,
        std::vector<std::string>& files);
    std::size_t DefaultSchemeIndexInternal(void);
}
