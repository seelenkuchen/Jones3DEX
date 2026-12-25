// Added: the contract of one gameplay HUD widget drawn by JonesHudOverlay. The host owns the
// painter, font and icon cache and calls these callbacks in table order inside one painter frame.
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_WIDGET_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_WIDGET_H
#ifndef __cplusplus
#error "JonesHudWidget.h is C++ only: it names babylon::ui and render types."
#endif

#include <babylon/ui/Painter.h>

namespace babylon::uirender
{
    class RenderPainter;
}

struct StdBabylonContext;

// One host frame handed to a widget. The painter has begun and is ended by the host; canvasHeight
// is 480 and canvasWidth follows the target's aspect ratio. LoadIcon loads a Data/ui-relative PNG
// through the host's cache, returning 0 when it is missing.
struct JonesHudWidgetFrame
{
    babylon::uirender::RenderPainter& painter;
    StdBabylonContext& context;
    babylon::ui::FontId font = 0;
    float canvasWidth = 0.0f;
    float canvasHeight = 0.0f;
    // Device pixels per canvas unit: the target height divided by 480.
    float pixelScale = 1.0f;

    babylon::ui::ImageId (*pfLoadIcon)(void* pUser, const char* pPath) = nullptr;
    void* pIconUser = nullptr;

    babylon::ui::ImageId LoadIcon(const char* pPath) const
    {
        if ( !pfLoadIcon || !pPath )
        {
            return 0;
        }
        return pfLoadIcon(pIconUser, pPath);
    }

    // Added: loads the HUD font at a canvas pixel height, cached by the host for the painter's
    // lifetime. Call it from pfPrepare only, where the host can create the atlas before begin();
    // Draw uses only ids loaded there. Returns 0 when no loader is installed or it cannot load.
    babylon::ui::FontId (*pfLoadFont)(void* pUser, int canvasHeight) = nullptr;
    void* pFontUser = nullptr;

    babylon::ui::FontId LoadFont(int canvasHeight) const
    {
        if ( !pfLoadFont || canvasHeight <= 0 )
        {
            return 0;
        }
        return pfLoadFont(pFontUser, canvasHeight);
    }
};

// One widget of the host's fixed table. pfWantsDraw is cheap and touches no render device;
// pfReset may be null and is called whenever the host drops its painter and icon cache, so the
// widget forgets its image ids. pfPrepare may be null; the host calls it for a wanting widget
// before begin(), where addImage() and releaseImage() are allowed. pfWantsPrepare may be null;
// when true the host calls pfPrepare even without drawing, so a widget can make its images ahead
// while it is closed.
struct JonesHudWidget
{
    bool (*pfWantsDraw)();
    void (*pfDraw)(JonesHudWidgetFrame& frame);
    void (*pfReset)();
    void (*pfPrepare)(JonesHudWidgetFrame& frame) = nullptr;
    bool (*pfWantsPrepare)() = nullptr;
};

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_WIDGET_H
