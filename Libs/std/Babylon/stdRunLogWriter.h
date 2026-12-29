// Added: one run log. It joins the parts: time stamps, the removal of private paths
// (stdRunLogRedact.h), repeat counting (stdRunLogRepeats.h) and the bounded file (stdRunLogFile.h).
// The program's one log and what feeds it are in stdRunLogBabylon.cpp.
#ifndef STD_STDRUNLOGWRITER_H
#define STD_STDRUNLOGWRITER_H

#include <cstddef>
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <std/General/stdRunLog.h>

#include "stdRunLogFile.h"
#include "stdRunLogRedact.h"
#include "stdRunLogRepeats.h"

// Every function may be called from any thread. Nothing throws and no failure is reported beyond
// the return value of Open().
class StdRunLogWriter
{
public:
    // The names of the two files in the log's directory.
    static constexpr const char* kFileName         = "JonesLog.txt";
    static constexpr const char* kPreviousFileName = "JonesLog-previous.txt";

    // The last line of a run that ended as it should.
    static constexpr const char* kNormalEnd = "The game closed without a crash.";

    // The messages kept while the file is not open yet. Later ones are counted.
    static constexpr size_t kMaxEarlyMessages = 512;

    // getSeconds returns the seconds since the log's start for the time stamps; the default measures
    // the real time since construction. It never reaches the simulation.
    explicit StdRunLogWriter(const StdRunLogFileLimits& limits = {},
        std::function<double()> getSeconds = {});
    ~StdRunLogWriter();
    StdRunLogWriter(const StdRunLogWriter&) = delete;
    StdRunLogWriter& operator=(const StdRunLogWriter&) = delete;

    // As StdRunLogRedact. They also apply to the messages kept before Open().
    void AddPrivatePath(std::string_view path, std::string_view placeholder);
    void AddUserName(std::string_view name);

    // Adds one message. With bGraphicsProblem set, the first such message is marked with "FIRST
    // GRAPHICS ERROR" and stays in the file when its surroundings are dropped.
    void Write(StdRunLogLevel level, std::string_view text, bool bGraphicsProblem = false);

    // Creates directory when missing, moves the last run's file aside, starts a new one and writes
    // the messages kept so far. Works once: true when the file is open, also when it already was.
    // After a failure or Close() the log stays off.
    bool Open(const std::filesystem::path& directory);

    // Writes the counts still held and lastLine, which tells a normal end from a crash. Does nothing
    // once the log is closed.
    void Close(std::string_view lastLine = kNormalEnd);

    // The absolute path of the file, "" when none was opened. The pointer stays valid as long as the
    // writer; the text does not change once Open() has returned.
    const char* GetPath() const;

private:
    enum class State
    {
        Early,
        Open,
        Off
    };

    struct Message
    {
        double         seconds = 0.0;
        StdRunLogLevel level   = STDRUNLOG_STATUS;
        std::string    text;
        bool           bGraphicsProblem = false;
    };

    // Both need m_mutex.
    void WriteMessage(const Message& message);
    void WriteCounts(double seconds, const std::vector<StdRunLogRepeats::Count>& counts);

    mutable std::mutex      m_mutex;
    std::function<double()> m_getSeconds;
    StdRunLogFile           m_file;
    StdRunLogRedact         m_redact;
    StdRunLogRepeats        m_repeats;
    std::vector<Message>    m_earlyMessages;
    size_t                  m_numEarlyDropped = 0;
    std::string             m_path;
    State                   m_state = State::Early;
    bool                    m_bGraphicsProblemSeen = false;
};

#endif // STD_STDRUNLOGWRITER_H
