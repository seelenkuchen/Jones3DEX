// Added: tells the player that the graphics card is lost and ends the process. See JonesDeviceLost.h.
#include <Jones3D/Platform/Babylon/JonesDeviceLost.h>

#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <babylon/platform/Platform.h>
#include <babylon/platform/Window.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdRunLogBabylon.h>
#include <std/General/stdRunLog.h>

#include <cstdio>
#include <cstdlib>
#include <string>

namespace
{
    bool g_bReported = false;

    void AddLogPath(std::string& rText, const char* pSentence, const char* pLogPath)
    {
        if ( pLogPath && pLogPath[0] )
        {
            rText += std::string("\n\n") + pSentence + "\n" + pLogPath;
        }
    }

    void Show(babylon::platform::Platform* pPlatform, const JonesDeviceLostMessage& message)
    {
        fprintf(stderr, "ERROR: %s: %s\n", message.title.c_str(), message.text.c_str());
        if ( pPlatform )
        {
            // The platform logs a box that could not be shown.
            static_cast<void>(pPlatform->showMessageBox(message.title, message.text));
        }
    }
}

JonesDeviceLostMessage JonesDeviceLost_GetGameMessage(const char* pLogPath)
{
    JonesDeviceLostMessage message;
    message.title = JonesUiText_Get("Graphics card problem");
    message.text  = JonesUiText_Get("The graphics card stopped responding, so the game has to close.");
    message.text += "\n\n";
    message.text += JonesUiText_Get("Progress since your last save is lost.");
    AddLogPath(message.text, JonesUiText_Get("A log of this run is in:"), pLogPath);
    return message;
}

JonesDeviceLostMessage JonesDeviceLost_GetSetupMessage(const char* pLogPath)
{
    JonesDeviceLostMessage message;
    message.title = "Graphics card problem";
    message.text  = "The graphics card stopped responding, so the setup has to close.\n\n"
                    "Start the game again to repeat the setup.";
    AddLogPath(message.text, "A log of this run is in:", pLogPath);
    return message;
}

bool JonesDeviceLost_Report()
{
    if ( !stdBabylon_IsRenderDeviceLost() )
    {
        return false;
    }

    if ( g_bReported )
    {
        return true;
    }
    g_bReported = true;

    const StdBabylonContext& context = *stdBabylon_GetContext();
    if ( context.pWindow && context.pWindow->fullscreen() )
    {
        // The box could end up behind a fullscreen window.
        static_cast<void>(context.pWindow->setFullscreen(false));
    }

    Show(context.pWindow ? context.pPlatform : nullptr,
        JonesDeviceLost_GetGameMessage(stdRunLog_GetPath()));
    return true;
}

void JonesDeviceLost_ReportSetup(babylon::platform::Platform& rPlatform)
{
    Show(&rPlatform, JonesDeviceLost_GetSetupMessage(stdRunLog_GetPath()));
}

void JonesDeviceLost_EndProcess()
{
    stdRunLog_Close("The game closed because the graphics card stopped responding.");
    fflush(nullptr);
    std::_Exit(1);
}

#ifdef J3D_TEST
void JonesDeviceLost_ResetForTest()
{
    g_bReported = false;
}
#endif
