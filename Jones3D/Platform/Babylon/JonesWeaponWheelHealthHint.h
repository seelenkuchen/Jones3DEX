// Added: the weapon wheel's healing line. Shown below the slot hint for the whole time a
// pad-opened wheel is open and the pad part is active, it names the bound health button and the
// current healing choice. Its icons are loaded in Prepare, so Draw loads nothing.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHEALTHHINT_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHEALTHHINT_H
#ifndef __cplusplus
#error "JonesWeaponWheelHealthHint.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/ui/Types.h>

#include <string>

// Resolves the bound health button for the last used pad and loads its icon.
void JonesWeaponWheelHealthHint_Prepare(JonesHudWidgetFrame& frame);

// Draws "<icon> Healing: <choice>" directly below the slot hint while a pad-opened wheel is
// open and a pad button is bound to health. A chosen item that is not carried is drawn dimmed.
void JonesWeaponWheelHealthHint_Draw(JonesHudWidgetFrame& frame, float fade);

// Forgets the cached icon and binding when the host drops its painter and icon cache.
void JonesWeaponWheelHealthHint_Reset(void);

#ifdef J3D_TEST
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>

#include <babylon/ui/Painter.h>

struct JonesWeaponWheelHealthHintLayoutForTest
{
    bool bShown = false;
    bool bBound = false;
    bool bHasIcon = false;
    bool bDimmed = false;
    std::string text;
    std::string path;
    babylon::ui::Rect backdrop;
    babylon::ui::Rect iconRect;
    babylon::ui::Rect textRect;
    babylon::ui::Color textColor;
};

// Test seam: uses a scheme instead of the loaded active scheme, shared with the slot hint.
void JonesWeaponWheelHealthHint_SetSchemeForTest(const JonesControlsScheme* pScheme);

JonesWeaponWheelHealthHintLayoutForTest JonesWeaponWheelHealthHint_DescribeForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHEALTHHINT_H
