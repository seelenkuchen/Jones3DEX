#ifndef WKERNEL_WKERNEL_H
#define WKERNEL_WKERNEL_H
#include <j3dcore/j3d.h>
#include <wkernel/types.h>

// TODO: move module to std

J3D_EXTERN_C_START

// Altered: wkernel_Run, wkernel_SetWindowStyle and wkernel_SetWindowProc moved to
// wkernel/wkernelWin32.h with the WKERNELWNDPROC typedef; they use Win32 types.
// Added: wkernel_SetWindowSize returns int instead of BOOL, matching the int
// error convention the other wkernel functions use.
int J3DAPI wkernel_SetWindowSize(int width, int height);
int wkernel_PeekProcessEvents(void);
int wkernel_ProcessEvents(void);

// Added: Window styles for windowed and fullscreen display
void wkernel_SetWindowedStyle(void);   // wkernel_SetWindowStyle(WS_VISIBLE | WS_OVERLAPPEDWINDOW)
void wkernel_SetFullscreenStyle(void); // wkernel_SetWindowStyle(WS_POPUP | WS_VISIBLE)

WKERNELPROC J3DAPI wkernel_SetProcessProc(WKERNELPROC pfProc);
WKERNELSTARTUPPROC J3DAPI wkernel_SetStartupCallback(WKERNELSTARTUPPROC pfOnStartup);
WKERNELSHUTDOWNPROC J3DAPI wkernel_SetShutdownCallback(WKERNELSHUTDOWNPROC pfOnShutdown);

// Added: for the Babylon column's wkernel (wkernelBabylon.cpp): it hands the game window's
// focus changes, taken from the Babylon platform event queue, to this callback; that is how
// JonesMain_OnAppActivate runs there without Win32 messages. The Win32 wkernel.c does not need
// it (its window procedure calls JonesMain_OnAppActivate directly); wkernelNull.c stores it and
// never calls it. Returns the previous callback, like wkernel_SetProcessProc.
typedef void (J3DAPI* WKERNELACTIVATEPROC)(int bActive);
WKERNELACTIVATEPROC J3DAPI wkernel_SetActivateCallback(WKERNELACTIVATEPROC pfProc);

// Added: the intro's skip keys. The Win32 game switched to the intro window procedure while the intro movie played, and
// it skipped the movie (JonesMain_OnSkipIntro) on a key-down of Enter or Escape and on a release of the left mouse
// button. The Babylon column has no window procedures: while this callback is installed, its wkernel_PeekProcessEvents
// calls it once for a pump that took at least one press of Enter, keypad Enter or Escape or one release of the left
// mouse button (the pump's input state starts a new frame first, so each press counts once). wkernelNull.c stores it
// and never calls it. NULL removes it. Returns the previous callback, like wkernel_SetActivateCallback.
typedef void (*WKERNELSKIPPROC)(void);
WKERNELSKIPPROC J3DAPI wkernel_SetIntroSkipCallback(WKERNELSKIPPROC pfProc);

// Added: typed characters for the console (the Win32 WM_CHAR path). The Win32 window procedure called
// JonesMain_OnChar on WM_CHAR; the Babylon column has no window procedure, so while this callback is
// installed its wkernel_PeekProcessEvents and wkernel_ProcessEvents hand it the game window's text in
// queue order: the TextInput events' code points that fit the game's Latin-1 string encoding
// (U+0020..U+00FF), one char each, plus a key-down of Enter or keypad Enter as '\r' and Backspace as
// '\b' (the operating system's key repeats included), and an Escape key release as (char)0x1B (so the
// key is no longer held when the game reads its keys again). Code points above U+00FF and malformed
// UTF-8 deliver nothing. The callback is read again before every character, so one that
// removes itself gets no further ones. wkernelNull.c stores it and never calls it. NULL removes it.
// Returns the previous callback, like wkernel_SetActivateCallback.
typedef void (J3DAPI* WKERNELCHARPROC)(char chr);
WKERNELCHARPROC J3DAPI wkernel_SetCharCallback(WKERNELCHARPROC pfProc);

// Added: turns the game window's text input on or off (the operating system's text and IME events,
// the source of the TextInput events the char callback receives). The console switches it on while
// it is open and off again when it closes. Returns 1 on success, 0 when the window refused or there
// is no context or game window.
int J3DAPI wkernel_EnableTextInput(int bEnable);

void wkernel_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // WKERNEL_WKERNEL_H
