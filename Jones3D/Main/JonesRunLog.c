#include "JonesRunLog.h"
#include "JonesRunLogFilter.h"

#include <std/General/std.h>
#include <std/General/stdConfig.h>
#include <std/General/stdRunLog.h>
#include <std/General/stdUtil.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Longer than any message: stdPrintf formats into 2048 bytes.
#define JONESRUNLOG_MAXTEXT 4096

// The print functions of the host services, each with the one it stands in front of.
typedef enum eJonesRunLogPrint
{
    JONESRUNLOG_PRINT_STATUS  = 0,
    JONESRUNLOG_PRINT_MESSAGE = 1,
    JONESRUNLOG_PRINT_WARNING = 2,
    JONESRUNLOG_PRINT_ERROR   = 3,
    JONESRUNLOG_PRINT_DEBUG   = 4,
    JONESRUNLOG_PRINT_COUNT
} JonesRunLogPrint;

static tPrintfFunc JonesRunLog_apfNext[JONESRUNLOG_PRINT_COUNT] = { NULL };
static bool JonesRunLog_bDetailed = false;
static int JonesRunLog_logLevel   = 0;

static char JonesRunLog_aLastSettings[JONESRUNLOG_MAXTEXT] = { 0 };

static int JonesRunLog_Print(JonesRunLogPrint print, StdRunLogLevel level, const char* pFormat, va_list args)
{
    char aText[JONESRUNLOG_MAXTEXT];
    vsnprintf(aText, sizeof(aText), pFormat, args);

    if ( JonesRunLogFilter_Keeps(level, aText, JonesRunLog_bDetailed, JonesRunLog_logLevel) )
    {
        stdRunLog_Write(level, aText);
    }

    const tPrintfFunc pfNext = JonesRunLog_apfNext[print];
    return pfNext ? pfNext("%s", aText) : 0;
}

static int J3DAPI JonesRunLog_PrintStatus(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    const int result = JonesRunLog_Print(JONESRUNLOG_PRINT_STATUS, STDRUNLOG_STATUS, pFormat, args);
    va_end(args);
    return result;
}

static int J3DAPI JonesRunLog_PrintMessage(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    const int result = JonesRunLog_Print(JONESRUNLOG_PRINT_MESSAGE, STDRUNLOG_STATUS, pFormat, args);
    va_end(args);
    return result;
}

static int J3DAPI JonesRunLog_PrintWarning(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    const int result = JonesRunLog_Print(JONESRUNLOG_PRINT_WARNING, STDRUNLOG_WARNING, pFormat, args);
    va_end(args);
    return result;
}

static int J3DAPI JonesRunLog_PrintError(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    const int result = JonesRunLog_Print(JONESRUNLOG_PRINT_ERROR, STDRUNLOG_ERROR, pFormat, args);
    va_end(args);
    return result;
}

static int J3DAPI JonesRunLog_PrintDebug(const char* pFormat, ...)
{
    va_list args;
    va_start(args, pFormat);
    const int result = JonesRunLog_Print(JONESRUNLOG_PRINT_DEBUG, STDRUNLOG_DEBUG, pFormat, args);
    va_end(args);
    return result;
}

static void JonesRunLog_InstallPrint(tPrintfFunc* ppfPrint, JonesRunLogPrint print, tPrintfFunc pfOwn)
{
    if ( *ppfPrint != pfOwn )
    {
        JonesRunLog_apfNext[print] = *ppfPrint;
        *ppfPrint                  = pfOwn;
    }
}

void J3DAPI JonesRunLog_Install(tHostServices* pHS, bool bDetailed, int logLevel)
{
    JonesRunLog_bDetailed = bDetailed;
    JonesRunLog_logLevel  = logLevel;

    JonesRunLog_InstallPrint(&pHS->pStatusPrint, JONESRUNLOG_PRINT_STATUS, JonesRunLog_PrintStatus);
    JonesRunLog_InstallPrint(&pHS->pMessagePrint, JONESRUNLOG_PRINT_MESSAGE, JonesRunLog_PrintMessage);
    JonesRunLog_InstallPrint(&pHS->pWarningPrint, JONESRUNLOG_PRINT_WARNING, JonesRunLog_PrintWarning);
    JonesRunLog_InstallPrint(&pHS->pErrorPrint, JONESRUNLOG_PRINT_ERROR, JonesRunLog_PrintError);
    JonesRunLog_InstallPrint(&pHS->pDebugPrint, JONESRUNLOG_PRINT_DEBUG, JonesRunLog_PrintDebug);
}

void JonesRunLog_WriteSettings(void)
{
    // What the file stores, not what the options come to: an option that is missing has its default.
    char aGraphics[1024] = "none";
    char aRenderer[2560] = "none";
    stdConfig_GetObjectText("graphics", aGraphics, sizeof(aGraphics));
    stdConfig_GetObjectText("engine.renderer", aRenderer, sizeof(aRenderer));

    char aSettings[JONESRUNLOG_MAXTEXT];
    STD_FORMAT(aSettings, "Settings in Jones.cfg, others at their default: graphics %s, engine.renderer %s",
        aGraphics, aRenderer);
    if ( strcmp(aSettings, JonesRunLog_aLastSettings) != 0 )
    {
        STD_STRCPY(JonesRunLog_aLastSettings, aSettings);
        stdRunLog_Write(STDRUNLOG_STATUS, aSettings);
    }
}

void JonesRunLog_WriteDisplay(void)
{
    JonesRunLog_WriteSettings();
    stdRunLog_WriteDisplay();
}
