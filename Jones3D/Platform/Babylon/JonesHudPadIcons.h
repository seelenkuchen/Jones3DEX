// Added: the Xelu icon set name for the last used gamepad family, shared by the HUD widgets.
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_PAD_ICONS_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_PAD_ICONS_H
#ifndef __cplusplus
#error "JonesHudPadIcons.h is C++ only: it names babylon::input types."
#endif

#include <babylon/input/InputState.h>

// Returns "ps5", "switch", "steamdeck" or "xbox" for the device's gamepad family. A pad SDL
// could not identify uses the Xbox set.
const char* JonesHudPadIcons_GetSet(const babylon::input::LastDevice& device);

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_PAD_ICONS_H
