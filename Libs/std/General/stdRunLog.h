#ifndef STD_STDRUNLOG_H
#define STD_STDRUNLOG_H
#include <j3dcore/j3d.h>

J3D_EXTERN_C_START

// Added: the log file every run writes, whatever log.mode says: JonesLog.txt in the user directory,
// with the run before it as JonesLog-previous.txt. It is made to be sent to somebody else after a
// crash, so each line reaches the operating system at once, the file has a fixed size limit and the
// player's home folder and user name are taken out. The Babylon column's entry points open it
// (stdRunLogBabylon.h). The Null column, which only runs tests and traces, writes no file: there
// every function here does nothing.

typedef enum eStdRunLogLevel
{
    STDRUNLOG_DEBUG   = 0,
    STDRUNLOG_STATUS  = 1,
    STDRUNLOG_WARNING = 2,
    STDRUNLOG_ERROR   = 3
} StdRunLogLevel;

// Adds one message, with or without a newline at its end. A message that keeps coming is written
// once and then counted. May be called at any time and from any thread; before the file is open the
// message is kept and written later. NULL and "" are ignored. Never fails visibly: when the file
// cannot be written, the message is dropped.
void J3DAPI stdRunLog_Write(StdRunLogLevel level, const char* pText);

// Adds the size of the game window, of the desktop and of the picture the game renders. Call it once
// the display is open and after it was opened again. Main thread only.
void stdRunLog_WriteDisplay(void);

// The absolute path of this run's log file, for showing it to the player: UTF-8, not redacted. ""
// when no file could be opened. The pointer stays valid until the program ends.
const char* stdRunLog_GetPath(void);

J3D_EXTERN_C_END
#endif // STD_STDRUNLOG_H
