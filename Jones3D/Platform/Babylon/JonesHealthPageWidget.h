// Added: the healing page of the weapon wheel. It draws the five 72 degree places, their shaded
// item icons and stack counts, the health button icon on the set item, the shared disc and the
// marked item's centre text. It owns its image cache, fonts and statistics; images are made in
// Prepare only and forgotten on painter loss.
#ifndef JONES3D_PLATFORM_BABYLON_JONESHEALTHPAGEWIDGET_H
#define JONES3D_PLATFORM_BABYLON_JONESHEALTHPAGEWIDGET_H
#ifndef __cplusplus
#error "JonesHealthPageWidget.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <babylon/ui/Types.h>

#include <cstddef>
#include <string>

// True while the healing page is the page shown (including the closing fade).
bool JonesHealthPageWidget_IsShown(void);

// Prepares the healing page's cache keys, fonts and up to maxImages images for one frame.
void JonesHealthPageWidget_Prepare(JonesHudWidgetFrame& frame, int maxImages);

// Draws the healing page's segments, icons, counts, set-item icon and disc.
void JonesHealthPageWidget_Draw(JonesHudWidgetFrame& frame,
    const JonesWeaponWheelLayout::Geometry& geometry, float scale, float fade);

// Draws the marked healing item's name and count (or not-poisoned/no-use text) in the centre.
void JonesHealthPageWidget_DrawCentre(JonesHudWidgetFrame& frame,
    const JonesWeaponWheelLayout::Geometry& geometry, float fade);

// Forgets the cached image ids and fonts when the host drops its painter.
void JonesHealthPageWidget_Reset(void);

#ifdef J3D_TEST
#include <babylon/ui/Painter.h>

struct JonesHealthPageSegmentForTest
{
    int place = 0;
    int itemId = 0;
    float centerAngleDegrees = 0.0f;
    babylon::ui::Rect rect;
    int imageWidth = 0;
    int imageHeight = 0;
    bool bPointed = false;
    bool bCarried = false;
    bool bUsable = false;
    float fillAlpha = 0.0f;
    float outlineAlpha = 0.0f;
    int count = 0;
    bool bDrawIcon = false;
    float iconAlpha = 0.0f;
    babylon::ui::Rect iconRect;
    babylon::ui::Rect countRect;
    babylon::ui::Color countColor;
    bool bHasFillImage = false;
    bool bHasOutlineImage = false;
    bool bHasIconImage = false;
};

struct JonesHealthPageSetIconForTest
{
    bool bHasIcon = false;
    babylon::ui::ImageId icon = 0;
    int place = -1;
    int itemId = 0;
    babylon::ui::Rect rect;
};

struct JonesHealthPageCentreForTest
{
    bool bShown = false;
    std::string name;
    std::string countText;
    int numLines = 0;
    bool bShrunk = false;
    float pixelHeight = 0.0f;
    std::string aLines[2];
};

// Test surface: describes the five places with the current healing snapshot.
std::size_t JonesHealthPageWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesHealthPageSegmentForTest* pOut, std::size_t maxSegments);

JonesHealthPageSetIconForTest JonesHealthPageWidget_SetIconForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId countFont, float canvasWidth,
    float pixelScale, float scale);

JonesHealthPageCentreForTest JonesHealthPageWidget_CentreForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth,
    float pixelScale);

std::size_t JonesHealthPageWidget_ImagesMadeForTest(void);
std::size_t JonesHealthPageWidget_ImagesReleasedForTest(void);
void JonesHealthPageWidget_ResetStatsForTest(void);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESHEALTHPAGEWIDGET_H
