// Added: the interaction prompt's HUD widget. The shared HUD code caches the prompt kind in
// JonesHudPrompt.c; this widget draws the bound button icon and the verb at the bottom centre of
// the window, above the game frame and below any menu overlay. JonesHudOverlay hosts it.
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_PROMPT_WIDGET_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_PROMPT_WIDGET_H
#ifndef __cplusplus
#error "JonesHudPromptWidget.h is C++ only: it names JonesHudWidget types."
#endif

#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

// True when the cached interaction has a verb to show. Reads cached state only and touches no
// render device.
bool JonesHudPromptWidget_WantsDraw(void);

// Draws the verb and the active scheme's binding icon at the bottom centre of the host frame.
void JonesHudPromptWidget_Draw(JonesHudWidgetFrame& frame);

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_PROMPT_WIDGET_H
