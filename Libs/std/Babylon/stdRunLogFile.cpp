// Added: the bounded text file behind the run log. The header describes how the size limit holds.
#include "stdRunLogFile.h"

#include <algorithm>
#include <format>
#include <system_error>
#include <utility>

#ifdef _WIN32
#include <io.h>
#include <share.h>
#else
#include <unistd.h>
#endif

namespace
{

    // Room for the gap's own lines, without the pinned line between them.
    constexpr size_t kGapLineBytes = 256;

    // The smallest file the reductions in FitLimits still work for.
    constexpr size_t kMinFileBytes = 8192;

    // Room for the note at the end of a cut line.
    constexpr size_t kCutNoteBytes = 48;

    StdRunLogFileLimits FitLimits(StdRunLogFileLimits limits)
    {
        limits.maxBytes     = std::max(limits.maxBytes, kMinFileBytes);
        limits.headBytes    = std::min(limits.headBytes, limits.maxBytes / 4);
        limits.maxLineBytes = std::clamp<size_t>(limits.maxLineBytes, 64, limits.maxBytes / 16);

        // The tail fits twice behind the head and the gap, in a file that is up to one line short of
        // full, so the copy in DropMiddle() never overlaps its source.
        const size_t bodyBytes = limits.maxBytes - limits.headBytes - kGapLineBytes - 2 * limits.maxLineBytes;
        limits.tailBytes = std::min(limits.tailBytes, bodyBytes / 2);
        return limits;
    }

    // Creates or empties the file for reading and writing. Others may read it while it is open. On
    // Windows a second writer is refused, so two running games never mix their lines; elsewhere the
    // second game renames the first one's file, which stays the first one's.
    FILE* CreateLogFile(const std::filesystem::path& path)
    {
#ifdef _WIN32
        return _wfsopen(path.c_str(), L"w+b", _SH_DENYWR);
#else
        return fopen(path.c_str(), "w+b");
#endif
    }

    bool SeekFile(FILE* pFile, size_t offset)
    {
        return fseek(pFile, static_cast<long>(offset), SEEK_SET) == 0;
    }

    // Goes through the open file, not its path: another game may have renamed the file since.
    bool TruncateFile(FILE* pFile, size_t size)
    {
#ifdef _WIN32
        return _chsize_s(_fileno(pFile), static_cast<long long>(size)) == 0;
#else
        return ftruncate(fileno(pFile), static_cast<off_t>(size)) == 0;
#endif
    }

    void RotateFile(const std::filesystem::path& path, const std::filesystem::path& previousPath,
        size_t maxBytes)
    {
        std::error_code error;
        const std::uintmax_t size = std::filesystem::file_size(path, error);
        if ( error )
        {
            return; // nothing there
        }

        if ( size == 0 || size > maxBytes )
        {
            std::filesystem::remove(path, error);
            return;
        }

        // Replaces the older one. When it fails, that one stays: another running game may hold path.
        std::filesystem::rename(path, previousPath, error);
    }

}

StdRunLogFile::StdRunLogFile(const StdRunLogFileLimits& limits)
    : m_limits(FitLimits(limits))
{}

StdRunLogFile::~StdRunLogFile()
{
    Close();
}

bool StdRunLogFile::Open(const std::filesystem::path& path, const std::filesystem::path& previousPath)
{
    Close();
    RotateFile(path, previousPath, m_limits.maxBytes);
    m_pFile = CreateLogFile(path);
    if ( !m_pFile )
    {
        return false;
    }

    // Unbuffered: every fwrite below goes straight to the operating system.
    setvbuf(m_pFile, nullptr, _IONBF, 0);
    return true;
}

void StdRunLogFile::Close()
{
    if ( m_pFile )
    {
        fclose(m_pFile);
    }

    m_pFile        = nullptr;
    m_size         = 0;
    m_headEnd      = 0;
    m_bHeadFull    = false;
    m_numBodyLines = 0;
    m_pinnedOffset = 0;
    m_pinPlace     = PinPlace::None;
    m_pinned.clear();
}

bool StdRunLogFile::IsOpen() const
{
    return m_pFile != nullptr;
}

size_t StdRunLogFile::GetSize() const
{
    return m_size;
}

const StdRunLogFileLimits& StdRunLogFile::GetLimits() const
{
    return m_limits;
}

bool StdRunLogFile::WriteLine(std::string_view line)
{
    if ( !m_pFile )
    {
        return false;
    }

    return Append(stdRunLogFile_ToSingleLine(line, m_limits.maxLineBytes - 1) + '\n');
}

bool StdRunLogFile::WritePinnedLine(std::string_view line)
{
    if ( !m_pFile || m_pinPlace != PinPlace::None )
    {
        return WriteLine(line);
    }

    std::string text = stdRunLogFile_ToSingleLine(line, m_limits.maxLineBytes - 1) + '\n';
    if ( !Append(text) )
    {
        return false;
    }

    m_pinnedOffset = m_size - text.size();
    m_pinPlace     = m_bHeadFull ? PinPlace::Body : PinPlace::Head;
    m_pinned       = std::move(text);
    return true;
}

bool StdRunLogFile::Append(const std::string& text)
{
    if ( m_size + text.size() > m_limits.maxBytes && !DropMiddle() )
    {
        Close();
        return false;
    }

    if ( fwrite(text.data(), 1, text.size(), m_pFile) != text.size() )
    {
        Close();
        return false;
    }

    m_size += text.size();
    if ( !m_bHeadFull && m_size <= m_limits.headBytes )
    {
        m_headEnd = m_size;
    }
    else
    {
        m_bHeadFull = true;
        ++m_numBodyLines;
    }

    return true;
}

std::string StdRunLogFile::MakeGapText(uint64_t numDropped) const
{
    const std::string note = std::format("---- {} lines dropped here to keep this file under {} bytes",
        numDropped, m_limits.maxBytes);
    if ( m_pinPlace != PinPlace::Gap )
    {
        return note + " ----\n";
    }

    return note + "; one of them was: ----\n" + m_pinned + "---- the newest lines follow ----\n";
}

bool StdRunLogFile::DropMiddle()
{
    // Read the newest bytes and keep them from the first line that starts in them.
    std::string tail(m_limits.tailBytes, '\0');
    const size_t readFrom = m_size - tail.size();
    if ( !SeekFile(m_pFile, readFrom) || fread(tail.data(), 1, tail.size(), m_pFile) != tail.size() )
    {
        return false;
    }

    const size_t lineEnd  = tail.find('\n');
    const size_t cutBytes = lineEnd == std::string::npos ? tail.size() : lineEnd + 1;
    const size_t tailFrom = readFrom + cutBytes;
    tail.erase(0, cutBytes);

    if ( m_pinPlace == PinPlace::Body && m_pinnedOffset < tailFrom )
    {
        m_pinPlace = PinPlace::Gap;
    }

    const uint64_t numKept = static_cast<uint64_t>(std::count(tail.begin(), tail.end(), '\n'));
    const std::string gap  = MakeGapText(m_numBodyLines - numKept);
    if ( m_pinPlace == PinPlace::Body )
    {
        m_pinnedOffset = m_headEnd + gap.size() + (m_pinnedOffset - tailFrom);
    }

    const std::string text = gap + tail;
    const size_t newSize   = m_headEnd + text.size();
    if ( !SeekFile(m_pFile, m_headEnd)
      || fwrite(text.data(), 1, text.size(), m_pFile) != text.size()
      || !TruncateFile(m_pFile, newSize)
      || !SeekFile(m_pFile, newSize) )
    {
        return false;
    }

    m_size = newSize;
    return true;
}

std::string stdRunLogFile_ToSingleLine(std::string_view text, size_t maxBytes)
{
    while ( !text.empty() && static_cast<unsigned char>(text.back()) <= ' ' )
    {
        text.remove_suffix(1);
    }

    // Stops one character past the limit, so a huge message is not converted as a whole.
    std::string line;
    size_t numRead = 0;
    while ( numRead < text.size() && line.size() <= maxBytes )
    {
        const char chr = text[numRead++];
        if ( chr == '\n' )
        {
            line += " | ";
        }
        else if ( chr != '\r' )
        {
            const unsigned char code = static_cast<unsigned char>(chr);
            line += code < 0x20 || code == 0x7F ? ' ' : chr;
        }
    }

    if ( line.size() <= maxBytes )
    {
        return line;
    }

    size_t keepBytes = maxBytes > kCutNoteBytes ? maxBytes - kCutNoteBytes : 0;
    while ( keepBytes > 0 && (static_cast<unsigned char>(line[keepBytes]) & 0xC0) == 0x80 )
    {
        --keepBytes; // inside a UTF-8 character
    }

    line.resize(keepBytes);
    line += std::format(" ... [cut, {} bytes in all]", text.size());
    return line;
}
