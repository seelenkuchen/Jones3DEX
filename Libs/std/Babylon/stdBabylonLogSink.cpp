// The Babylon log's adapter sink. Babylon reports platform, renderer and gamepad problems only
// through babylon::log; without a sink the game drops them, so this forwards the levels the game
// log has a home for. The composition root attaches it before the platform exists, and the
// platform opens gamepads and logs them right there, before the game log's host services are
// installed by stdStartup. Those records are buffered (up to 128) and written by
// stdBabylon_FlushLogSink() as soon as the game log exists; the first record that arrives after
// std_g_pHS is set flushes them too.
#include <babylon/log/Log.h>
#include <babylon/log/Sink.h>

#include <climits>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <std/General/std.h>

#include "stdBabylon.h"

namespace
{

    constexpr size_t kMaxBufferedRecords = 128;

    // Added: set while this thread hands a record to the game log, for stdBabylon_IsForwardingLog.
    thread_local bool stdBabylon_bForwardingLog = false;

    class StdBabylonLogSink final : public babylon::log::Sink
    {
    public:
        void write(const babylon::log::Record& record) override
        {
            if ( !std_g_pHS )
            {
                Buffer(record.level, record.message);
                return;
            }

            FlushPending();
            Forward(record.level, record.message);
        }

        // Writes the records held while the game log did not exist yet, in arrival order, followed
        // by one line when the buffer overflowed. A no-op before the host services exist.
        void FlushPending()
        {
            if ( !std_g_pHS )
            {
                return;
            }

            for ( const BufferedRecord& record : m_pending )
            {
                Forward(record.level, record.message);
            }
            m_pending.clear();

            if ( m_numDropped > 0 )
            {
                const std::string message = std::to_string(m_numDropped)
                    + " early engine messages were dropped";
                Forward(babylon::log::Level::Warning, message);
                m_numDropped = 0;
            }
        }

        void Reset()
        {
            m_pending.clear();
            m_numDropped = 0;
        }

    private:
        struct BufferedRecord
        {
            babylon::log::Level level;
            std::string         message;
        };

        void Buffer(babylon::log::Level level, std::string_view message)
        {
            if ( m_pending.size() >= kMaxBufferedRecords )
            {
                ++m_numDropped;
                return;
            }

            m_pending.push_back({ level, std::string(message) });
        }

        static void Forward(babylon::log::Level level, std::string_view message)
        {
            const int messageSize = message.size() > static_cast<size_t>(INT_MAX)
                ? INT_MAX
                : static_cast<int>(message.size());
            // The message is a string_view without a terminator, so %.*s carries it as is. The game
            // log writers do not end the line themselves; the newline is added unless one is there.
            const bool bEndsWithNewline = messageSize > 0 && message[messageSize - 1] == '\n';

            stdBabylon_bForwardingLog = true;
            switch ( level )
            {
                case babylon::log::Level::Error:
                    if ( bEndsWithNewline )
                    {
                        STDLOG_ERROR("%.*s", messageSize, message.data());
                    }
                    else
                    {
                        STDLOG_ERROR("%.*s\n", messageSize, message.data());
                    }
                    break;
                case babylon::log::Level::Warning:
                    if ( bEndsWithNewline )
                    {
                        STDLOG_WARNING("%.*s", messageSize, message.data());
                    }
                    else
                    {
                        STDLOG_WARNING("%.*s\n", messageSize, message.data());
                    }
                    break;
                case babylon::log::Level::Info:
                    if ( bEndsWithNewline )
                    {
                        STDLOG_STATUS("%.*s", messageSize, message.data());
                    }
                    else
                    {
                        STDLOG_STATUS("%.*s\n", messageSize, message.data());
                    }
                    break;
                default:
                    // Trace and Debug are below the game log's interests.
                    break;
            }

            stdBabylon_bForwardingLog = false;
        }

        std::vector<BufferedRecord> m_pending;
        size_t                      m_numDropped = 0;
    };

    StdBabylonLogSink stdBabylon_logSink;

}

void stdBabylon_AttachLogSink(void)
{
    babylon::log::attachSink(stdBabylon_logSink);
}

void stdBabylon_DetachLogSink(void)
{
    babylon::log::detachSink(stdBabylon_logSink);
    stdBabylon_logSink.Reset();
}

extern "C" void stdBabylon_FlushLogSink(void)
{
    stdBabylon_logSink.FlushPending();
}

extern "C" bool stdBabylon_IsForwardingLog(void)
{
    return stdBabylon_bForwardingLog;
}
