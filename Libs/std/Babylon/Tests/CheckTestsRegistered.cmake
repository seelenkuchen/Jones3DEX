# Fails when a Unity Fixture test of the .cpp files in TEST_DIR never runs: a TEST or IGNORE_TEST without a
# RUN_TEST_CASE, or a group whose runner nothing calls. CTest runs it as std.BabylonTestsRegistered:
#   cmake -DTEST_DIR=<directory> -P CheckTestsRegistered.cmake

# Script mode sets no policies; without CMP0057 an older CMake refuses if(... IN_LIST ...).
cmake_minimum_required(VERSION 3.15)

file(GLOB test_files "${TEST_DIR}/*.cpp")

set(source "")
foreach (test_file IN LISTS test_files)
    file(READ "${test_file}" content)
    string(APPEND source "\n${content}")
endforeach()

# Only calls at the start of a line count, so a commented-out one is missing. No match holds a semicolon,
# so the matches are a proper list.
set(blank "[ \t\r\n]*")
set(pair "\\(${blank}([A-Za-z0-9_]+)${blank},${blank}([A-Za-z0-9_]+)${blank}\\)")
string(REGEX MATCHALL "\n[ \t]*(IGNORE_)?TEST${pair}" definitions "${source}")
string(REGEX MATCHALL "\n[ \t]*RUN_TEST_CASE${pair}" registrations "${source}")
string(REGEX MATCHALL "\n[ \t]*(RUN_TEST_GROUP\\([A-Za-z0-9_]+\\)|TEST_[A-Za-z0-9_]+_GROUP_RUNNER\\(\\))" group_calls "${source}")

list(TRANSFORM registrations REPLACE "^.*RUN_TEST_CASE${pair}$" "\\1.\\2")
list(TRANSFORM group_calls REPLACE "^.*RUN_TEST_GROUP\\(([A-Za-z0-9_]+)\\)$" "\\1")
list(TRANSFORM group_calls REPLACE "^.*TEST_([A-Za-z0-9_]+)_GROUP_RUNNER\\(\\)$" "\\1")

set(num_tests 0)
set(missing "")
foreach (definition IN LISTS definitions)
    string(REGEX REPLACE "^.*TEST${pair}$" "\\1" group "${definition}")
    string(REGEX REPLACE "^.*TEST${pair}$" "\\2" name "${definition}")
    math(EXPR num_tests "${num_tests} + 1")
    if (NOT "${group}.${name}" IN_LIST registrations)
        string(APPEND missing "  TEST(${group}, ${name}) has no RUN_TEST_CASE\n")
    elseif (NOT "${group}" IN_LIST group_calls)
        string(APPEND missing "  TEST(${group}, ${name}): nothing runs the group ${group}\n")
    endif()
endforeach()

if (num_tests EQUAL 0)
    message(FATAL_ERROR "no tests found in '${TEST_DIR}'")
endif()
if (missing)
    message(FATAL_ERROR "tests that never run:\n${missing}")
endif()
message(STATUS "all ${num_tests} tests are registered")
