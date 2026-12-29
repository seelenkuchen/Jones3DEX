// Added: the program's run log and what feeds it. Babylon's log and SDL's own come in directly, not
// by way of the game log: they can arrive on any thread and before the game log exists, and the game
// log's shared text buffers allow neither.
#include "stdRunLogBabylon.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <format>
#include <string_view>

#include <babylon/files/FileSystem.h>
#include <babylon/log/Log.h>
#include <babylon/platform/SdlLogCapture.h>
#include <babylon/platform/SystemInfo.h>

#include <std/General/stdRunLog.h>

#include "stdBabylonLogSink.h"
#include "stdRunLogWriter.h"

namespace
{

    // Never destroyed, like the sink below: a thread of a library may still log while the program
    // exits.
    StdRunLogWriter& Writer()
    {
        static StdRunLogWriter* const pWriter = new StdRunLogWriter;
        return *pWriter;
    }

    // True for a message about a failure of the renderer: any warning of Babylon's render modules,
    // which report every failure as one, and an error of SDL GPU. SDL GPU's warnings are left out: it
    // warns about every backend it tries and does not use. So are the errors of the game's renderer
    // adapter: a failure below it is one of the others already, and it also complains when it is
    // closed twice.
    bool IsGraphicsProblem(StdRunLogLevel level, std::string_view text)
    {
        if ( level >= STDRUNLOG_ERROR && text.starts_with("SDL GPU: ") )
        {
            return true;
        }

        return level >= STDRUNLOG_WARNING && (text.starts_with("render: ") || text.starts_with("postfx: ")
            || text.starts_with("shadow: "));
    }

    void WriteText(StdRunLogLevel level, std::string_view text)
    {
        Writer().Write(level, text, IsGraphicsProblem(level, text));
    }

    // Takes the records of Babylon's log and those of the SDL capture.
    class StdRunLogSink final : public babylon::log::Sink
    {
    public:
        void write(const babylon::log::Record& record) override
        {
            switch ( record.level )
            {
                case babylon::log::Level::Error:
                    WriteText(STDRUNLOG_ERROR, record.message);
                    break;
                case babylon::log::Level::Warning:
                    WriteText(STDRUNLOG_WARNING, record.message);
                    break;
                case babylon::log::Level::Info:
                    WriteText(STDRUNLOG_STATUS, record.message);
                    break;
                default:
                    break; // Trace and Debug
            }
        }
    };

    StdRunLogSink& Sink()
    {
        static StdRunLogSink* const pSink = new StdRunLogSink;
        return *pSink;
    }

    // UTC, so the log does not tell the time zone.
    std::string FormatUtcNow()
    {
        namespace chrono = std::chrono;
        const auto now  = chrono::floor<chrono::minutes>(chrono::system_clock::now());
        const auto days = chrono::floor<chrono::days>(now);
        const chrono::year_month_day date(days);
        const chrono::hh_mm_ss time(now - days);
        return std::format("{:04}-{:02}-{:02} {:02}:{:02} UTC", static_cast<int>(date.year()),
            static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()), time.hours().count(),
            time.minutes().count());
    }

    std::filesystem::path FromUtf8(std::string_view path)
    {
        return std::filesystem::path(std::u8string(path.begin(), path.end()));
    }

}

StdRunLogSession::StdRunLogSession(babylon::files::FileSystem& rFileSystem)
{
    std::string home = rFileSystem.homePath();
    Writer().AddPrivatePath(home, "<home>");
    while ( !home.empty() && home.back() == '/' )
    {
        home.pop_back();
    }

    // The home folder is named after the account, and the name also shows in other paths, such as
    // the mount points of removable disks. "npos + 1" is 0: a home without a separator is the name.
    Writer().AddUserName(home.substr(home.rfind('/') + 1));

    WriteText(STDRUNLOG_STATUS, std::format("{}, started {}", J3D_VERSION_FULL, FormatUtcNow()));
    WriteText(STDRUNLOG_STATUS, "System: " + babylon::platform::describeSystem());

    babylon::log::attachSink(Sink());
    m_pSdlLogCapture = std::make_unique<babylon::platform::SdlLogCapture>(Sink());
}

StdRunLogSession::~StdRunLogSession()
{
    m_pSdlLogCapture.reset();
    babylon::log::detachSink(Sink());
    Writer().Close();
}

void StdRunLogSession::Open(const std::string& userDir)
{
    Writer().AddPrivatePath(userDir, "<user-dir>");
    if ( !Writer().Open(FromUtf8(userDir)) )
    {
        fprintf(stderr, "WARNING: Jones3D: could not write %s, this run has no log file!\n",
            StdRunLogWriter::kFileName);
    }
}

void stdRunLog_Close(const char* pLastLine)
{
    Writer().Close(pLastLine);
}

extern "C" void J3DAPI stdRunLog_Write(StdRunLogLevel level, const char* pText)
{
    // A Babylon record on its way through the game log: the sink above already has it.
    if ( pText && !stdBabylon_IsForwardingLog() )
    {
        WriteText(level, pText);
    }
}

extern "C" const char* stdRunLog_GetPath(void)
{
    return Writer().GetPath();
}
