// Added: the new inventory row's HUD widget. It darkens the paused picture like the weapon
// wheel, draws the treasure/money panel, the horizontal row of carried items with the selected
// item in a bright frame, its name and no-use line and the bottom device hint line. The row
// state comes from JonesItemRowMenu; shapes and item pictures are made ahead in pfPrepare and
// released on scale, icon generation or device changes.
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROW_WIDGET_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROW_WIDGET_H
#ifndef __cplusplus
#error "JonesItemRowWidget.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesItemRowTreasureView.h>
#include <Jones3D/Platform/Babylon/JonesItemRowNameView.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <cstddef>
#include <cstdint>
#include <string>

bool JonesItemRowWidget_WantsDraw(void);
bool JonesItemRowWidget_WantsPrepare(void);
void JonesItemRowWidget_Prepare(JonesHudWidgetFrame& frame);
void JonesItemRowWidget_Draw(JonesHudWidgetFrame& frame);
void JonesItemRowWidget_Reset(void);

#ifdef J3D_TEST
struct JonesItemRowCellForTest
{
    int index = 0;
    babylon::ui::Rect rect;
    babylon::ui::Rect iconRect;
    babylon::ui::Rect countRect;
    bool bSelected = false;
    bool bBlocked = false;
    int count = 0;
    float edgeAlpha = 0.0f;
    float iconAlpha = 0.0f;
    float frameAlpha = 0.0f;
    float fillAlpha = 0.0f;
    float outlineAlpha = 0.0f;
    bool bHasIconImage = false;
    bool bHasFrameImage = false;
    bool bLargeIcon = false;
    std::string name;
    std::string countText;
    std::string noUseText;
};

std::size_t JonesItemRowWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesItemRowCellForTest* pOut, std::size_t maxCells);
bool JonesItemRowWidget_DescribeEmptyForTest(float canvasWidth, float pixelScale,
    std::string* pText, babylon::ui::Rect* pRect);
bool JonesItemRowWidget_DescribeHighlightForTest(float canvasWidth, float pixelScale,
    babylon::ui::Rect* pRect, bool* pHasImage);
bool JonesItemRowWidget_DescribeBackdropForTest(float canvasWidth, float pixelScale,
    babylon::ui::Rect* pRect, babylon::ui::Color* pColor);
bool JonesItemRowWidget_DescribeTreasureForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, float canvasWidth, float pixelScale,
    JonesItemRowTreasureForTest* pOut);
JonesItemRowNameForTest JonesItemRowWidget_NameForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const char* pName, float centerX, float topY, float maxWidth);

float JonesItemRowWidget_GetOpacityForTest(void);
std::size_t JonesItemRowWidget_ImagesMadeForTest(void);
std::size_t JonesItemRowWidget_ImagesReleasedForTest(void);
void JonesItemRowWidget_ResetStatsForTest(void);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROW_WIDGET_H
