// Added: the Babylon column's mouse capture decision. One place owns the wanted state (the game
// window has focus, the mouse is enabled and controls are active, a gameplay frame has read the
// controls, and no modal screen loop is open) and applies it to the window's relative mouse mode.
// stdControlDevicesBabylon.cpp enters a gameplay read, stdBabylonEvents.cpp reports focus changes,
// stdControlNull.c reports activation and mouse changes, and JonesUiModal.cpp brackets a modal
// screen loop. The game window's setRelativeMouse() is called only when the wanted mode differs
// from the current one, and a refused call is not repeated while the wanted state stays the same.
#ifndef STD_STDBABYLONMOUSECAPTURE_H
#define STD_STDBABYLONMOUSECAPTURE_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Releases any capture and clears the state for a fresh run (modal depth 0, focused, controls and
// mouse off, no gameplay read yet). Called at shutdown and by tests.
void stdBabylonMouseCapture_Reset(void);

// Reports the game's control activation (stdControl_SetActivation).
void stdBabylonMouseCapture_ControlsActivated(bool bActive);

// Reports whether stdControl reads the mouse (stdControl_EnableMouse).
void stdBabylonMouseCapture_MouseEnabled(bool bEnabled);

// Reports a focus change of the game window. Focus loss releases at once; focus gain restores the
// capture when the other conditions still hold.
void stdBabylonMouseCapture_WindowFocusChanged(bool bFocused);

// Brackets one modal screen loop. Nested loops release once on the first entry and keep the
// pointer free until the last loop has closed; play captures again at its next controls read.
void stdBabylonMouseCapture_EnterModal(void);
void stdBabylonMouseCapture_LeaveModal(void);

// Reports one gameplay controls read (stdControl_ReadDevices) with the mouse-enabled state of the
// read. Returns true when the mouse motion of this read must be discarded because capture has just
// turned on, so motion from a menu before capture does not jump the camera.
bool stdBabylonMouseCapture_ControlsRead(bool bReadMouse);

#ifdef __cplusplus
}
#endif
#endif // STD_STDBABYLONMOUSECAPTURE_H
