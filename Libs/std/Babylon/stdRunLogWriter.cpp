// Added: one run log, from message to file.
#include "stdRunLogWriter.h"

#include <chrono>
#include <format>
#include <system_error>
#include <utility>

namespace
{

    // A repeated message is named in short behind its count; the full text is further up.
    constexpr size_t kCountedMessageBytes = 200;

    const char* LevelName(StdRunLogLevel level)
    {
        switch ( level )
        {
            case STDRUNLOG_DEBUG: return "debug";
            case STDRUNLOG_STATUS: return "info";
            case STDRUNLOG_WARNING: return "warning";
            default: return "error";
        }
    }

    std::string Stamp(double seconds, std::string_view text)
    {
        return std::format("[{:9.3f}] {}", seconds, text);
    }

    std::function<double()> MakeRealClock()
    {
        const auto start = std::chrono::steady_clock::now();
        return [start] {
            return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        };
    }

    std::string ToUtf8(const std::filesystem::path& path)
    {
        const std::u8string text = path.u8string();
        return std::string(text.begin(), text.end());
    }

}

StdRunLogWriter::StdRunLogWriter(const StdRunLogFileLimits& limits, std::function<double()> getSeconds)
    : m_getSeconds(getSeconds ? std::move(getSeconds) : MakeRealClock())
    , m_file(limits)
{}

StdRunLogWriter::~StdRunLogWriter()
{
    Close();
}

void StdRunLogWriter::AddPrivatePath(std::string_view path, std::string_view placeholder)
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_redact.AddPath(path, placeholder);
}

void StdRunLogWriter::AddUserName(std::string_view name)
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    m_redact.AddUserName(name);
}

void StdRunLogWriter::Write(StdRunLogLevel level, std::string_view text, bool bGraphicsProblem)
{
    try
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        if ( m_state == State::Off )
        {
            return;
        }

        if ( m_state == State::Early && m_earlyMessages.size() >= kMaxEarlyMessages )
        {
            ++m_numEarlyDropped;
            return;
        }

        // Cut before anything else, so a huge message costs no more than a long one.
        Message message{ m_getSeconds(), level,
            stdRunLogFile_ToSingleLine(text, m_file.GetLimits().maxLineBytes), bGraphicsProblem };
        if ( message.text.empty() )
        {
            return;
        }

        if ( m_state == State::Early )
        {
            m_earlyMessages.push_back(std::move(message));
            return;
        }

        WriteMessage(message);
    }
    catch ( ... )
    {
        // Out of memory: the game goes on without this message.
    }
}

void StdRunLogWriter::WriteMessage(const Message& message)
{
    const std::string text = std::format("{}: {}", LevelName(message.level), m_redact.Apply(message.text));

    std::vector<StdRunLogRepeats::Count> counts;
    const bool bWrite = m_repeats.Accept(text, message.seconds, counts);
    WriteCounts(message.seconds, counts);
    if ( !bWrite )
    {
        return;
    }

    if ( message.bGraphicsProblem && !m_bGraphicsProblemSeen )
    {
        m_bGraphicsProblemSeen = true;
        m_file.WritePinnedLine(Stamp(message.seconds, "FIRST GRAPHICS ERROR: " + text));
        return;
    }

    m_file.WriteLine(Stamp(message.seconds, text));
}

void StdRunLogWriter::WriteCounts(double seconds, const std::vector<StdRunLogRepeats::Count>& counts)
{
    for ( const StdRunLogRepeats::Count& count : counts )
    {
        m_file.WriteLine(Stamp(seconds, std::format("(repeated {} more times) {}", count.numRepeats,
            stdRunLogFile_ToSingleLine(count.message, kCountedMessageBytes))));
    }
}

bool StdRunLogWriter::Open(const std::filesystem::path& directory)
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    if ( m_state != State::Early )
    {
        return m_state == State::Open;
    }

    // Off until the file is open, so a failure on the way leaves the log off.
    m_state = State::Off;
    try
    {
        std::error_code error;
        std::filesystem::path fullDirectory = std::filesystem::absolute(directory.empty() ? "." : directory, error);
        if ( error )
        {
            fullDirectory = directory;
        }

        fullDirectory = fullDirectory.lexically_normal();
        std::filesystem::create_directories(fullDirectory, error); // a failure shows in the open below

        const std::vector<Message> earlyMessages = std::exchange(m_earlyMessages, {});
        const std::filesystem::path path = fullDirectory / kFileName;
        if ( !m_file.Open(path, fullDirectory / kPreviousFileName) )
        {
            return false;
        }

        m_path  = ToUtf8(path);
        m_state = State::Open;
        for ( const Message& message : earlyMessages )
        {
            WriteMessage(message);
        }

        if ( m_numEarlyDropped > 0 )
        {
            m_file.WriteLine(Stamp(m_getSeconds(),
                std::format("warning: {} messages from before the log was open were dropped", m_numEarlyDropped)));
        }
    }
    catch ( ... )
    {
        // Out of memory or a path the C++ library refuses.
    }

    return m_state == State::Open;
}

void StdRunLogWriter::Close(std::string_view lastLine)
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    if ( m_state == State::Open )
    {
        try
        {
            const double seconds = m_getSeconds();
            std::vector<StdRunLogRepeats::Count> counts;
            m_repeats.TakeCounts(counts);
            WriteCounts(seconds, counts);
            m_file.WriteLine(Stamp(seconds, "info: " + std::string(lastLine)));
        }
        catch ( ... )
        {
            // Out of memory: the file still gets closed.
        }

        m_file.Close();
    }

    m_state = State::Off;
    m_earlyMessages.clear();
}

const char* StdRunLogWriter::GetPath() const
{
    const std::lock_guard<std::mutex> lock(m_mutex);
    return m_path.c_str();
}
