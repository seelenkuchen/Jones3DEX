#ifndef JONES3D_JONESRUNLOGFILTER_H
#define JONES3D_JONESRUNLOGFILTER_H
#include <j3dcore/j3d.h>
#include <std/General/stdRunLog.h>

#include <stdbool.h>

J3D_EXTERN_C_START

// Added: decides which messages of the game log belong in the run log. pText is a finished message
// that starts with its source, "sithWeapon.c(12): ...", as stdPrintf writes it.
//
// Warnings and errors always belong there, and so do the status messages about starting up, loading
// and the display. What the game reports while it is played, such as the quick whip or the
// interaction prompt, does not, and neither do debug messages. bDetailed adds the first with a
// logLevel of JONES_LOGLEVEL_NORMAL or higher and the second with JONES_LOGLEVEL_VERBOSE. The
// console's and multiplayer's messages stay out even then: they hold what players type and their
// names, which start out as the name of the computer.
bool J3DAPI JonesRunLogFilter_Keeps(StdRunLogLevel level, const char* pText, bool bDetailed, int logLevel);

J3D_EXTERN_C_END
#endif // JONES3D_JONESRUNLOGFILTER_H
