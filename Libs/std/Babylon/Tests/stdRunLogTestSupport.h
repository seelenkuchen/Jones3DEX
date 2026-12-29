// Helpers of the run log's suites: a fresh directory per test and whole files as text.
#ifndef STD_STDRUNLOGTESTSUPPORT_H
#define STD_STDRUNLOGTESTSUPPORT_H

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// Makes the suites' directory empty and returns it; RemoveDirectory deletes it.
std::filesystem::path stdRunLogTest_MakeDirectory();
void stdRunLogTest_RemoveDirectory();

std::string stdRunLogTest_ReadFile(const std::filesystem::path& path);
void stdRunLogTest_WriteFile(const std::filesystem::path& path, std::string_view text);

// The lines of a text whose last line ends with a newline.
std::vector<std::string> stdRunLogTest_SplitLines(const std::string& text);

// How often part is in text.
size_t stdRunLogTest_Count(std::string_view text, std::string_view part);

// The sorted names of the files in directory.
std::vector<std::string> stdRunLogTest_ListFiles(const std::filesystem::path& directory);

#endif // STD_STDRUNLOGTESTSUPPORT_H
