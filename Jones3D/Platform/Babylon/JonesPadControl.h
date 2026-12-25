// Added: shared pad-control queries for the Babylon input readers. It answers whether one game
// control is held on a pad from the live InputState, using the same buttons, D-pad directions,
// axes, dead zones, polarities and thresholds as the game's joystick bindings.
#ifndef JONES3D_PLATFORM_BABYLON_JONESPADCONTROL_H
#define JONES3D_PLATFORM_BABYLON_JONESPADCONTROL_H
#ifndef __cplusplus
#error "JonesPadControl.h is C++ only: it names babylon::input and platform types."
#endif

#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>

#include <sith/Devices/sithControl.h>

#include <cstddef>

// True when any joystick control bound to keyId (a button, a POV direction or an axis with its
// polarity) is held on gamepad at joystick slot joyNum.
bool JonesPadControl_IsHeld(const babylon::input::InputState& rInput,
    babylon::platform::GamepadId gamepad, std::size_t joyNum, SithControlFunction keyId);

#endif // JONES3D_PLATFORM_BABYLON_JONESPADCONTROL_H
