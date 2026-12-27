// Added: the right side of the Button Layout screen: the pad diagram with its callouts and the
// mouse diagram with the mouse button callouts.
#pragma once

#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>

void JonesUiButtonLayout_DrawCallouts(const JonesUiButtonLayoutModel& model,
    babylon::ui::Painter& painter, const babylon::ui::Size& canvas,
    const babylon::ui::Skin& skin, const JonesUiButtonLayoutAssets& assets);
