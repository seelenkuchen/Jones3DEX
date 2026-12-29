#include "stdRunLogTestSupport.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <system_error>

namespace
{

    // The start time keeps two test runs at the same time apart.
    const std::filesystem::path kDirectory = std::filesystem::temp_directory_path()
        / ("stdRunLogTests-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

}

std::filesystem::path stdRunLogTest_MakeDirectory()
{
    stdRunLogTest_RemoveDirectory();
    std::filesystem::create_directories(kDirectory);
    return kDirectory;
}

void stdRunLogTest_RemoveDirectory()
{
    std::error_code error;
    std::filesystem::remove_all(kDirectory, error);
}

std::string stdRunLogTest_ReadFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

void stdRunLogTest_WriteFile(const std::filesystem::path& path, std::string_view text)
{
    std::ofstream file(path, std::ios::binary);
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
}

std::vector<std::string> stdRunLogTest_SplitLines(const std::string& text)
{
    std::vector<std::string> lines;
    std::istringstream stream(text);
    for ( std::string line; std::getline(stream, line); )
    {
        lines.push_back(line);
    }

    return lines;
}

size_t stdRunLogTest_Count(std::string_view text, std::string_view part)
{
    size_t count = 0;
    for ( size_t pos = text.find(part); pos != std::string_view::npos; pos = text.find(part, pos + part.size()) )
    {
        ++count;
    }

    return count;
}

std::vector<std::string> stdRunLogTest_ListFiles(const std::filesystem::path& directory)
{
    std::vector<std::string> names;
    for ( const auto& entry : std::filesystem::directory_iterator(directory) )
    {
        names.push_back(entry.path().filename().string());
    }

    std::sort(names.begin(), names.end());
    return names;
}
