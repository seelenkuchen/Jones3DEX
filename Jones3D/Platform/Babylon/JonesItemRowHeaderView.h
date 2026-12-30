// Added: the new inventory row's top corners: money and treasures found on the left and the
// health bar on the right. It uses the wheel's name font size and palette and draws through the
// shared hint helpers; the layout, drawing and test description live together here.
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROW_HEADER_VIEW_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROW_HEADER_VIEW_H
#ifndef __cplusplus
#error "JonesItemRowHeaderView.h is C++ only: it names JonesHudWidget and ui types."
#endif

#include <Jones3D/Display/JonesItemRowGame.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <string>

void JonesItemRowHeaderView_Prepare(JonesHudWidgetFrame& frame);
void JonesItemRowHeaderView_Draw(JonesHudWidgetFrame& frame,
    const JonesItemRowHeader* pHeader, float canvasWidth, float pixelScale, float fade);
void JonesItemRowHeaderView_Reset(void);

#ifdef J3D_TEST
struct JonesItemRowHeaderForTest
{
    std::string moneyText;
    std::string treasureText;
    bool bTreasureLabelShown = false;
    babylon::ui::Rect moneyRect;
    babylon::ui::Rect treasureRect;
    babylon::ui::Rect healthRect;
    babylon::ui::Rect healthFillRect;
    float healthRatio = 0.0f;
};

bool JonesItemRowHeaderView_DescribeForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const JonesItemRowHeader* pHeader, float canvasWidth,
    float pixelScale, JonesItemRowHeaderForTest* pOut);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROW_HEADER_VIEW_H
