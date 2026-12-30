// Added: the Babylon column's menu navigation map; see JonesUiNavigation.cpp.
#ifndef JONES3D_PLATFORM_BABYLON_JONESUINAVIGATION_H
#define JONES3D_PLATFORM_BABYLON_JONESUINAVIGATION_H
#ifndef __cplusplus
#error "JonesUiNavigation.h is C++ only: it names babylon::ui types."
#endif

#include <babylon/ui/Navigation.h>

namespace babylon::ui
{
    class Ui;
}

// Builds the menu navigation map: hover focus on for both profiles, and W/S/A/D as the second
// direction keys when the Modern keyboard style is active. Retail is always Classic, so it never
// gets WASD. The Mouse support is presentation and stays on in both profiles.
babylon::ui::NavigationMap JonesUiNavigation_CreateMap(bool bModernKeyboard);

// The map for the current control style (sithControl_IsModernKeyboardStyle).
babylon::ui::NavigationMap JonesUiNavigation_CurrentMap(void);

// Installs the map for the current control style on ui. Returns ui.setNavigation's result.
bool JonesUiNavigation_Apply(babylon::ui::Ui& ui);

// Installs the map for an explicit keyboard style on ui. Options uses it while its Controls
// model has changed the keyboard style but has not applied it yet. Returns ui.setNavigation's
// result.
bool JonesUiNavigation_ApplyStyle(babylon::ui::Ui& ui, bool bModernKeyboard);

#endif // JONES3D_PLATFORM_BABYLON_JONESUINAVIGATION_H
