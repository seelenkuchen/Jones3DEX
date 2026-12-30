// Added: the new inventory item row's one-line layout. Every item sits relative to the selected
// item on one horizontal line; cells beyond the edges are simply outside the canvas. A fractional
// slide offset moves the row continuously: with r = itemIndex - selectedIndex + slideOffset the
// cell size grows from 48 to 60 as |r| falls from 1 to 0, and the neighbour distance is 57 at |r| = 1
// plus 51 for every further cell. The selected cell's big size becomes the normal neighbour size,
// so offset 1 with the next selection is the same picture as the previous selection at rest, and
// every neighbouring pair keeps the 3-unit seam at any slide offset. The row input and drawing
// use the same rectangles.
#ifndef JONES3D_DISPLAY_JONESITEMROWLAYOUT_H
#define JONES3D_DISPLAY_JONESITEMROWLAYOUT_H
#include <j3dcore/j3d.h>
#include <stdbool.h>

J3D_EXTERN_C_START

// Added: sizes in 480-high canvas units. At rest the selected cell is 1.25 times the normal cell
// (60 against 48) with a 3-unit seam to its neighbours, the first neighbour centre is 57 away and
// each further cell adds 51 (cell plus gap). Every cell is centred on y = 240.
#define JONESITEMROWLAYOUT_CANVAS_HEIGHT    480.0f
#define JONESITEMROWLAYOUT_ROW_CENTER_Y     240.0f
#define JONESITEMROWLAYOUT_CELL_SIZE         48.0f
#define JONESITEMROWLAYOUT_GAP               3.0f
#define JONESITEMROWLAYOUT_SELECTED_SCALE     1.25f
#define JONESITEMROWLAYOUT_SELECTED_SIZE     (JONESITEMROWLAYOUT_CELL_SIZE * JONESITEMROWLAYOUT_SELECTED_SCALE)
#define JONESITEMROWLAYOUT_CELL_STEP         (JONESITEMROWLAYOUT_CELL_SIZE + JONESITEMROWLAYOUT_GAP)
#define JONESITEMROWLAYOUT_NEIGHBOR_DISTANCE \
    ((JONESITEMROWLAYOUT_SELECTED_SIZE + JONESITEMROWLAYOUT_CELL_SIZE) * 0.5f + JONESITEMROWLAYOUT_GAP)

// Added: a half-open rectangle in canvas units: x <= point.x < x + width.
typedef struct sJonesItemRowRect
{
    float x;
    float y;
    float width;
    float height;
} JonesItemRowRect;

// Added: the rectangle of itemIndex when selectedIndex is the selected item and the row is slid
// continuously by slideOffset cells (0 at rest). The cell size and distance interpolate with
// r = itemIndex - selectedIndex + slideOffset as the header describes. False for invalid counts,
// indices, non-finite values or a non-positive canvas; pRect may be NULL.
bool JonesItemRowLayout_GetRect(int itemCount, int selectedIndex, float slideOffset,
    int itemIndex, float canvasWidth, float canvasHeight, JonesItemRowRect* pRect);

// Added: the index of the item whose rectangle contains the point, or -1 in a gap, outside the
// canvas or for invalid inputs.
int JonesItemRowLayout_HitTest(int itemCount, int selectedIndex, float slideOffset,
    float canvasWidth, float canvasHeight, float pointerX, float pointerY);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESITEMROWLAYOUT_H
