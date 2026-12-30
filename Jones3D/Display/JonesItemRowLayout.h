// Added: the new inventory item row's one-line layout. The selected item sits centred on the
// canvas width and every item is placed relative to it on one horizontal line; cells beyond the
// edges are simply outside the canvas. The row input and the future drawing use the same
// rectangles.
#ifndef JONES3D_DISPLAY_JONESITEMROWLAYOUT_H
#define JONES3D_DISPLAY_JONESITEMROWLAYOUT_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: sizes in 480-high canvas units. The selected cell is 1.25 times the normal cell (80)
// with the same 12-unit gap to its neighbours, and every cell is centred on y = 240.
#define JONESITEMROWLAYOUT_CANVAS_HEIGHT    480.0f
#define JONESITEMROWLAYOUT_ROW_CENTER_Y     240.0f
#define JONESITEMROWLAYOUT_CELL_SIZE         64.0f
#define JONESITEMROWLAYOUT_GAP               12.0f
#define JONESITEMROWLAYOUT_SELECTED_SCALE     1.25f
#define JONESITEMROWLAYOUT_SELECTED_SIZE     (JONESITEMROWLAYOUT_CELL_SIZE * JONESITEMROWLAYOUT_SELECTED_SCALE)
#define JONESITEMROWLAYOUT_CELL_STEP         (JONESITEMROWLAYOUT_CELL_SIZE + JONESITEMROWLAYOUT_GAP)

// Added: a half-open rectangle in canvas units: x <= point.x < x + width.
typedef struct sJonesItemRowRect
{
    float x;
    float y;
    float width;
    float height;
} JonesItemRowRect;

// Added: the rectangle of itemIndex when selectedIndex is the selected item and the row is slid
// by slideOffset cells (0 at rest; the selected cell keeps its size and shifts with the row).
// False for invalid counts, indices, non-finite values or a non-positive canvas; pRect may be NULL.
bool JonesItemRowLayout_GetRect(int itemCount, int selectedIndex, float slideOffset,
    int itemIndex, float canvasWidth, float canvasHeight, JonesItemRowRect* pRect);

// Added: the index of the item whose rectangle contains the point, or -1 in a gap, outside the
// canvas or for invalid inputs.
int JonesItemRowLayout_HitTest(int itemCount, int selectedIndex, float slideOffset,
    float canvasWidth, float canvasHeight, float pointerX, float pointerY);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESITEMROWLAYOUT_H
