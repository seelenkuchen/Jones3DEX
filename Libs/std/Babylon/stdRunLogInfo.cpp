// Added: the run log's lines about the graphics device and the display.
#include <format>
#include <string>

#include <babylon/platform/Window.h>
#include <babylon/render/Device.h>

#include <std/General/stdDisplay.h>
#include <std/General/stdRunLog.h>

#include "stdBabylon.h"
#include "stdRunLogBabylon.h"

namespace
{

    std::string OrUnknown(const std::string& text)
    {
        return text.empty() ? "unknown" : text;
    }

}

void stdRunLog_WriteDevice(const babylon::render::DeviceInfo& info)
{
    stdRunLog_Write(STDRUNLOG_STATUS, std::format("Graphics backend: {}", info.backend).c_str());
    stdRunLog_Write(STDRUNLOG_STATUS, std::format("Graphics card: {}", OrUnknown(info.adapterName)).c_str());
    stdRunLog_Write(STDRUNLOG_STATUS, std::format("Graphics driver: {}, version {}", OrUnknown(info.driverName),
        OrUnknown(info.driverVersion)).c_str());
}

extern "C" void stdRunLog_WriteDisplay(void)
{
    uint32_t width  = 0;
    uint32_t height = 0;
    stdDisplay_GetBackBufferSize(&width, &height);
    std::string text = std::format("Display: the game renders {}x{}", width, height);

    const StdBabylonContext* pContext = stdBabylon_GetContext();
    if ( pContext && pContext->pWindow )
    {
        const babylon::platform::Size size    = pContext->pWindow->size();
        const babylon::platform::Size desktop = pContext->pWindow->desktopSize();
        text += std::format(", window {}x{} ({}), desktop {}x{}", size.width, size.height,
            pContext->pWindow->fullscreen() ? "fullscreen" : "windowed", desktop.width, desktop.height);
    }
    else
    {
        text += ", no window";
    }

    stdRunLog_Write(STDRUNLOG_STATUS, text.c_str());
}
