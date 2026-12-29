// Added: the bounded text file behind the run log (stdRunLog.h). It never grows past a fixed size:
// when it is full, the first lines and the newest ones stay, and a line in between says how many
// were dropped.
//
// How the limit holds: a line is only appended when it fits. When it does not, the newest
// tailBytes are copied down to just behind the head, over the oldest lines there, and the file is
// cut behind them. The copy never overlaps its source, so a process that dies in the middle of it
// still leaves the newest lines in the file. The room this frees has to fill up again before the
// next copy, so a full file is not rewritten for every line.
//
// Every line is handed to the operating system before WriteLine() returns, so it survives a crash
// of the process. Nothing is synced to the disk. No failure is logged or thrown: this is what the
// log writes to. Not thread-safe; StdRunLogWriter serializes its calls.
#ifndef STD_STDRUNLOGFILE_H
#define STD_STDRUNLOGFILE_H

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

// The sizes of a StdRunLogFile, in bytes. Values that do not fit together are reduced: the head to
// a quarter of maxBytes, a line to a sixteenth, the tail to half of what the head and gap leave.
struct StdRunLogFileLimits
{
    size_t maxBytes     = 2000000; // the file never gets larger
    size_t headBytes    = 256000;  // kept from the start of the file
    size_t tailBytes    = 800000;  // newest part kept when the file is full
    size_t maxLineBytes = 4000;    // longer lines are cut
};

class StdRunLogFile
{
public:
    explicit StdRunLogFile(const StdRunLogFileLimits& limits = {});
    ~StdRunLogFile();
    StdRunLogFile(const StdRunLogFile&) = delete;
    StdRunLogFile& operator=(const StdRunLogFile&) = delete;

    // Starts an empty file at path, whose directory must exist. The file that was there becomes
    // previousPath and replaces the one there; an empty one, or one above maxBytes that this class
    // did not write, is deleted instead. A failed rotation does not stop the new file. Returns
    // false when the file cannot be created; writing then does nothing.
    bool Open(const std::filesystem::path& path, const std::filesystem::path& previousPath);

    // Closing a file that is not open does nothing.
    void Close();

    bool IsOpen() const;

    // Appends one line and its newline. Returns false when the file is not open or the write
    // failed. A failed write closes the file, so a full disk costs one attempt, not one per line.
    bool WriteLine(std::string_view line);

    // As WriteLine(). The first line written this way is never dropped: when it falls into the
    // dropped part, it is repeated at the gap.
    bool WritePinnedLine(std::string_view line);

    // The current size of the file; 0 when it is not open.
    size_t GetSize() const;

    // The limits in effect.
    const StdRunLogFileLimits& GetLimits() const;

private:
    // Where the pinned line is, which decides whether the gap repeats it.
    enum class PinPlace
    {
        None,
        Head,
        Body,
        Gap
    };

    bool Append(const std::string& text);
    bool DropMiddle();
    std::string MakeGapText(uint64_t numDropped) const;

    StdRunLogFileLimits m_limits;
    FILE*               m_pFile        = nullptr;
    size_t              m_size         = 0;
    size_t              m_headEnd      = 0; // end of the head's last whole line
    bool                m_bHeadFull    = false;
    uint64_t            m_numBodyLines = 0; // lines written behind the head so far
    std::string         m_pinned;           // with its newline
    size_t              m_pinnedOffset = 0; // valid for PinPlace::Body
    PinPlace            m_pinPlace     = PinPlace::None;
};

// text as one line of at most maxBytes bytes: newlines inside it become " | ", other control
// characters a space, trailing white space goes. A longer text is cut between two UTF-8 characters
// and ends with a note of how much is missing.
std::string stdRunLogFile_ToSingleLine(std::string_view text, size_t maxBytes);

#endif // STD_STDRUNLOGFILE_H
