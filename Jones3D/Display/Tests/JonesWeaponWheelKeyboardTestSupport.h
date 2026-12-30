// Added: the shared stubs and test state for the weapon wheel's keyboard and mouse tests.
#ifndef JONES3D_DISPLAY_TESTS_JONESWEAPONWHEELKEYBOARDTESTSUPPORT_H
#define JONES3D_DISPLAY_TESTS_JONESWEAPONWHEELKEYBOARDTESTSUPPORT_H

#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <sith/Devices/sithControl.h>
#include <std/General/stdControl.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

J3D_EXTERN_C_START

extern SithThing*      sithPlayer_g_pLocalPlayerThing;
extern int             sithPlayerControls_g_bCutsceneMode;
extern SithCameraState sithCamera_g_stateFlags;
extern int             JonesConsole_g_bVisible;
extern int             jonesCog_g_bShowHealthHUD;
extern float           sithTime_g_secGameTime;

extern SithThing JonesWeaponWheelKeyboardTest_playerThing;

extern uint32_t JonesWeaponWheelKeyboardTest_msecNow;
extern bool     JonesWeaponWheelKeyboardTest_bPadHeld;
extern bool     JonesWeaponWheelKeyboardTest_bQHeld;
extern bool     JonesWeaponWheelKeyboardTest_bHealthKeyHeld;
extern bool     JonesWeaponWheelKeyboardTest_bSetButtonHeld;
extern int      JonesWeaponWheelKeyboardTest_pageSteps;
extern float    JonesWeaponWheelKeyboardTest_stickX;
extern float    JonesWeaponWheelKeyboardTest_stickY;
extern double   JonesWeaponWheelKeyboardTest_mouseDeltaX;
extern double   JonesWeaponWheelKeyboardTest_mouseDeltaY;
extern bool     JonesWeaponWheelKeyboardTest_bFocused;
extern size_t   JonesWeaponWheelKeyboardTest_numReadCalls;
extern size_t   JonesWeaponWheelKeyboardTest_numInputResets;

extern bool   JonesWeaponWheelKeyboardTest_bModernGamepad;
extern bool   JonesWeaponWheelKeyboardTest_bModernKeyboard;
extern bool   JonesWeaponWheelKeyboardTest_bQBound;
extern bool   JonesWeaponWheelKeyboardTest_bFixedTick;
extern size_t JonesWeaponWheelKeyboardTest_numJoysticks;

extern bool JonesWeaponWheelKeyboardTest_bOverlaySuppressed;
extern bool JonesWeaponWheelKeyboardTest_bPaused;
extern int  JonesWeaponWheelKeyboardTest_bUnableToUseWeapon;

extern bool         JonesWeaponWheelKeyboardTest_bOwned[128];
extern bool         JonesWeaponWheelKeyboardTest_bAvailable[128];
extern float        JonesWeaponWheelKeyboardTest_amounts[128];
extern bool         JonesWeaponWheelKeyboardTest_bHealthCarried[128];
extern bool         JonesWeaponWheelKeyboardTest_bHealthUsable[128];
extern SithWeaponId JonesWeaponWheelKeyboardTest_weaponInHand;

extern SithControlFunction JonesWeaponWheelKeyboardTest_aQueued[32];
extern size_t              JonesWeaponWheelKeyboardTest_numQueued;

extern bool   JonesWeaponWheelKeyboardTest_aMuted[SITHCONTROL_MAXFUNCTIONS];
extern bool   JonesWeaponWheelKeyboardTest_aDeviceMuted[SITHCONTROL_DEVICE_COUNT][SITHCONTROL_MAXFUNCTIONS];
extern bool   JonesWeaponWheelKeyboardTest_bLookHeld;
extern size_t JonesWeaponWheelKeyboardTest_numHoldLookTrueCalls;
extern size_t JonesWeaponWheelKeyboardTest_numTimeScaleCalls;

extern bool JonesWeaponWheelKeyboardTest_aAxisHeld[STDCONTROL_MAX_AXES];

extern bool JonesWeaponWheelKeyboardTest_bConfigStarted;
extern bool JonesWeaponWheelKeyboardTest_bConfigEnabled;
extern bool JonesWeaponWheelKeyboardTest_bConfigSlowMotion;

void JonesWeaponWheelKeyboardTest_ClearRecording(void);
bool JonesWeaponWheelKeyboardTest_AnyAxisHeld(void);
void JonesWeaponWheelKeyboardTest_Step(void);
void JonesWeaponWheelKeyboardTest_StepAll(void);
#ifdef J3D_QOL_IMPROVEMENTS
void JonesWeaponWheelKeyboardTest_SetPadPoint(int place);
#endif
void JonesWeaponWheelKeyboardTest_SetupActive(void);
#ifdef J3D_QOL_IMPROVEMENTS
void JonesWeaponWheelKeyboardTest_OpenWithQ(uint32_t msecOpen);
void JonesWeaponWheelKeyboardTest_ReleaseQ(uint32_t msecNow);
#endif

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_TESTS_JONESWEAPONWHEELKEYBOARDTESTSUPPORT_H
