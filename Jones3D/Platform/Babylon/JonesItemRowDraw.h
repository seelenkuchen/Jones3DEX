// Added: the new inventory row's cell layers: the fixed selected fill and frame first, then the
// moving cells' fills and frames outside it, then every picture and count on top. The selected
// cell never gets the dark unselected fill underneath. Presentation only; see JonesItemRowWidget.
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROWDRAW_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROWDRAW_H
#ifndef __cplusplus
#error "JonesItemRowDraw.h is C++ only: it names babylon::ui types."
#endif

#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <cstddef>
#include <string>

namespace babylon::uirender
{
    class RenderPainter;
}

struct JonesItemRowDrawCell
{
    int index = 0;
    babylon::ui::Rect rect;
    babylon::ui::Rect iconRect;
    babylon::ui::Rect countRect;
    babylon::ui::ImageId iconId = 0;
    std::string countText;
    bool bBlocked = false;
    float alpha = 0.0f;
};

struct JonesItemRowDrawSelection
{
    bool bShown = false;
    int index = -1;
    bool bBlocked = false;
    babylon::ui::Rect rect;
};

void JonesItemRowDraw_Cells(babylon::uirender::RenderPainter& painter,
    const JonesItemRowDrawCell* aCells, std::size_t numCells,
    const JonesItemRowDrawSelection& selection,
    babylon::ui::ImageId frameNormal, babylon::ui::ImageId frameSelected,
    babylon::ui::FontId countFont, float fade);

enum JonesItemRowDrawKindForTest
{
    JONESITEMROWDRAW_SELECTED_FILL,
    JONESITEMROWDRAW_SELECTED_FRAME,
    JONESITEMROWDRAW_CELL_FILL,
    JONESITEMROWDRAW_CELL_FRAME,
    JONESITEMROWDRAW_CELL_ICON,
    JONESITEMROWDRAW_CELL_COUNT,
};

#ifdef J3D_TEST
struct JonesItemRowDrawCallForTest
{
    int kind = 0;
    int index = 0;
    babylon::ui::Rect rect;
};

void JonesItemRowDraw_ResetLogForTest(void);
std::size_t JonesItemRowDraw_GetLogForTest(JonesItemRowDrawCallForTest* pOut,
    std::size_t maxCalls);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROWDRAW_H
