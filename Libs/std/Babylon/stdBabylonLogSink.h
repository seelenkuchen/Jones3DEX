// The Babylon log sink's flush entry point, callable from the C startup code that installs the
// game log's host services. It writes the records the sink buffered before std_g_pHS existed.
#ifndef STD_STDBABYLONLOGSINK_H
#define STD_STDBABYLONLOGSINK_H

#include <j3dcore/j3d.h>

#include <stdbool.h>

J3D_EXTERN_C_START

// Writes the Babylon log records buffered before the game log's host services existed, in arrival
// order, once stdStartup has installed them. Also writes the "N early engine messages were
// dropped" line when the buffer overflowed. Safe to call when nothing is buffered or no host
// services exist (then it does nothing).
void stdBabylon_FlushLogSink(void);

// True on the thread that is passing a Babylon record on to the game log right now. The run log
// (stdRunLog.h) takes Babylon's records directly, so it leaves out the game log's copy of them.
bool stdBabylon_IsForwardingLog(void);

J3D_EXTERN_C_END

#endif // STD_STDBABYLONLOGSINK_H
