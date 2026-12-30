#ifndef SITH_SITHCONTROL_H
#define SITH_SITHCONTROL_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>
#include <sith/Main/sithMain.h>
#include <std/types.h>

J3D_EXTERN_C_START

#define SITHCONTROL_MAXFUNCTIONS   61u // Added: room for SITHCONTROL_QUICKWHIP
#define STDCONTROL_IDLECAM_TIMEOUT 90000 // 90 sec, time in milliseconds before switching to idle camera due to control inactivity

#define SITHCONTROL_CFG_ENGINE_INPUT_CONTROLSTYLE "engine.input.controlStyle" // Added: the old single control style; read once for migration, no longer written
#define SITHCONTROL_CFG_ENGINE_INPUT_KEYBOARDCONTROLSTYLE "engine.input.keyboardControlStyle" // Added: modern or classic keyboard and mouse style, QOL builds only
#define SITHCONTROL_CFG_ENGINE_INPUT_GAMEPADCONTROLSTYLE "engine.input.gamepadControlStyle" // Added: modern or classic gamepad style, QOL builds only
#define SITHCONTROL_CFG_GAMEPLAY_DEFAULTRUN "gameplay.defaultRun" // Added: Default to Run option for Classic, Retail and QOL-off builds
#define SITHCONTROL_CFG_GAMEPLAY_MODERNDEFAULTRUN "gameplay.modernDefaultRun" // Added: Default to Run option for the Modern keyboard style

extern int sithControl_g_controlOptions;
// extern int sithControl_g_controlOptions;

int J3DAPI sithControl_Startup(int bKeyboardForeground);
void J3DAPI sithControl_Shutdown(void);

void sithControl_DefaultInit(void); // Added

int J3DAPI sithControl_Open(void);
int J3DAPI sithControl_Close(void);
bool sithControl_IsOpen(void); // Added

void J3DAPI sithControl_RegisterAxisFunction(SithControlFunction functionId, SithControlFunctionFlag flag);
void J3DAPI sithControl_RegisterKeyFunction(SithControlFunction functionId);
void J3DAPI sithControl_BindControl(SithControlFunction functionId, size_t controlId, SithControlBindFlag flags);
SithControlBinding* J3DAPI sithControl_BindAxis(SithControlFunction functionId, size_t controlId, SithControlBindFlag flags);

void J3DAPI sithControl_UnbindFunction(SithControlFunction fctnID);
void J3DAPI sithControl_UnbindFunctionIndex(size_t funcId, size_t bindIndex);
void J3DAPI sithControl_UnbindFunctionControl(SithControlFunction fctnID, size_t controlId); // Added
void J3DAPI sithControl_UnbindControl(SithControlBindFlag flags, size_t controlId);

void J3DAPI sithControl_RegisterControlCallback(SithControlCallback pfCallback);
void J3DAPI sithControl_Update(float secDeltaTime, uint32_t msecDeltaTime);

float J3DAPI sithControl_GetKeyAsAxisNormalized(size_t axisId); // Added;
float J3DAPI sithControl_GetKeyAsAxis(SithControlFunction axisId);
float J3DAPI sithControl_GetAxis(SithControlFunction axisId);
int J3DAPI sithControl_GetKey(SithControlFunction keyId, int* pState);

// Added: per-frame virtual key overrides for the Modern control style. SetKeyOverride makes the
// function read as bPressed with amount (0..1) on its axes, ignoring its real bindings;
// SuppressKey makes a function without an override read as released and 0. ClearKeyOverrides
// drops both and keeps the previous frame's pressed state for the next press edge. Axis-only
// functions are rejected.
void J3DAPI sithControl_SetKeyOverride(SithControlFunction keyId, int bPressed, float amount); // Added
void J3DAPI sithControl_SuppressKey(SithControlFunction keyId); // Added
void J3DAPI sithControl_ClearKeyOverrides(void); // Added

// Added: queues one key press for the next control read of a simulation tick. Every reader of
// that tick sees the function pressed with a press count of 1, and the press is gone on the next
// tick. It survives rendered frames without a tick, sithControl_ClearKeyOverrides and a player
// frame's clear; a newer queued press replaces it. Reset, close and sithControl_AwaitKeyRelease
// drop it. Out-of-range function ids are ignored.
void J3DAPI sithControl_QueueKeyPress(SithControlFunction keyId); // Added

// Added: true only during the control read that carries the press queued for keyId. It is true
// for every reader of that tick, including after ClearKeyOverrides, and false before the read,
// after sithControl_FinishRead, for every other key and after a reset or close drops the queue.
bool J3DAPI sithControl_IsKeyPressQueued(SithControlFunction keyId); // Added

// Added: the device whose bindings a mute covers. Keyboard is keyboard keys, mouse is mouse
// buttons and axes, and gamepad is joystick buttons, POV directions and axes.
typedef enum eSithControlDevice
{
    SITHCONTROL_DEVICE_GAMEPAD = 0,
    SITHCONTROL_DEVICE_KEYBOARD,
    SITHCONTROL_DEVICE_MOUSE,
    SITHCONTROL_DEVICE_COUNT
} SithControlDevice;

// Added: while muted, the bindings of one device for the function are skipped in
// sithControl_GetKey (the other devices still work). A queued press still gets through. The
// mute stays until changed, starts off, and startup and reset turn every mute off. Muted
// bindings' press counts are not left behind for a later read.
void J3DAPI sithControl_SetDeviceKeyMuted(SithControlFunction keyId,
    SithControlDevice device, bool bMuted); // Added

// Added: the gamepad case of sithControl_SetDeviceKeyMuted; keyboard and mouse bindings still
// work while the joystick bindings are muted.
void J3DAPI sithControl_SetGamepadKeyMuted(SithControlFunction keyId, bool bMuted); // Added

// Added: true when keyId has a joystick binding for this control. For a button or POV key
// binding controlId is its joystick control id; for an axis binding it is the axis id with its
// direction flags as passed to sithControl_BindAxis. Keyboard and mouse bindings answer false.
bool J3DAPI sithControl_IsJoystickControlBound(SithControlFunction keyId, size_t controlId); // Added

// Added: true when keyId has a keyboard binding for the keyboard key controlId (a STDKEY_* id).
// Joystick controls, mouse buttons, axes and ids outside the keyboard range answer false.
bool J3DAPI sithControl_IsKeyboardControlBound(SithControlFunction keyId, size_t controlId); // Added

// Added: true when any function has a keyboard binding for the keyboard key controlId (a
// STDKEY_* id). Joystick controls, mouse buttons, axes and ids outside the keyboard range
// answer false.
bool J3DAPI sithControl_IsKeyboardKeyBound(size_t controlId); // Added

// Added: every action key function (all but walk, turn and run) reads released until its real
// bindings read released once. Called when a pause ends so the button that left a menu doesn't
// act in the game. A no-op in non-QOL builds. Modern key overrides are not affected.
void sithControl_AwaitKeyRelease(void); // Added

// Added: the per-device control styles. QOL builds start with the keyboard and mouse Modern and the
// gamepad Modern; non-QOL builds always stay Classic. IsModernControlStyle is true when either
// device is Modern (the shared free camera and the Look snap use it).
bool J3DAPI sithControl_IsModernKeyboardStyle(void); // Added
bool J3DAPI sithControl_IsModernGamepadStyle(void); // Added
bool J3DAPI sithControl_IsModernControlStyle(void); // Added: either device is Modern
void J3DAPI sithControl_SetModernKeyboardStyle(bool bModern); // Added
void J3DAPI sithControl_SetModernGamepadStyle(bool bModern); // Added
void J3DAPI sithControl_SetModernControlStyle(bool bModern); // Added: sets both devices and the movement layer

// Added: the Enhanced movement translator. QOL builds always run it, whatever the two styles say;
// only the Retail profile (a non-QOL build) keeps the true original tank movement. SetModernControlStyle
// also toggles it for the tests and the non-QOL fallback.
bool J3DAPI sithControl_IsModernMovementEnabled(void); // Added
void J3DAPI sithControl_SetModernMovementEnabled(bool bEnabled); // Added

// Added: the Default to Run setting the current keyboard style and profile use: the key name and
// the value used when that key is missing. The Modern keyboard style in Enhanced uses
// gameplay.modernDefaultRun (default true); Classic, the Retail profile and QOL-off builds use
// gameplay.defaultRun (default false).
typedef struct sSithControlDefaultRunSetting
{
    const char* pKey;
    bool bDefault;
} SithControlDefaultRunSetting;

SithControlDefaultRunSetting J3DAPI sithControl_GetDefaultRunSetting(bool bEnhancedProfile); // Added
// Added: Default to Run for the current style. A stored value of that style's key wins; a missing
// key uses the setting's default. Startup and the Gameplay options row both ask this function.
bool J3DAPI sithControl_GetDefaultRun(bool bEnhancedProfile); // Added
// Added: writes the Default to Run value to the control options run bit.
void J3DAPI sithControl_ApplyDefaultRunOption(bool bEnhancedProfile); // Added

void sithControl_ReadControls(void);
void sithControl_FinishRead(void);
void sithControl_RebindKeyboard(void); // Added

void sithControl_UnbindJoystickAxes(void);
void sithControl_RebindJoystick(void); // Added

void sithControl_UnbindMouseAxes(void);
void sithControl_RebindMouse(void); // Added

void sithControl_Reset(void); // Clears all bindings

void sithControl_RegisterControlFunctions(void);
void sithControl_RegisterKeyboardBindings(void);
void sithControl_RegisterJoystickBindings(void);
void sithControl_RegisterMouseBindings(void); // Added

void sithControl_EnableDevControls(bool bEnable); // Added

void sithControl_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // SITH_SITHCONTROL_H
