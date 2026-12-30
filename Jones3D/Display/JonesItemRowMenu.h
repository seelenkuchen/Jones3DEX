// Added: the new inventory row's open, use and close session. It drives the pure item row from
// one rendered frame's live input, opens on the selected last-used item, fades out for 150 ms
// of real time on close and then runs the shared inventory close end. Nothing here changes game
// state except the shared item-use function and the close end it calls on the HUD.
#ifndef JONES3D_DISPLAY_JONESITEMROWMENU_H
#define JONES3D_DISPLAY_JONESITEMROWMENU_H
#include <j3dcore/j3d.h>
#include <Jones3D/Display/JonesItemRow.h>
#include <Jones3D/Display/JonesItemRowGame.h>
#include <stdbool.h>

J3D_EXTERN_C_START

#define JONESITEMROWMENU_CLOSE_FADE_MS   150u
// Added: the row slide duration in real time milliseconds.
#define JONESITEMROWMENU_SLIDE_MS        120u
#define JONESITEMROWMENU_REPEAT_DELAY_MS 350u
#define JONESITEMROWMENU_REPEAT_RATE_MS  100u
#define JONESITEMROWMENU_STICK_THRESHOLD 0.5f

// Added: drops the session, restores the pointer and clears the row. Called from every HUD reset
// path; does not resume the game.
void JonesItemRowMenu_Reset(void);

// Added: starts a row session: fills the row and header from the player, remembers the last used
// item, frees the pointer, resets the input reader's unread motion and latches every input already
// held at opening so it waits for release once before it counts.
void JonesItemRowMenu_Open(void);

// Added: true while the row is open or fading out.
bool JonesItemRowMenu_IsActive(void);

// Added: true while the row takes input (open, not fading out).
bool JonesItemRowMenu_IsOpen(void);

// Added: true during the 150 ms real-time close fade.
bool JonesItemRowMenu_IsClosing(void);

// Added: progress of the close fade in 0..1: 0 while open and rising to 1 over the 150 ms.
// Stays at 0 when inactive.
float JonesItemRowMenu_GetCloseProgress(void);

// Added: the current slide offset of the row in cells (0 at rest). A selection change starts
// the row at the selection delta and eases it to 0 over 120 ms of real time; the drawing and
// the pointer hit test both use this offset.
float JonesItemRowMenu_GetSlideOffset(void);

// Added: requests the close fade; safe when already closing or inactive. External closes (the
// inventory key, the pad's B through the menu key) start their 150 ms at the next rendered frame.
void JonesItemRowMenu_RequestClose(void);

// Added: runs one rendered frame of the session. No-op when inactive. While open it reads the
// live input, applies the Modern styles, repeat timing, the held-input latches, wheel and click
// rules, updates the row and uses or refuses the selected item; a use or close starts the fade.
// Without window focus all input is ignored and held input latches again when focus returns; the
// close fade keeps running. When the fade ends it restores the pointer and runs the shared HUD
// close end.
void JonesItemRowMenu_UpdateFrame(void);

// Added: the current row and header for the future drawing; valid while active.
const JonesItemRow* JonesItemRowMenu_GetRow(void);
const JonesItemRowHeader* JonesItemRowMenu_GetHeader(void);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESITEMROWMENU_H
