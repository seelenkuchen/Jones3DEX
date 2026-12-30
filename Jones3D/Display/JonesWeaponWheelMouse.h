// Added: the mouse actions beside the keyboard weapon wheel: the wheel notches that switch
// between the weapon page and the healing page with a 150 ms lock, and the right mouse button
// that sets the marked healing item and mutes the mouse TARGETLOCK binding. Pure state plus the
// one sithControl mute call; the game layer reads the input and offers the page actions.
#ifndef JONES3D_DISPLAY_JONESWEAPONWHEELMOUSE_H
#define JONES3D_DISPLAY_JONESWEAPONWHEELMOUSE_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesWeaponWheelOwner.h>
#include <stdbool.h>
#include <stdint.h>

J3D_EXTERN_C_START

#define JONESWEAPONWHEELMOUSE_PAGE_LOCK_MS 150u

typedef struct sJonesWeaponWheelMouse
{
    bool     bHavePageSwitch;
    uint32_t msecLastPageSwitch;
    bool     bWasButtonHeld;
    bool     bWasWheelOpen;
    bool     bAwaitInitialRelease;
    bool     bTargetLockMuted;
} JonesWeaponWheelMouse;

// Added: restores the mouse TARGETLOCK binding, forgets the page lock and treats a held right
// button as needing a release once. Called from every reset path of the weapon wheel.
void JonesWeaponWheelMouse_Reset(JonesWeaponWheelMouse* pState);

// Added: the weapon wheel's page for this frame and the keyboard page actions it produces.
typedef struct sJonesWeaponWheelPageState
{
    bool bOtherPage; // the healing page is shown and the weapon places are hidden
    bool bShowPage;  // show the healing page with nothing marked
    bool bBackPage;  // go back to the weapon page
} JonesWeaponWheelPageState;

// Added: advances the wheel notch rule and the page target for one rendered frame. While a
// keyboard-opened wheel is open, one or more notches in any direction switch the page once;
// further notches in the next 150 ms of real time are ignored. The Health key opens on the
// healing page and Q on the weapon page; the pad keeps its own page state. Returns true on the
// frame the page switches.
bool JonesWeaponWheelMouse_UpdatePage(JonesWeaponWheelMouse* pState, uint32_t msecNow,
    JonesWeaponWheelDevice owner, bool bPadActive, bool bKeyActive, bool bHealthActive,
    bool bOwnerHeld, bool bOwnerDisconnected, bool bWasOpen, bool bPageWasShown,
    int pageSteps, JonesWeaponWheelPageState* pOut);

// Added: advances the right mouse button for one rendered frame. bKeyboardWheelOpen is true
// while a keyboard-opened wheel is open and bHealingPage whether the healing page is shown.
// Mutes the mouse TARGETLOCK binding while that wheel is open and until the button is released;
// a button already held when the wheel opened keeps the running target lock until released once.
// Returns true on a new press on the healing page, which sets or clears the marked item.
bool JonesWeaponWheelMouse_UpdateButton(JonesWeaponWheelMouse* pState,
    bool bKeyboardWheelOpen, bool bHealingPage, bool bButtonHeld);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELMOUSE_H
