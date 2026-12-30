// Added: shared keyboard-control queries for the Babylon input readers. It answers whether any
// keyboard key bound to one game control is held from the live InputState, using the same
// engine-key to Babylon-key translation the game uses for keyboard ids.
#ifndef JONES3D_PLATFORM_BABYLON_JONESKEYBOARDCONTROL_H
#define JONES3D_PLATFORM_BABYLON_JONESKEYBOARDCONTROL_H
#ifndef __cplusplus
#error "JonesKeyboardControl.h is C++ only: it names babylon::input types."
#endif

#include <babylon/input/InputState.h>

#include <sith/Devices/sithControl.h>

// True when any keyboard key bound to keyId (a STDKEY_* id, not a joystick binding) is held.
bool JonesKeyboardControl_IsHeld(const babylon::input::InputState& rInput,
    SithControlFunction keyId);

#endif // JONES3D_PLATFORM_BABYLON_JONESKEYBOARDCONTROL_H
