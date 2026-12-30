// Added: the new inventory row's HUD widget. It draws the paused picture's blurred backdrop,
// the header (money, treasures and health), the horizontal row of carried items with the
// selected item enlarged in a bright frame, its name and no-use line and the bottom device
// hint line. The row state comes from JonesItemRowMenu; shapes and item pictures are made
// ahead in pfPrepare and released on scale, icon generation or device changes.
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROW_WIDGET_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROW_WIDGET_H
#ifndef __cplusplus
#error "JonesItemRowWidget.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesItemRowHeaderView.h>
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
JonesItemRowNameForTest JonesItemRowWidget_NameForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const char* pName, float centerX, float topY, float maxWidth);

float JonesItemRowWidget_GetOpacityForTest(void);
std::size_t JonesItemRowWidget_ImagesMadeForTest(void);
std::size_t JonesItemRowWidget_ImagesReleasedForTest(void);
std::uint32_t JonesItemRowWidget_BackgroundUploadsForTest(void);
std::uint32_t JonesItemRowWidget_BackgroundReleasesForTest(void);
bool JonesItemRowWidget_HasBackgroundForTest(void);
void JonesItemRowWidget_ResetStatsForTest(void);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROW_WIDGET_H
