// Added: the D-pad display's HUD widget. It draws the cross of five round slots at the bottom
// right with the quick-button silhouettes from JonesHudIcons and the weapon in hand. The state
// comes from JonesHudDpad; the host calls Prepare before its painter frame and Draw inside it.
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_DPAD_WIDGET_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_DPAD_WIDGET_H
#ifndef __cplusplus
#error "JonesHudDpadWidget.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Types.h>

#include <cstddef>

// True when the display is visible for the last used gamepad in the Modern style and at least one
// of the four quick actions is bound to a D-pad direction. Requests the item icons when the mode
// is not Off.
bool JonesHudDpadWidget_WantsDraw(void);

// Makes or refreshes the cached shape and icon images before the host begins its painter frame.
void JonesHudDpadWidget_Prepare(JonesHudWidgetFrame& frame);

// Draws the slots, silhouettes, fallback names and health count inside the host frame.
void JonesHudDpadWidget_Draw(JonesHudWidgetFrame& frame);

// Called by the host when it drops its painter: forgets the image ids without releasing them.
void JonesHudDpadWidget_Reset(void);

#ifdef J3D_TEST
#include <Jones3D/types.h>

// Test surface: uses a scheme instead of the loaded active scheme.
void JonesHudDpadWidget_SetSchemeForTest(const JonesControlsScheme* pScheme);

struct JonesHudDpadWidgetSlotForTest
{
    int slot = 0;          // 0 middle, 1 up, 2 right, 3 down, 4 left
    int action = -1;       // -1 middle, 0 lighter, 1 health, 2 previous weapon, 3 next weapon
    int inventoryId = 0;
    bool bHasIcon = false;
    bool bShowName = false;
    babylon::ui::Rect slotRect;
    babylon::ui::Rect iconRect;
};

// Test surface: describes the slots the current bindings and snapshot would draw, in draw order.
std::size_t JonesHudDpadWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesHudDpadWidgetSlotForTest* pOut, std::size_t maxSlots);

// Test surface: counts addImage and releaseImage calls made by the widget.
std::size_t JonesHudDpadWidget_ImagesMadeForTest(void);
std::size_t JonesHudDpadWidget_ImagesReleasedForTest(void);
void JonesHudDpadWidget_ResetStatsForTest(void);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_DPAD_WIDGET_H
