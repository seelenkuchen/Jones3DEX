// Added: the selected item's name block below the new inventory row's bright frame, one or two
// lines with the optional no-use line below. It shares the wheel's name layout, fonts and tints.
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROW_NAME_VIEW_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROW_NAME_VIEW_H
#ifndef __cplusplus
#error "JonesItemRowNameView.h is C++ only: it names JonesHudWidget and ui types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>

#include <string>

inline constexpr float kJonesItemRowNameFontSize  = 22.0f;
inline constexpr float kJonesItemRowCountFontSize = 16.0f;

void JonesItemRowNameView_Draw(JonesHudWidgetFrame& frame,
    const JonesWeaponWheelCanvas::CentreTextCache& cache, const char* pName,
    const char* pNoUse, bool bBlocked, float centerX, float topY, float maxWidth, float fade);

#ifdef J3D_TEST
struct JonesItemRowNameLineForTest
{
    std::string text;
    babylon::ui::Rect rect;
};

struct JonesItemRowNameForTest
{
    int numLines = 0;
    bool bShrunk = false;
    float pixelHeight = 0.0f;
    JonesItemRowNameLineForTest aLines[2];
};

JonesItemRowNameForTest JonesItemRowNameView_NameForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const char* pName, float centerX, float topY, float maxWidth);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROW_NAME_VIEW_H
