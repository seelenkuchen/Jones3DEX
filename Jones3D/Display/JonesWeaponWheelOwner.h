// Added: which device owns one weapon wheel press. A machine can have three openers: the pad's
// draw control, the keyboard's Q and the keyboard's Health key. The opener whose press began
// first owns the wheel until its key is released, and the other openers are ignored meanwhile
// (and must be released before they can start a press). Pure: the game layer supplies the live
// held and active states and acts on the result.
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
    JONESWEAPONWHEELDEVICE_HEALTHKEY,
} JonesWeaponWheelDevice;

typedef struct sJonesWeaponWheelOwnerState
{
    JonesWeaponWheelDevice owner;
    bool                   bPadWasHeld;
    bool                   bKeyWasHeld;
    bool                   bHealthKeyWasHeld;
} JonesWeaponWheelOwnerState;

// Added: true when the owner is a keyboard key opener (Q or the Health key), not the pad.
bool JonesWeaponWheelOwner_IsKeyboardKey(JonesWeaponWheelDevice device);

// Added: what the owning device's part and raw held state say this frame.
typedef struct sJonesWeaponWheelOwnerFlags
{
    bool bPadActive;
    bool bKeyActive;
    bool bHealthKeyActive;
    bool bKeyboardKeyActive;
    bool bHeld;
} JonesWeaponWheelOwnerFlags;

// Added: resolves the owner's active part and held state from the parts and raw held states.
void JonesWeaponWheelOwner_Resolve(JonesWeaponWheelDevice owner,
    bool bPadActive, bool bKeyActive, bool bHealthActive,
    bool bPadHeld, bool bKeyHeld, bool bHealthHeld,
    JonesWeaponWheelOwnerFlags* pFlags);

// Added: returns to no owner and forgets the held history, so a button still held on the next
// frame counts as a new press; the state machine's own reset keeps it from acting until it is
// released.
void JonesWeaponWheelOwner_Reset(JonesWeaponWheelOwnerState* pState);

// Added: advances one rendered frame. bPadActive/bKeyActive/bHealthActive say whether each part
// is active; bPadHeld/bKeyHeld/bHealthHeld are the raw held states. Returns the device that owns
// the wheel this frame: the previous owner on the frame its button is released (so the state
// machine sees the release) or its part becomes inactive, or the device whose fresh press
// begins this frame, or NONE. pbDisconnected (may be NULL) is set true when the previous owner's
// part became inactive this frame; the game closes without a pick then. Updates the history;
// NULL pState returns NONE.
JonesWeaponWheelDevice JonesWeaponWheelOwner_Update(JonesWeaponWheelOwnerState* pState,
    bool bPadActive, bool bKeyActive, bool bHealthActive,
    bool bPadHeld, bool bKeyHeld, bool bHealthHeld, bool* pbDisconnected);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELOWNER_H
