// Added: the run log's repeat counter.
#include "stdRunLogRepeats.h"

#include <algorithm>

bool StdRunLogRepeats::Accept(std::string_view message, double seconds, std::vector<Count>& rDue)
{
    const auto itEntry = std::find_if(m_entries.begin(), m_entries.end(),
        [message](const Entry& entry) { return entry.message == message; });

    if ( itEntry != m_entries.end() && seconds - itEntry->lastSeconds <= kForgetSeconds )
    {
        if ( itEntry->numRepeats == 0 )
        {
            itEntry->firstRepeatSeconds = seconds;
        }

        ++itEntry->numRepeats;
        itEntry->lastSeconds = seconds;

        const bool bReport = std::any_of(m_entries.begin(), m_entries.end(), [seconds](const Entry& entry) {
            return entry.numRepeats > 0 && seconds - entry.firstRepeatSeconds >= kReportSeconds;
        });
        if ( bReport )
        {
            TakeCounts(rDue);
        }

        return false;
    }

    TakeCounts(rDue);
    if ( itEntry != m_entries.end() )
    {
        itEntry->lastSeconds = seconds;
        return true;
    }

    if ( m_entries.size() >= kNumMessages )
    {
        m_entries.erase(std::min_element(m_entries.begin(), m_entries.end(),
            [](const Entry& left, const Entry& right) { return left.lastSeconds < right.lastSeconds; }));
    }

    m_entries.push_back({ std::string(message), seconds, 0.0, 0 });
    return true;
}

void StdRunLogRepeats::TakeCounts(std::vector<Count>& rDue)
{
    for ( Entry& entry : m_entries )
    {
        if ( entry.numRepeats > 0 )
        {
            rDue.push_back({ entry.message, entry.numRepeats });
            entry.numRepeats = 0;
        }
    }
}
