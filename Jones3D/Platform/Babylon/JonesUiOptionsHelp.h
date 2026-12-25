// Added: the row help texts of the tabbed Options screen; see JonesUiOptions.cpp.
#ifndef JONES3D_PLATFORM_BABYLON_JONESUIOPTIONSHELP_H
#define JONES3D_PLATFORM_BABYLON_JONESUIOPTIONSHELP_H
#ifndef __cplusplus
#error "JonesUiOptionsHelp.h is C++ only: it names babylon::ui types."
#endif

#include <Jones3D/Platform/Babylon/JonesUiControls.h>
#include <Jones3D/Platform/Babylon/JonesUiDisplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiGameplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiSoundSettings.h>

#include <babylon/ui/Screen.h>

#include <cstddef>

// Fills screen.help for each tab's rows in the tabbed Options screen.
void JonesUiOptionsHelp_Gameplay(babylon::ui::Screen& screen,
    const JonesUiGameplayLayout& layout);
void JonesUiOptionsHelp_Controls(babylon::ui::Screen& screen,
    const JonesUiControlsLayout& layout);
void JonesUiOptionsHelp_Display(babylon::ui::Screen& screen,
    const JonesUiDisplayLayout& layout);
void JonesUiOptionsHelp_Sound(babylon::ui::Screen& screen,
    const JonesUiSoundLayout& layout);
void JonesUiOptionsHelp_GameData(babylon::ui::Screen& screen, std::size_t runSetup,
    std::size_t ok, bool bLevelRunning);

#endif // JONES3D_PLATFORM_BABYLON_JONESUIOPTIONSHELP_H
