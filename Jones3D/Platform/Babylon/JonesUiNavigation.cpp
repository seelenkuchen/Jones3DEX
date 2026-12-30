// Added: the Babylon column's menu navigation map: hover focus in both profiles, and W/S/A/D as
// the second direction keys in the Modern keyboard style. Retail keeps the Classic style and so
// never gets WASD.
#include <Jones3D/Platform/Babylon/JonesUiNavigation.h>

#include <sith/Devices/sithControl.h>

#include <babylon/platform/Keys.h>
#include <babylon/ui/Ui.h>

babylon::ui::NavigationMap JonesUiNavigation_CreateMap(bool bModernKeyboard)
{
    babylon::ui::NavigationMap navigation;
    navigation.hoverFocuses = true;

    if ( bModernKeyboard )
    {
        navigation.altUp    = babylon::platform::Key::W;
        navigation.altDown  = babylon::platform::Key::S;
        navigation.altLeft  = babylon::platform::Key::A;
        navigation.altRight = babylon::platform::Key::D;
    }

    return navigation;
}

babylon::ui::NavigationMap JonesUiNavigation_CurrentMap(void)
{
    return JonesUiNavigation_CreateMap(sithControl_IsModernKeyboardStyle());
}

bool JonesUiNavigation_Apply(babylon::ui::Ui& ui)
{
    return ui.setNavigation(JonesUiNavigation_CurrentMap());
}

bool JonesUiNavigation_ApplyStyle(babylon::ui::Ui& ui, bool bModernKeyboard)
{
    return ui.setNavigation(JonesUiNavigation_CreateMap(bModernKeyboard));
}
