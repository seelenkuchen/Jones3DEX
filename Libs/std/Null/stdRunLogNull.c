// Added: the Null column's run log. The column runs tests and traces only, so it writes no file.
#include <std/General/stdRunLog.h>

void J3DAPI stdRunLog_Write(StdRunLogLevel level, const char* pText)
{
    J3D_UNUSED(level);
    J3D_UNUSED(pText);
}

void stdRunLog_WriteDisplay(void)
{}

const char* stdRunLog_GetPath(void)
{
    return "";
}
