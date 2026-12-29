// Added: keeps a message that comes again and again from filling the run log. It remembers the last
// few different messages, so both a message repeated every frame and a small group of messages taking
// turns are written once and then only counted. No I/O and no clock: the caller passes the time.
#ifndef STD_STDRUNLOGREPEATS_H
#define STD_STDRUNLOGREPEATS_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class StdRunLogRepeats
{
public:
    // The different messages remembered at once.
    static constexpr size_t kNumMessages = 8;

    // A message not seen for this long is written again when it returns.
    static constexpr double kForgetSeconds = 10.0;

    // Counts are handed out at least this often while a message keeps coming, so a crash loses
    // little.
    static constexpr double kReportSeconds = 30.0;

    // How often a message came again after it was written or last counted.
    struct Count
    {
        std::string message;
        uint64_t    numRepeats = 0;
    };

    // Takes the message that arrives at the given time. Returns true when it has to be written and
    // false when it is only counted. Counts that have to be written before it are appended to
    // rDue: all of them when a message is written, so the log keeps its order, and otherwise when
    // one is kReportSeconds old.
    bool Accept(std::string_view message, double seconds, std::vector<Count>& rDue);

    // Appends every count not handed out yet to rDue. For the end of the log.
    void TakeCounts(std::vector<Count>& rDue);

private:
    struct Entry
    {
        std::string message;
        double      lastSeconds        = 0.0;
        double      firstRepeatSeconds = 0.0; // valid while numRepeats is not 0
        uint64_t    numRepeats         = 0;
    };

    std::vector<Entry> m_entries;
};

#endif // STD_STDRUNLOGREPEATS_H
