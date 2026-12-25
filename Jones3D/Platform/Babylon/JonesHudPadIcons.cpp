// Added: the Xelu icon set name for the last used gamepad family; see JonesHudPadIcons.h.
#include <Jones3D/Platform/Babylon/JonesHudPadIcons.h>

const char* JonesHudPadIcons_GetSet(const babylon::input::LastDevice& device)
{
    switch ( device.gamepadType )
    {
        case babylon::platform::GamepadType::PlayStation: return "ps5";
        case babylon::platform::GamepadType::Nintendo:    return "switch";
        case babylon::platform::GamepadType::SteamDeck:   return "steamdeck";
        default:                                          return "xbox";
    }
}
