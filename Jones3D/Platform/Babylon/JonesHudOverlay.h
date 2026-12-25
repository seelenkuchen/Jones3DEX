// Added: the HUD overlay host. It owns the present overlay's painter, font and PNG icon cache and
// draws the fixed table of HUD widgets in one pass, below any menu overlay. The D-pad display draws
// first, the interaction prompt second and the weapon wheel last; see JonesHudWidget.h for the
// widget contract, JonesHudDpadWidget.cpp for the D-pad display, JonesHudPromptWidget.cpp for the
// prompt and JonesWeaponWheelWidget.cpp for the weapon wheel.
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_OVERLAY_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_OVERLAY_H
#include <j3dcore/j3d.h>

J3D_EXTERN_C_START

// Installs the HUD overlay when the render device is open. Safe to call every frame: a display
// restart that clears the render state installs it again. Does nothing before the first display.
void JonesHudOverlay_EnsureInstalled(void);

// Clears the overlay and releases its painter and assets. Safe when nothing is installed and
// before the display closes.
void JonesHudOverlay_Shutdown(void);

J3D_EXTERN_C_END

#ifdef J3D_TEST
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>

#include <babylon/render/CommandList.h>

#include <span>

struct StdRenderBabylonOverlayTarget;

// Test surface: runs the host draw with the given widget table, so a case can exercise table
// order and skipping without registering a production widget.
bool JonesHudOverlay_DrawForTest(std::span<const JonesHudWidget> widgets,
    babylon::render::CommandList& list, const StdRenderBabylonOverlayTarget& target);

// Test surface: the production widget table, for cases that drive the real prompt.
std::span<const JonesHudWidget> JonesHudOverlay_WidgetsForTest(void);
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_OVERLAY_H
