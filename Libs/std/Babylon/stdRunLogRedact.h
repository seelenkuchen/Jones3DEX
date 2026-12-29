// Added: takes what identifies the player out of the run log's text: the home folder and the user
// name inside paths. A log is meant to be sent to somebody else. No I/O: the caller names the paths.
//
// Matching treats '/' and '\' and runs of them as the same separator and ignores ASCII case, on
// every host: one message can mix both styles, and wine shows a Linux home as Z:\home\<name>.
#ifndef STD_STDRUNLOGREDACT_H
#define STD_STDRUNLOGREDACT_H

#include <string>
#include <string_view>
#include <vector>

class StdRunLogRedact
{
public:
    // Replaces path and everything written as below it by placeholder: "<home>/x". The longest
    // matching path wins. A path that names no folder ("", ".", "/", "C:\") is ignored.
    void AddPath(std::string_view path, std::string_view placeholder);

    // Replaces name by "<user>" where it is a whole folder or file name inside a path, such as
    // /run/media/<name>/disk. An empty name is ignored.
    void AddUserName(std::string_view name);

    // text with the paths and names above replaced. The folder name behind /home, \Users or
    // \Documents and Settings is always replaced by "<user>", so a path of another account, a short
    // 8.3 name or a home reached another way does not slip through.
    std::string Apply(std::string_view text) const;

private:
    struct PathRule
    {
        std::string path;
        std::string placeholder;
    };

    std::vector<PathRule>    m_paths; // longest first
    std::vector<std::string> m_userNames;
};

#endif // STD_STDRUNLOGREDACT_H
