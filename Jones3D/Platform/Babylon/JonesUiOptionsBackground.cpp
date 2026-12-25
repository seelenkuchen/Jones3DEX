// Added: the darkened background wrapper of the tabbed Options screen; see
// JonesUiOptionsBackground.h.
#include <Jones3D/Platform/Babylon/JonesUiOptionsBackground.h>

JonesUiModalBackground JonesUiOptions_DarkenBackground(const JonesUiModalBackground& background,
    babylon::ui::Painter& painter, babylon::ui::Ui& ui)
{
    if ( background.image == 0 && !background.draw )
    {
        return JonesUiModalBackground{};
    }

    const babylon::ui::Color dim = ui.skin().dim;
    const std::function<void()> previousOverlay = background.overlay;
    JonesUiModalBackground dark = background;
    dark.overlay = [&painter, &ui, dim, previousOverlay]()
    {
        if ( previousOverlay )
        {
            previousOverlay();
        }

        const babylon::ui::Size canvas = ui.canvasSize();
        painter.fillRect(babylon::ui::Rect{ 0.0f, 0.0f, canvas.width, 480.0f }, dim);
    };
    return dark;
}
