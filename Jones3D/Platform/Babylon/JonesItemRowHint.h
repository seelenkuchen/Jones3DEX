// Added: the new inventory row's bottom hint line: the last used device's icons for move,
// use and close. It shares the wheel's hint geometry, button icon lookup and drawing helpers.
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROWHINT_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROWHINT_H
#ifndef __cplusplus
#error "JonesItemRowHint.h is C++ only: it names babylon::ui and control types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <cstddef>
#include <string>

void JonesItemRowHint_Prepare(JonesHudWidgetFrame& frame);
void JonesItemRowHint_Draw(JonesHudWidgetFrame& frame, float fade);
void JonesItemRowHint_Reset(void);

#ifdef J3D_TEST
struct JonesItemRowHintPartForTest
{
    std::string text;
    std::string aIconPaths[2];
    babylon::ui::Rect aIconRects[2];
    babylon::ui::Rect textRect;
    int numIcons = 0;
    bool bHasIcons = false;
};

struct JonesItemRowHintForTest
{
    bool bShown = false;
    bool bPad = false;
    babylon::ui::Rect backdrop;
    JonesItemRowHintPartForTest aParts[3]; // move, use, close
};

JonesItemRowHintForTest JonesItemRowHint_DescribeForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, float canvasWidth, bool bPad);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROWHINT_H
