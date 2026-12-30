// Added: the Health key's keyboard mute while the Health key part of the weapon wheel owns it.
// The keyboard HEALTH binding is muted while the Health key part is active and the wheel is
// base-allowed, so a press opens the wheel or taps through the queue instead of healing at
// once. When the mute ends while the key is still down it stays muted until the key was
// released once, so a held key cannot heal in the middle of a state change.
#ifndef JONES3D_DISPLAY_JONESHEALTHKEYMUTE_H
#define JONES3D_DISPLAY_JONESHEALTHKEYMUTE_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

typedef struct sJonesHealthKeyMute
{
    bool bMuted;
    bool bWasKeyHeld;
} JonesHealthKeyMute;

// Added: restores the keyboard HEALTH binding and forgets the mute state. Called from every
// reset path of the weapon wheel.
void JonesHealthKeyMute_Reset(JonesHealthKeyMute* pState);

// Added: advances one rendered frame. bHealthKeyPartActive is the Health key part's
// availability and bBaseAllowed the wheel's base allowed state; bKeyHeld is the raw keyboard
// health key. Returns the resulting mute state and applies it to the keyboard HEALTH binding.
bool JonesHealthKeyMute_Update(JonesHealthKeyMute* pState, bool bHealthKeyPartActive,
    bool bBaseAllowed, bool bKeyHeld);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHEALTHKEYMUTE_H
