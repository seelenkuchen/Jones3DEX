#include "JonesRunLogFilter.h"

#include <Jones3D/types.h>

#include <std/General/stdUtil.h>

#include <string.h>

// The gameplay library reports what happens while playing; of its files only these report loading.
static const char* const JonesRunLogFilter_aSithFiles[] = { "sithWorld.c(", "sithGamesave.c(" };

// The files outside of it whose status messages are about playing.
static const char* const JonesRunLogFilter_aChattyFiles[] = { "JonesHud.c(", "JonesConsole.c(" };

// The files whose messages can hold a player's name or words.
static const char* const JonesRunLogFilter_aPersonalFiles[] = { "sithConsole.c(", "sithMulti.c(", "sithComm.c(" };

static bool JonesRunLogFilter_StartsWithAny(const char* pText, const char* const* apPrefixes, size_t numPrefixes)
{
    for ( size_t i = 0; i < numPrefixes; ++i )
    {
        if ( strncmp(pText, apPrefixes[i], strlen(apPrefixes[i])) == 0 )
        {
            return true;
        }
    }

    return false;
}

bool J3DAPI JonesRunLogFilter_Keeps(StdRunLogLevel level, const char* pText, bool bDetailed, int logLevel)
{
    if ( level >= STDRUNLOG_WARNING )
    {
        return true;
    }

    if ( JonesRunLogFilter_StartsWithAny(pText, JonesRunLogFilter_aPersonalFiles,
             STD_ARRAYLEN(JonesRunLogFilter_aPersonalFiles)) )
    {
        return false;
    }

    if ( level == STDRUNLOG_DEBUG )
    {
        return bDetailed && logLevel >= JONES_LOGLEVEL_VERBOSE;
    }

    if ( bDetailed && logLevel >= JONES_LOGLEVEL_NORMAL )
    {
        return true;
    }

    if ( strncmp(pText, "sith", 4) == 0 )
    {
        return JonesRunLogFilter_StartsWithAny(pText, JonesRunLogFilter_aSithFiles,
            STD_ARRAYLEN(JonesRunLogFilter_aSithFiles));
    }

    return !JonesRunLogFilter_StartsWithAny(pText, JonesRunLogFilter_aChattyFiles,
        STD_ARRAYLEN(JonesRunLogFilter_aChattyFiles));
}
