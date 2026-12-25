// Added: which device owns one weapon wheel press. A machine with a pad and a keyboard has two
// draw controls; the device whose press began first owns the wheel until its button is released,
// and the other device is ignored meanwhile (and must be released before it can start a press).
// Pure: the game layer supplies the live held and active states and acts on the result.
#ifndef JONES3D_DISPLAY_JONESWEAPONWHEELOWNER_H
#define JONES3D_DISPLAY_JONESWEAPONWHEELOWNER_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

typedef enum eJonesWeaponWheelDevice
{
    JONESWEAPONWHEELDEVICE_NONE = 0,
    JONESWEAPONWHEELDEVICE_PAD,
    JONESWEAPONWHEELDEVICE_KEYBOARD,
} JonesWeaponWheelDevice;

typedef struct sJonesWeaponWheelOwnerState
{
    JonesWeaponWheelDevice owner;
    bool                   bPadWasHeld;
    bool                   bKeyWasHeld;
} JonesWeaponWheelOwnerState;

// Added: returns to no owner and forgets the held history, so a button still held on the next
// frame counts as a new press; the state machine's own reset keeps it from acting until it is
// released.
void JonesWeaponWheelOwner_Reset(JonesWeaponWheelOwnerState* pState);

// Added: advances one rendered frame. bPadActive/bKeyActive say whether each part is active;
// bPadHeld/bKeyHeld are the raw held states. Returns the device that owns the wheel this frame:
// the previous owner on the frame its button is released (so the state machine sees the release)
// or its part becomes inactive, or the device whose fresh press begins this frame, or NONE.
// pbDisconnected (may be NULL) is set true when the previous owner's part became inactive this
// frame; the game closes without a pick then. Updates the history; NULL pState returns NONE.
JonesWeaponWheelDevice JonesWeaponWheelOwner_Update(JonesWeaponWheelOwnerState* pState,
    bool bPadActive, bool bKeyActive, bool bPadHeld, bool bKeyHeld, bool* pbDisconnected);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELOWNER_H
