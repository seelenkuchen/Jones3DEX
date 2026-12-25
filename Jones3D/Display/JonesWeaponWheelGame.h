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
// before JonesFixedTick_BeginFrame. Inactive unless the wheel setting is on, the gamepad style
// is Modern, the fixed tick is on and a gamepad is connected; inactive frames leave the pad's
// draw/holster key unmuted and the movement axes released and clear any pending action. Open
// frames hold the left stick's X and Y axes of every joystick slot at zero and ask the fixed
// tick for a 0.25 time scale when the slow-motion setting is on; the right stick stays free for
// the camera. When the wheel closes normally with the stick still pushed (length at least 0.3),
// the movement hold stays on until the stick has been below 0.3 once or 400 ms of real time
// have passed, whichever comes first; that post-close hold never requests slow motion. A reset,
// focus loss, menu, cutscene, a disallowed state or the feature becoming inactive releases it at
// once.
void JonesWeaponWheelGame_UpdateFrame(void);

// Added: returns to the start: closes the wheel, drops a pending pick or tap, clears the mute,
// the movement hold and any post-close movement hold, resets the assigned slots' press state and
// waits for the button to be released once. Called where the D-pad display is reset and at
// shutdown.
void JonesWeaponWheelGame_Reset(void);

// Added: the state machine state for the drawing slice.
const JonesWeaponWheelState* JonesWeaponWheelGame_GetState(void);

// Added: true when the wheel is available for this player: the setting is on, the gamepad style
// is Modern, the fixed tick is on and a gamepad is connected. The drawing widget asks this to
// make its images ahead.
bool JonesWeaponWheelGame_IsActive(void);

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
    JonesWeaponWheelPlaceSnapshot aPlaces[JONESWEAPONWHEEL_NUMPLACES];
} JonesWeaponWheelSnapshot;

const JonesWeaponWheelSnapshot* JonesWeaponWheelGame_GetSnapshot(void);

#ifdef J3D_TEST
// Test surface: forces IsActive to a value (or back to the normal conditions with bUse=false).
void JonesWeaponWheelGame_SetActiveForTest(bool bUse, bool bActive);
#endif

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESWEAPONWHEELGAME_H
