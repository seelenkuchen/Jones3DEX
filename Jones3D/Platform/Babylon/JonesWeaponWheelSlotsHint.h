// Added: the weapon wheel's slot hint line and assigned-place button icons. On a pad-opened wheel
// the hint sits below the ring and names the bound previous/next weapon buttons, and assigned
// places show their button icon. On a keyboard-opened wheel the assign line is hidden and, while
// the Q part is active on the weapon page, the Q icon marks the place of the weapon a tap of Q
// draws. Both use the icons loaded in Prepare, so Draw loads nothing.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELSLOTSHINT_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELSLOTSHINT_H
#ifndef __cplusplus
#error "JonesWeaponWheelSlotsHint.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Types.h>

#include <cstddef>
#include <string>

// Resolves the buttons of the current opener's side and loads their icons: the bound
// previous/next weapon buttons for the pad, or Q for a keyboard-opened wheel.
void JonesWeaponWheelSlotsHint_Prepare(JonesHudWidgetFrame& frame);

// Draws the button icon on each assigned place, or the Q icon on the place the draw weapon
// occupies on a keyboard-opened wheel.
void JonesWeaponWheelSlotsHint_DrawAssignedIcons(JonesHudWidgetFrame& frame, float scale,
    float fade);

// Draws the "Assign using <icon> or <icon>" line below the ring when a pad-opened wheel has the
// marked place holding a found weapon and at least one button is bound.
void JonesWeaponWheelSlotsHint_Draw(JonesHudWidgetFrame& frame, float fade);

// Forgets the cached icons, bindings and latched opener when the host drops its painter and
// icon cache.
void JonesWeaponWheelSlotsHint_Reset(void);

#ifdef J3D_TEST
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>

#include <babylon/ui/Painter.h>

struct JonesWeaponWheelSlotsHintLayoutForTest
{
    bool bShown = false;
    bool bLeftBound = false;
    bool bRightBound = false;
    bool bHasLeftIcon = false;
    bool bHasRightIcon = false;
    bool bHasOr = false;
    std::string prefixText;
    std::string orText;
    std::string leftPath;
    std::string rightPath;
    babylon::ui::Rect backdrop;
    babylon::ui::Rect prefixRect;
    babylon::ui::Rect leftIconRect;
    babylon::ui::Rect orRect;
    babylon::ui::Rect rightIconRect;
};

struct JonesWeaponWheelAssignedIconForTest
{
    int place = 0;
    int slot = 0;
    int weaponId = 0;
    bool bQBadge = false;
    bool bHasIcon = false;
    babylon::ui::Rect rect;
};

// Test seam: uses a scheme instead of the loaded active scheme.
void JonesWeaponWheelSlotsHint_SetSchemeForTest(const JonesControlsScheme* pScheme);

JonesWeaponWheelSlotsHintLayoutForTest JonesWeaponWheelSlotsHint_DescribeForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth);

std::size_t JonesWeaponWheelSlotsHint_DescribeAssignedForTest(float canvasWidth,
    float pixelScale, float scale, JonesWeaponWheelAssignedIconForTest* pOut,
    std::size_t maxIcons);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELSLOTSHINT_H
