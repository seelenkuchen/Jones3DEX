// Added: the labels, action and control names, and messages of the Controls screens.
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
#include <Jones3D/Platform/Babylon/JonesUiControlsInternal.h>

using namespace JonesUiControlsInternal;

namespace JonesUiControlsInternal
{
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
}

void JonesUiControls_ShowControlMessage(const std::string& text)
{
    ShowMessage(text);
}
