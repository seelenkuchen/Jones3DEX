# SPDX-License-Identifier: MPL-2.0
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

# Applies cmake/sdl-patches/*.patch to the fetched SDL source, in name order.
# SDL's patch step in BabylonSdl3.cmake runs this as a script:
#
#   cmake -DGIT_EXECUTABLE=<git> -DSDL_SOURCE_DIR=<dir> -P BabylonApplySdlPatches.cmake
#
# CMake repeats the step on later configures, so a patch that is already in
# the source is left alone. A patch that neither is in the source nor applies
# stops the configure.
foreach (variable IN ITEMS GIT_EXECUTABLE SDL_SOURCE_DIR)
    if (NOT ${variable})
        message(FATAL_ERROR "BabylonApplySdlPatches.cmake needs ${variable}")
    endif()
endforeach()

# git apply inside a repository skips files outside the current directory
# without an error, so the source must be the root of its own clone: a build
# tree usually lies inside another one.
if (NOT EXISTS "${SDL_SOURCE_DIR}/.git")
    message(FATAL_ERROR "SDL patches: ${SDL_SOURCE_DIR} is not a git clone")
endif()

file(GLOB patches "${CMAKE_CURRENT_LIST_DIR}/sdl-patches/*.patch")
list(SORT patches)
if (NOT patches)
    message(FATAL_ERROR "SDL patches: none in ${CMAKE_CURRENT_LIST_DIR}/sdl-patches")
endif()

foreach (patch IN LISTS patches)
    get_filename_component(name "${patch}" NAME)
    execute_process(COMMAND "${GIT_EXECUTABLE}" apply --check --reverse "${patch}"
        WORKING_DIRECTORY "${SDL_SOURCE_DIR}"
        RESULT_VARIABLE missing OUTPUT_QUIET ERROR_QUIET)
    if (missing EQUAL 0)
        message(STATUS "SDL patch already applied: ${name}")
        continue()
    endif()

    execute_process(COMMAND "${GIT_EXECUTABLE}" apply --whitespace=nowarn "${patch}"
        WORKING_DIRECTORY "${SDL_SOURCE_DIR}"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if (NOT result EQUAL 0)
        message(FATAL_ERROR "SDL patch ${name} does not apply (${result}):\n${output}"
            "If ${SDL_SOURCE_DIR} holds an older patch or local changes, delete it and "
            "configure again; after an SDL update the patch has to be redone.")
    endif()
    message(STATUS "SDL patch applied: ${name}")
endforeach()
