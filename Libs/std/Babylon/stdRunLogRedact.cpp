// Added: the run log's removal of the home folder and the user name.
#include "stdRunLogRedact.h"

#include <algorithm>

namespace
{

    constexpr std::string_view kUserPlaceholder = "<user>";

    // The folders whose entries are named after the accounts of the system. Account names on Linux
    // have no spaces, so there a space ends the name.
    struct AccountFolder
    {
        std::string_view name;
        bool             bNamesHaveSpaces;
    };

    constexpr AccountFolder kAccountFolders[] = {
        { "home", false },
        { "Users", true },
        { "Documents and Settings", true },
    };

    bool IsSeparator(char chr)
    {
        return chr == '/' || chr == '\\';
    }

    char ToLower(char chr)
    {
        return chr >= 'A' && chr <= 'Z' ? static_cast<char>(chr - 'A' + 'a') : chr;
    }

    bool IsAlnum(char chr)
    {
        const char lower = ToLower(chr);
        return (lower >= 'a' && lower <= 'z') || (chr >= '0' && chr <= '9')
            || static_cast<unsigned char>(chr) >= 0x80; // part of a UTF-8 character
    }

    // True when the folder name that ends at pos really ends there, and is not the start of a longer
    // one. A full stop counts as part of the name only when the name goes on behind it.
    bool IsNameEnd(std::string_view text, size_t pos)
    {
        if ( pos >= text.size() )
        {
            return true;
        }

        const char chr = text[pos];
        if ( chr == '.' )
        {
            return pos + 1 >= text.size() || !IsAlnum(text[pos + 1]);
        }

        return !IsAlnum(chr) && chr != '_' && chr != '-' && chr != '~' && chr != '$';
    }

    size_t SkipSeparators(std::string_view text, size_t pos)
    {
        while ( pos < text.size() && IsSeparator(text[pos]) )
        {
            ++pos;
        }

        return pos;
    }

    // The position behind pattern when text has it at pos, or npos. A separator in the pattern
    // matches a run of either kind.
    size_t MatchPath(std::string_view text, size_t pos, std::string_view pattern)
    {
        size_t curPattern = 0;
        while ( curPattern < pattern.size() )
        {
            if ( IsSeparator(pattern[curPattern]) )
            {
                const size_t next = SkipSeparators(text, pos);
                if ( next == pos )
                {
                    return std::string_view::npos;
                }

                pos        = next;
                curPattern = SkipSeparators(pattern, curPattern);
                continue;
            }

            if ( pos >= text.size() || ToLower(text[pos]) != ToLower(pattern[curPattern]) )
            {
                return std::string_view::npos;
            }

            ++pos;
            ++curPattern;
        }

        return pos;
    }

    // The end of the account folder name that starts at pos.
    size_t FindAccountNameEnd(std::string_view text, size_t pos, bool bNamesHaveSpaces)
    {
        // None of these can be in a Windows file name, and all of them end a path in a message.
        constexpr std::string_view kEnds = "/\\:*?\"<>|\r\n\t";
        size_t end = pos;
        while ( end < text.size() && kEnds.find(text[end]) == std::string_view::npos )
        {
            const char chr = text[end];
            const bool bClosingQuote = chr == '\'' && (end + 1 >= text.size() || !IsAlnum(text[end + 1]));
            if ( bClosingQuote || (!bNamesHaveSpaces && (chr == ' ' || chr == ',' || chr == ')')) )
            {
                break;
            }

            ++end;
        }

        return end;
    }

}

void StdRunLogRedact::AddPath(std::string_view path, std::string_view placeholder)
{
    while ( !path.empty() && IsSeparator(path.back()) )
    {
        path.remove_suffix(1);
    }

    // Only a path with a named folder says something: not "", ".", "../.." or a drive.
    if ( path.find_first_of("/\\") == std::string_view::npos || path.back() == '.' )
    {
        return;
    }

    const auto itPos = std::find_if(m_paths.begin(), m_paths.end(),
        [path](const PathRule& rule) { return rule.path.size() < path.size(); });
    m_paths.insert(itPos, { std::string(path), std::string(placeholder) });
}

void StdRunLogRedact::AddUserName(std::string_view name)
{
    if ( !name.empty() )
    {
        m_userNames.emplace_back(name);
    }
}

std::string StdRunLogRedact::Apply(std::string_view text) const
{
    std::string result;
    result.reserve(text.size());

    size_t pos = 0;
    while ( pos < text.size() )
    {
        const auto itPath = std::find_if(m_paths.begin(), m_paths.end(), [text, pos](const PathRule& rule) {
            const size_t end = MatchPath(text, pos, rule.path);
            return end != std::string_view::npos && IsNameEnd(text, end);
        });
        if ( itPath != m_paths.end() )
        {
            result += itPath->placeholder;
            pos     = MatchPath(text, pos, itPath->path);
            continue;
        }

        if ( !IsSeparator(text[pos]) )
        {
            result += text[pos++];
            continue;
        }

        // A folder name starts behind these separators.
        const size_t nameStart = SkipSeparators(text, pos);
        result.append(text.substr(pos, nameStart - pos));
        pos = nameStart;

        const auto itName = std::find_if(m_userNames.begin(), m_userNames.end(),
            [text, pos](const std::string& name) {
                const size_t end = MatchPath(text, pos, name);
                return end != std::string_view::npos && IsNameEnd(text, end);
            });
        if ( itName != m_userNames.end() )
        {
            result += kUserPlaceholder;
            pos    += itName->size();
            continue;
        }

        for ( const AccountFolder& folder : kAccountFolders )
        {
            const size_t folderEnd = MatchPath(text, pos, folder.name);
            if ( folderEnd == std::string_view::npos || folderEnd >= text.size() || !IsSeparator(text[folderEnd]) )
            {
                continue;
            }

            const size_t accountStart = SkipSeparators(text, folderEnd);
            const size_t accountEnd   = FindAccountNameEnd(text, accountStart, folder.bNamesHaveSpaces);
            if ( accountEnd > accountStart )
            {
                result.append(text.substr(pos, accountStart - pos));
                result += kUserPlaceholder;
                pos     = accountEnd;
            }

            break;
        }
    }

    return result;
}
