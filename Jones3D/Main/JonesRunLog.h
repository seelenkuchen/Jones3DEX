#ifndef JONES3D_JONESRUNLOG_H
#define JONES3D_JONESRUNLOG_H
#include <j3dcore/j3d.h>
#include <std/types.h>

#include <stdbool.h>

J3D_EXTERN_C_START

// Added: what the game writes to the run log (std/General/stdRunLog.h), the log file of every run.

// Puts the run log in front of the five print functions of pHS: a message goes to the run log when
// JonesRunLogFilter_Keeps() says so, and then to the function that was there, unchanged. Call it
// again after one of the functions was replaced; a function already covered is left alone. With
// bDetailed the run log also takes what the filter leaves out, up to logLevel (JONES_LOGLEVEL_*).
// One tHostServices per program.
void J3DAPI JonesRunLog_Install(tHostServices* pHS, bool bDetailed, int logLevel);

// Writes the graphics settings that are stored in Jones.cfg, and the display sizes. The settings are
// left out when they are the same as the last time.
void JonesRunLog_WriteDisplay(void);

// Writes the graphics settings alone, for the moment before the display is opened.
void JonesRunLog_WriteSettings(void);

J3D_EXTERN_C_END
#endif // JONES3D_JONESRUNLOG_H
