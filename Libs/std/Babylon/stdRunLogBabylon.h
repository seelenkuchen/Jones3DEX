// Added: the entry points' side of the run log (stdRunLog.h) in the Babylon column: starting it,
// opening its file and describing the system in it.
#ifndef STD_STDRUNLOGBABYLON_H
#define STD_STDRUNLOGBABYLON_H
#ifndef __cplusplus
#error "stdRunLogBabylon.h is C++ only; C code uses stdRunLog.h."
#endif

#include <memory>
#include <string>

namespace babylon::files
{
    class FileSystem;
}

namespace babylon::platform
{
    class SdlLogCapture;
}

namespace babylon::render
{
    struct DeviceInfo;
}

// The run log of this program, from construction to destruction. Make one at the start of main(),
// before anything that can fail; its construction is time 0 of the log. Messages are kept until
// Open() names the directory. From the start it takes Babylon's log and SDL's own, and whatever is
// given to stdRunLog_Write(). One per program: a second one after the first writes nothing.
class StdRunLogSession
{
public:
    // Writes the first lines: the game's version, the date and the system. rFileSystem names the
    // home folder to keep out of the log; it is not used after the constructor.
    explicit StdRunLogSession(babylon::files::FileSystem& rFileSystem);

    // Writes the counts still held and closes the file.
    ~StdRunLogSession();

    StdRunLogSession(const StdRunLogSession&) = delete;
    StdRunLogSession& operator=(const StdRunLogSession&) = delete;

    // Opens the file in the user directory ("" is the working directory), creating the directory
    // when missing. The first call decides for the whole program; later ones do nothing.
    void Open(const std::string& userDir);

private:
    std::unique_ptr<babylon::platform::SdlLogCapture> m_pSdlLogCapture;
};

// Ends the log before its session does, for a run that ends in another way than it should: pLastLine
// says how and replaces the line of a normal end. Later messages are not written.
void stdRunLog_Close(const char* pLastLine);

// Writes the graphics backend, the graphics card and its driver.
void stdRunLog_WriteDevice(const babylon::render::DeviceInfo& info);

#endif // STD_STDRUNLOGBABYLON_H
