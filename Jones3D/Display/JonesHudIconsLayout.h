// Added: the fixed 6 x 3 HUD icon pass layout shared by every icon bake pass. It projects the
// cells and shrinks one model radius so every model cube stays inside its own cell.
#ifndef JONES3D_DISPLAY_JONESHUDICONSLAYOUT_H
#define JONES3D_DISPLAY_JONESHUDICONSLAYOUT_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <stdbool.h>
#include <stdint.h>

J3D_EXTERN_C_START

#define JONESHUDICONS_NUM 18
#define JONESHUDICONS_COLUMNS 6u
#define JONESHUDICONS_ROWS 3u

// Added: fills the cell centres, half-open pixel rectangles and shared model radius for the HUD
// camera and back-buffer size. False when a cell cannot be projected or fitted on screen.
bool JonesHudIconsLayout_Compute(const rdCamera* pHudCamera, uint32_t width, uint32_t height,
    float aCenters[JONESHUDICONS_NUM][3], uint32_t aRects[JONESHUDICONS_NUM][4],
    float* pOutRadius);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHUDICONSLAYOUT_H
