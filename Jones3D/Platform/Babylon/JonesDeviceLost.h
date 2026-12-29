// Added: the end of a run whose graphics card stopped responding or went away
// (stdDisplay_IsDeviceLost). The game loop ends by itself then, like on a closed window; this tells
// the player and ends the process. Nothing here uses the render device: the message is the
// platform's own box.
#ifndef JONES3D_PLATFORM_BABYLON_JONESDEVICELOST_H
#define JONES3D_PLATFORM_BABYLON_JONESDEVICELOST_H
#ifndef __cplusplus
#error "JonesDeviceLost.h is C++ only: it names std::string."
#endif

#include <string>

namespace babylon::platform
{
    class Platform;
}

struct JonesDeviceLostMessage
{
    std::string title;
    std::string text; // paragraphs separated by empty lines
};

// The game's message in the menu language (JonesUiText.h), with the path of the run's log
// (stdRunLog_GetPath) in its last paragraph; without that paragraph when pLogPath is NULL or "".
JonesDeviceLostMessage JonesDeviceLost_GetGameMessage(const char* pLogPath);

// The same for the setup, in English like all of its texts. Nothing is lost there.
JonesDeviceLostMessage JonesDeviceLost_GetSetupMessage(const char* pLogPath);

// Call before showing any other error box, and at the end of a run while its context is still
// installed. False, with nothing done, while the context's render device isn't lost. Otherwise true,
// and the first call of the process prints the message to stderr and, when the context has a game
// window, leaves fullscreen and shows the box, which blocks until the player closes it. Later calls
// show nothing: the errors that follow the loss are not the player's concern.
bool JonesDeviceLost_Report();

// Shows the setup's message.
void JonesDeviceLost_ReportSetup(babylon::platform::Platform& rPlatform);

// Ends the run log with a line that says why, and the process with exit code 1. Runs no destructors
// and no exit handlers: the graphics driver has some of its own, which can wait for the graphics
// card for ever.
[[noreturn]] void JonesDeviceLost_EndProcess();

#ifdef J3D_TEST
void JonesDeviceLost_ResetForTest(); // the next JonesDeviceLost_Report shows its message again
#endif

#endif // JONES3D_PLATFORM_BABYLON_JONESDEVICELOST_H
