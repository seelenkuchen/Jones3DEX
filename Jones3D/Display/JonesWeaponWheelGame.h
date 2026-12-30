// Added: the weapon wheel's connection to the game (E1 slice 1). On each rendered frame it
// gathers the pad input, the live player's twelve places and the allowed state, runs
// JonesWeaponWheel and acts: mutes the pad's draw/holster button while active, queues one key
// press, holds the left-stick movement while open and asks the fixed tick for a quarter-speed
// frame. The drawing slice reads the state machine through JonesWeaponWheelGame_GetState.
#ifndef JONES3D_DISPLAY_JONESWEAPONWHEELGAME_H
#define JONES3D_DISPLAY_JONESWEAPONWHEELGAME_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelCount.h>
#include <stdbool.h>

J3D_EXTERN_C_START

#define JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEEL             "gameplay.weaponWheel"
#define JONESWEAPONWHEEL_CFG_GAMEPLAY_WEAPONWHEELSLOWMOTION   "gameplay.weaponWheelSlowMotion"

// Added: reads the two gameplay.weaponWheel keys once at startup. Enhanced defaults both on;
// QOL-off and Retail builds are locked off. A missing key is not written. Called from
// JonesHud_Open like the other Enhanced gameplay keys.
void JonesWeaponWheelGame_LoadConfig(void);

// Added: the settings for the Options rows that come later. The setter changes the running
// value and, once stdConfig has started, writes its key only when the value actually changes.
bool JonesWeaponWheelGame_IsEnabled(void);
void JonesWeaponWheelGame_SetEnabled(bool bEnabled);
bool JonesWeaponWheelGame_IsSlowMotionEnabled(void);
void JonesWeaponWheelGame_SetSlowMotionEnabled(bool bEnabled);

// Added: runs one rendered frame. Called by JonesMain_ProcessGame once per rendered frame
// before JonesFixedTick_BeginFrame. The pad part is active when the wheel setting is on, the
// gamepad style is Modern, the fixed tick is on and a gamepad is connected; the Q keyboard part
// when the setting is on, the keyboard style is Modern, the fixed tick is on and no action is
// bound to Q; the Health key part when the setting is on, the keyboard style is Modern and the
// fixed tick is on. Inactive frames leave the pad's draw/holster key and the Health key
// unmuted and the movement axes released and clear any pending action. The opener that begins
// a press owns the wheel until its key is released; the other openers are ignored meanwhile and
// only the owner points it (the pad's left stick or the keyboard's mouse pointer). The Health
// key opens on the healing page after 200 ms; a tap queues HEALTH, a release on the healing
// page uses the marked item and a release after switching to the weapon page picks the weapon.
// A pad-opened wheel holds the left stick's X and Y axes of every joystick slot at zero while
// open and asks the fixed tick for a 0.25 time scale when the slow-motion setting is on; the
// right stick stays free for the camera. When a pad wheel closes normally with the stick still
// pushed (length at least 0.3), the movement hold stays on until the stick has been below 0.3
// once or 400 ms of real time have passed, whichever comes first; that post-close hold never
// requests slow motion. A keyboard-opened wheel holds the camera look inputs while open and for
// 100 ms of real time after a normal close, and a short tap of Q draws or holsters like the pad.
// A reset, focus loss, menu, cutscene, a disallowed state or the feature becoming inactive
// releases both holds at once.
void JonesWeaponWheelGame_UpdateFrame(void);

// Added: returns to the start: closes the wheel, drops a pending pick or tap, clears every
// device mute, the movement hold, the look hold and any post-close holds, resets the virtual
// pointer and the input reader's unread mouse and wheel travel, resets the assigned slots' and
// healing page's press state and waits for the buttons to be released once. Called where the
// D-pad display is reset and at shutdown.
void JonesWeaponWheelGame_Reset(void);

// Added: the state machine state for the drawing slice.
const JonesWeaponWheelState* JonesWeaponWheelGame_GetState(void);

// Added: true when any part of the wheel is available for this player: the pad part (setting
// on, Modern gamepad style, fixed tick on, a connected gamepad), the Q keyboard part (setting
// on, Modern keyboard style, fixed tick on, no action bound to Q) or the Health key part. The
// drawing widget asks this to make its images ahead.
bool JonesWeaponWheelGame_IsActive(void);

// Added: true when the Health key part applies: the setting is on, the keyboard style is Modern
// and the fixed tick is on. It does not need Q to be unbound. The healing item choice follows it.
bool JonesWeaponWheelGame_IsHealthKeyActive(void);

// Added: true when the Q keyboard part applies: the setting is on, the keyboard style is Modern,
// the fixed tick is on and no action is bound to Q. The weapon page's Q badge follows it.
bool JonesWeaponWheelGame_IsKeyboardActive(void);

// Added: true when only the pad part is available: the wheel setting is on, the gamepad style
// is Modern, the fixed tick is on and a gamepad is connected. The D-pad slots, the D-pad
// display, the slot hint and the assigned-place icons follow this part, not the keyboard.
bool JonesWeaponWheelGame_IsPadActive(void);

// Added: true while the open wheel was opened by the pad; false when it was opened by the
// keyboard, when it is closed or after a reset. The healing item choice follows the pad only.
bool JonesWeaponWheelGame_IsOpenedByPad(void);

// Added: the fixed weapon of a wheel place, or SITHWEAPON_NO_WEAPON for a place out of range.
SithWeaponId JonesWeaponWheelGame_GetPlaceWeapon(int place);

// Added: what one wheel place shows, refreshed while the wheel is open. bUsable is owned and
// available; bFound and bDisabled come from the inventory item status; count is the stack count
// to show or JONESWEAPONWHEEL_COUNT_NONE. The last snapshot is kept while the wheel fades out and
// cleared by Reset.
typedef struct sJonesWeaponWheelPlaceSnapshot
{
    bool bFound;
    bool bUsable;
    bool bDisabled;
    int  count;
} JonesWeaponWheelPlaceSnapshot;

typedef struct sJonesWeaponWheelSnapshot
{
    bool                          bValid;
    int                           pointedPlace;
    SithWeaponId                  drawWeapon; // Added: the weapon a tap of the draw key draws
    JonesWeaponWheelPlaceSnapshot aPlaces[JONESWEAPONWHEEL_NUMPLACES];
} JonesWeaponWheelSnapshot;

const JonesWeaponWheelSnapshot* JonesWeaponWheelGame_GetSnapshot(void);

#ifdef J3D_TEST
// Test surface: forces IsActive to a value (or back to the normal conditions with bUse=false).
void JonesWeaponWheelGame_SetActiveForTest(bool bUse, bool bActive);

// Test surface: forces IsOpenedByPad to a value (or back to the normal state with bUse=false).
void JonesWeaponWheelGame_SetOpenedByPadForTest(bool bUse, bool bOpened);

// Test surface: forces IsKeyboardActive to a value (or back to the normal state with bUse=false).
void JonesWeaponWheelGame_SetKeyboardActiveForTest(bool bUse, bool bActive);
#endif

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELGAME_H
