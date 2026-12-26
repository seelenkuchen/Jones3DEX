// Added: the weapon wheel's two assigned weapon slots on the pad's previous and next weapon
// buttons. Assigning and using live here; the slots themselves are pure sith state and the
// save trailer stores them. Active only while the wheel's pad part is active.
#ifndef JONES3D_DISPLAY_JONESWEAPONSLOTSGAME_H
#define JONES3D_DISPLAY_JONESWEAPONSLOTSGAME_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: the pad presses for one rendered frame, read like the wheel's input reader.
typedef struct sJonesWeaponSlotsInput
{
    bool bLeftHeld;    // the pad button bound to previous weapon
    bool bRightHeld;   // the pad button bound to next weapon
    bool bHealthHeld;  // the pad button bound to health
    bool bLighterHeld; // the pad button bound to lighter toggle
    bool bFocused;     // the game window's focus
} JonesWeaponSlotsInput;

// Added: reads the live pad through the platform column. Null has no pad and reports released
// and focused; Babylon reads the InputState controls bound to SITHCONTROL_PREVWEAPON,
// SITHCONTROL_NEXTWEAPON, SITHCONTROL_HEALTH and SITHCONTROL_LIGHTERTOGGLE.
void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut);

// Added: returns to the start: clears the press state and the waiting select press, and unmutes
// both pad bindings. Called from every reset path of the weapon wheel.
void JonesWeaponSlotsGame_Reset(void);

// Added: runs one rendered frame, beside JonesWeaponWheelGame_UpdateFrame. While active it mutes
// both pad bindings (previous and next weapon never act as themselves), assigns the marked wheel
// weapon on a press edge while the wheel is open, and on a press edge while closed draws the
// assigned weapon or, when it is already in hand, puts it away through the weapon toggle. Inactive
// frames leave the bindings and control reads as they were.
void JonesWeaponSlotsGame_UpdateFrame(void);

// Added: true while the pad feature applies: the weapon wheel setting is on, the gamepad style
// is Modern, the fixed tick is on and a pad is connected.
bool JonesWeaponSlotsGame_IsActive(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONSLOTSGAME_H
