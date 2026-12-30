// Added: the new inventory row's treasure and money panel in the bottom right, opposite the
// game's health gauge. It uses the wheel's palette and hint backdrop, the game's treasure label
// and the wheel count font size; the layout, drawing and test description live together here.
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROW_TREASURE_VIEW_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROW_TREASURE_VIEW_H
#ifndef __cplusplus
#error "JonesItemRowTreasureView.h is C++ only: it names JonesHudWidget and ui types."
#endif

#include <Jones3D/Display/JonesItemRowGame.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <string>

inline constexpr float kJonesItemRowTreasureFontSize = 13.0f;
inline constexpr float kJonesItemRowTreasureChestSize = 32.0f;

void JonesItemRowTreasureView_Prepare(JonesHudWidgetFrame& frame);
void JonesItemRowTreasureView_Draw(JonesHudWidgetFrame& frame,
    const JonesItemRowHeader* pHeader, float canvasWidth, float pixelScale, float fade,
    babylon::ui::ImageId chestIcon);
// Added: the font and measured panel rectangle shared with the hint line, so the hint moves
// below the panel only when their measured rectangles meet.
babylon::ui::FontId JonesItemRowTreasureView_GetFont(const JonesHudWidgetFrame& frame);
babylon::ui::Rect JonesItemRowTreasureView_GetPanelRect(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const JonesItemRowHeader* pHeader, float canvasWidth);
void JonesItemRowTreasureView_Reset(void);

#ifdef J3D_TEST
struct JonesItemRowTreasureForTest
{
    std::string treasureText;
    std::string moneyText;
    bool bHasChest = false;
    babylon::ui::Rect panelRect;
    babylon::ui::Rect chestRect;
    babylon::ui::Rect treasureRect;
    babylon::ui::Rect moneyRect;
};

bool JonesItemRowTreasureView_DescribeForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const JonesItemRowHeader* pHeader, float canvasWidth,
    float pixelScale, bool bHasChest, JonesItemRowTreasureForTest* pOut);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROW_TREASURE_VIEW_H
