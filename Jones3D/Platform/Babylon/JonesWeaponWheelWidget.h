// Added: the weapon wheel's HUD widget. It draws the wheel on top of the other HUD widgets
// through the overlay host: the dimmed screen, twelve ring segments, shaded item icons and the
// centre disc with the pointed item's name and count, or the five-place healing page while the
// healing snapshot says that page is shown. The state comes from JonesWeaponWheelGame and
// JonesHealthChoiceGame; images are made ahead in pfPrepare while the wheel is active.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEEL_WIDGET_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEEL_WIDGET_H
#ifndef __cplusplus
#error "JonesWeaponWheelWidget.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Types.h>

#include <cstddef>

// True while the wheel is showing or fading, on the real-time clock.
bool JonesWeaponWheelWidget_WantsDraw(void);

// True while the wheel is active for this player; the widget asks for the item icons and makes
// its images ahead even while the wheel is closed.
bool JonesWeaponWheelWidget_WantsPrepare(void);

// Makes or refreshes a few cached shape and icon images before the host begins its painter frame.
void JonesWeaponWheelWidget_Prepare(JonesHudWidgetFrame& frame);

// Draws the wheel, its icons and the centre text inside the host frame.
void JonesWeaponWheelWidget_Draw(JonesHudWidgetFrame& frame);

// Called by the host when it drops its painter: forgets the image ids without releasing them.
void JonesWeaponWheelWidget_Reset(void);

#ifdef J3D_TEST
#include <babylon/ui/Painter.h>

#include <string>

struct JonesWeaponWheelSegmentForTest
{
    int place = 0;
    int weaponId = 0;
    float centerAngleDegrees = 0.0f;
    babylon::ui::Rect rect;
    int imageWidth = 0;
    int imageHeight = 0;
    bool bPointed = false;
    float fillAlpha = 0.0f;
    float outlineAlpha = 0.0f;
    bool bFound = false;
    bool bUsable = false;
    bool bDisabled = false;
    int count = -1;
    bool bDrawIcon = false;
    float iconAlpha = 0.0f;
    babylon::ui::Rect iconRect;
    bool bShowName = false;
    bool bShowCountLine = false;
    bool bUseNoUseText = false;
    bool bHasFillImage = false;
    bool bHasOutlineImage = false;
    bool bHasIconImage = false;
};

struct JonesWeaponWheelTextLayoutForTest
{
    int numLines = 0;
    bool bShrunk = false;
    float pixelHeight = 0.0f;
    std::string aLines[2];
};

// Test surface: describes the twelve places in draw order with the current state and snapshot.
std::size_t JonesWeaponWheelWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesWeaponWheelSegmentForTest* pOut, std::size_t maxSegments);

// Test surface: the centre disc's whole-pixel rectangle in canvas units.
babylon::ui::Rect JonesWeaponWheelWidget_DiscRectForTest(float canvasWidth, float pixelScale);

// Test surface: measures an item name with the base font and lays it out within 140 units.
JonesWeaponWheelTextLayoutForTest JonesWeaponWheelWidget_LayoutNameForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, const char* pName);

// Test surface: the vertical height of the centre text block for the name and optional count.
float JonesWeaponWheelWidget_TextBlockHeightForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId nameFont, babylon::ui::FontId countFont, const char* pName,
    bool bHasCount);

float JonesWeaponWheelWidget_GetOpacityForTest(void);
float JonesWeaponWheelWidget_GetScaleForTest(void);

std::size_t JonesWeaponWheelWidget_ImagesMadeForTest(void);
std::size_t JonesWeaponWheelWidget_ImagesReleasedForTest(void);
std::size_t JonesWeaponWheelWidget_SegmentImageBytesForTest(void);
void JonesWeaponWheelWidget_ResetStatsForTest(void);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEEL_WIDGET_H
