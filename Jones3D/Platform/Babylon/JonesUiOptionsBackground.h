// Added: the darkened background wrapper of the tabbed Options screen; see JonesUiOptions.cpp.
#ifndef JONES3D_PLATFORM_BABYLON_JONESUIOPTIONSBACKGROUND_H
#define JONES3D_PLATFORM_BABYLON_JONESUIOPTIONSBACKGROUND_H
#ifndef __cplusplus
#error "JonesUiOptionsBackground.h is C++ only: it names babylon::ui types."
#endif

#include <Jones3D/Platform/Babylon/JonesUiModal.h>

// Wraps the menu background so the Options screen draws it darkened (ADR-0028). The overlay
// draws the image and the dim at native resolution; draw stays in the game renderer.
JonesUiModalBackground JonesUiOptions_DarkenBackground(const JonesUiModalBackground& background,
    babylon::ui::Painter& painter, babylon::ui::Ui& ui);

#endif // JONES3D_PLATFORM_BABYLON_JONESUIOPTIONSBACKGROUND_H
