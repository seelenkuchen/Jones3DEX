# SPDX-License-Identifier: MPL-2.0
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

# SDL3 for Babylon (ADR-0017): fetched through FetchContent, pinned to an exact
# release tag, never a branch, and patched with cmake/sdl-patches/. An installed
# SDL3 lacks the patches, so it is used only when a developer asks for it with
# FETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS. SDL3 builds C code, so the project
# enables the C language.
#
# core.autocrlf is off for the clone: the patches have LF line ends, and SDL
# would be checked out with CRLF where git converts by default (Windows).
include(FetchContent)
find_package(Git REQUIRED)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.4.18
    GIT_SHALLOW    TRUE
    GIT_CONFIG     core.autocrlf=false
    PATCH_COMMAND  "${CMAKE_COMMAND}" "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}"
        "-DSDL_SOURCE_DIR=<SOURCE_DIR>"
        -P "${CMAKE_CURRENT_LIST_DIR}/BabylonApplySdlPatches.cmake")
FetchContent_MakeAvailable(SDL3)

# An installed SDL3 or a source directory of the developer's own
# (FETCHCONTENT_SOURCE_DIR_SDL3) doesn't go through the patch step.
if (NOT sdl3_SOURCE_DIR OR FETCHCONTENT_SOURCE_DIR_SDL3)
    message(WARNING "SDL3 is not Babylon's own fetch, so it may lack the fixes in "
        "Babylon/cmake/sdl-patches. Don't make release packages from this build.")
endif()

# Packaging installs SDL3's license from the fetched source (M8.5). The
# source variable lives in this directory's scope, so publish it globally for
# the install rules in the game directory, which is a sibling.
set_property(GLOBAL PROPERTY BABYLON_SDL3_SOURCE_DIR "${sdl3_SOURCE_DIR}")

# The one name Babylon links against: a static FetchContent build provides the
# namespaced alias SDL3::SDL3-static, an installed SDL3 at least SDL3::SDL3.
# Modules list ${BABYLON_SDL3_TARGET} in LIBS and allowed-deps.txt gives it
# exactly as the graphviz output resolves it.
if (TARGET SDL3::SDL3-static)
    set(BABYLON_SDL3_TARGET SDL3::SDL3-static)
elseif (TARGET SDL3::SDL3)
    set(BABYLON_SDL3_TARGET SDL3::SDL3)
else()
    message(FATAL_ERROR "SDL3 was made available but names no link target (expected SDL3::SDL3-static or SDL3::SDL3)")
endif()
