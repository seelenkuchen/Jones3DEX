// Added: the weapon wheel widget's opening and closing fade on the real-time clock. The fade
// belongs to the host's widget, not the game layer, because the game runs slower while open.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELWIDGET_FADE_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELWIDGET_FADE_H
#ifndef __cplusplus
#error "JonesWeaponWheelWidgetFade.h is C++ only: it uses the widget's C++ helpers."
#endif

// Refreshes the fade state from the wheel state, snapshot and real-time clock.
void JonesWeaponWheelWidgetFade_Update(void);

// True while the wheel is showing (including the closing fade).
bool JonesWeaponWheelWidgetFade_IsShowing(void);

// Current opacity in 0..1 and whole-wheel scale from 0.94 to 1.
float JonesWeaponWheelWidgetFade_GetOpacity(void);
float JonesWeaponWheelWidgetFade_GetScale(void);

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELWIDGET_FADE_H
