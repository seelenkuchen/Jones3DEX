// Added: the weapon wheel's healing item choice on the pad. It follows the assigned slots'
// active state, mutes the pad's health binding while a pad-opened wheel is open, steps the
// choice on each new press and frees the binding again. The keyboard H key and a keyboard-opened
// wheel are untouched.
#ifndef JONES3D_DISPLAY_JONESHEALTHCHOICEGAME_H
#define JONES3D_DISPLAY_JONESHEALTHCHOICEGAME_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: returns to the start: unmutes the pad's health binding, sets the choice inactive and
// makes a button still held wait for a release. Called from every reset path of the weapon
// wheel.
void JonesHealthChoiceGame_Reset(void);

// Added: runs one rendered frame, right after JonesWeaponSlotsGame_UpdateFrame. Sets the choice
// active with the slots' active state (always inactive when the QOL improvements are off). While
// a pad-opened wheel is open in an allowed and focused state it mutes the pad binding of
// SITHCONTROL_HEALTH and steps the choice on each new press, using the D-pad display's owned
// test. Once muted, the binding stays muted until the button reads released once, also in
// refused states; only reset and inactive frames unmute while it is held. The keyboard key H and
// the keyboard-opened wheel are left alone.
void JonesHealthChoiceGame_UpdateFrame(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHEALTHCHOICEGAME_H
