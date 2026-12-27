// Added: the weapon wheel's two hint lines. On the weapon page the first line is the slot hint
// and the second names the health button ("Healing items"); on the healing page the first names
// what pressing health does on the marked item and the second returns to weapons. A line whose
// pad button is unbound is hidden. Icons are loaded in Prepare, so Draw loads nothing.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHEALTHHINT_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHEALTHHINT_H
#ifndef __cplusplus
#error "JonesWeaponWheelHealthHint.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Types.h>

#include <string>

// Resolves the bound health and lighter buttons for the last used pad and loads their icons.
void JonesWeaponWheelHealthHint_Prepare(JonesHudWidgetFrame& frame);

// Draws the two hint lines that belong to the current wheel page while a pad-opened wheel is
// open.
void JonesWeaponWheelHealthHint_Draw(JonesHudWidgetFrame& frame, float fade);

// Forgets the cached icons and bindings when the host drops its painter and icon cache.
void JonesWeaponWheelHealthHint_Reset(void);

// The loaded health button icon, for the healing page's set-item badge. 0 before Prepare loaded
// a bound icon.
babylon::ui::ImageId JonesWeaponWheelHealthHint_GetHealthIcon(void);

#ifdef J3D_TEST
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>

#include <babylon/ui/Painter.h>

struct JonesWeaponWheelHealthHintLineForTest
{
    bool bShown = false;
    bool bBound = false;
    bool bHasIcon = false;
    std::string text;
    std::string path;
    babylon::ui::Rect backdrop;
    babylon::ui::Rect iconRect;
    babylon::ui::Rect textRect;
    babylon::ui::Color textColor;
};

struct JonesWeaponWheelHealthHintLayoutForTest
{
    JonesWeaponWheelHealthHintLineForTest aLines[2];
};

// Test seam: uses a scheme instead of the loaded active scheme, shared with the slot hint.
void JonesWeaponWheelHealthHint_SetSchemeForTest(const JonesControlsScheme* pScheme);

JonesWeaponWheelHealthHintLayoutForTest JonesWeaponWheelHealthHint_DescribeForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHEALTHHINT_H
