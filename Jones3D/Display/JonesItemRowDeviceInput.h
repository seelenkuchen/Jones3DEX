// Added: the new inventory row's live input for one rendered frame, read from the platform
// column. It reports the three devices' raw state; the row menu applies the Modern style, edge
// and repeat rules. The pointer position is on the 480-high HUD canvas.
#ifndef JONES3D_DISPLAY_JONESITEMROWDEVICEINPUT_H
#define JONES3D_DISPLAY_JONESITEMROWDEVICEINPUT_H
#include <j3dcore/j3d.h>
#include <stdbool.h>
#include <stdint.h>

J3D_EXTERN_C_START

typedef struct sJonesItemRowDeviceInput
{
    uint32_t msecNow;          // real time, milliseconds
    bool     bFocused;         // the game window's focus
    float    canvasWidth;      // the 480-high HUD canvas width for the current aspect ratio
    float    canvasHeight;     // 480
    int      wheelSteps;       // whole mouse wheel notches since the previous read, + = next
    bool     bMouseLeftPressed;  // left button went down since the previous read
    bool     bMouseRightPressed; // right button went down since the previous read
    float    pointerX;         // mouse position on the canvas
    float    pointerY;
    bool     bKeyLeft;         // Left or A held
    bool     bKeyRight;        // Right or D held
    bool     bKeyUse;          // Enter, keypad Enter or a keyboard key bound to Activate held
    bool     bKeyEscape;       // Escape held
    float    stickX;           // left stick X, -1..1, + to the right
    float    stickY;           // left stick Y, -1..1, + down
    bool     bDpadLeft;
    bool     bDpadRight;
    bool     bDpadUp;
    bool     bDpadDown;
    bool     bPadA;            // the gamepad's A (South) button held
    bool     bPadB;            // the gamepad's B (East) button held
} JonesItemRowDeviceInput;

// Added: reads the live devices once per rendered frame through the platform column. Null reports
// no device input and a focused 640x480 canvas; Babylon reads the live InputState, converting the
// mouse position to the 480-high canvas and keeping unread wheel fractions for the next read.
void JonesItemRowDeviceInput_Read(JonesItemRowDeviceInput* pOut);

// Added: drops unread wheel and button edges and reports the next read from a fresh state; the
// mouse buttons' current state is the start state, so a held button reports no press until it was
// released and pressed again. Also puts the pointer back into gameplay capture.
void JonesItemRowDeviceInput_Reset(void);

// Added: frees the pointer (visible, absolute motion) while the row is open and captures it again
// afterwards. Balanced calls are safe; Null has no pointer and ignores it.
void JonesItemRowDeviceInput_SetPointerFree(bool bFree);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESITEMROWDEVICEINPUT_H
