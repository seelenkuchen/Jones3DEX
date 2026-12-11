cmake_minimum_required(VERSION 3.15)

cmake_policy(SET CMP0091 NEW)

project(OpenJones3D VERSION 0.8.0)

# The pre-release suffix is kept out of project(VERSION), which stays numeric. It is appended
# to the version text used by --version, the configure summary and the package file names.
set(JONES3D_VERSION_PRERELEASE "experimental-1" CACHE STRING "Pre-release suffix appended to the version (empty for a final release)")
if (JONES3D_VERSION_PRERELEASE)
    set(JONES3D_VERSION_TEXT "${PROJECT_VERSION}-${JONES3D_VERSION_PRERELEASE}")
    set(JONES3D_VERSION_PRERELEASE_SUFFIX "-${JONES3D_VERSION_PRERELEASE}")
else()
    set(JONES3D_VERSION_TEXT "${PROJECT_VERSION}")
    set(JONES3D_VERSION_PRERELEASE_SUFFIX "")
endif()

set(JONES3D_PRODUCT_NAME "Jones3D EX")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 20) # C++20
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable solution folders
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW) # option() honors normal variables (variables of same name set prior to calling the option()).

function(jones3d_print_config_entry label value)
    set(jones3d_dot_fill "........................................")
    string(LENGTH "${label}" label_len)
    math(EXPR pad_len "32 - ${label_len}")
    if (pad_len LESS 1)
        set(pad_len 1)
    endif()
    string(SUBSTRING "${jones3d_dot_fill}" 0 ${pad_len} dot_pad)
    message(STATUS "  ${label} ${dot_pad} ${value}")
endfunction()

function(jones3d_print_config_option label value)
    if(${value})
        set(option_state "ON")
    else()
        set(option_state "OFF")
    endif()
    jones3d_print_config_entry("${label}" "${option_state}")
endfunction()

option(JONES3D_BUILD_PROGRAMS "Build programs" ON)
option(JONES3D_BUILD_TESTS "Build tests" ON)
option(JONES3D_QOL_IMPROVEMENTS "Enable quality-of-life improvements" ON)
option(JONES3D_SPEEDRUN_BUILD "Enable vanilla bugs and glitches used in speedruns" OFF)
option(JONES3D_RUNTIME_GUARDS "Enable runtime safety guards for hardened release behavior" OFF)
# Added: Sanitizer flags for the native Null build (Jones3D-headless); they are GCC/Clang
# options with no MSVC equivalent here, so Windows builds reject the option instead of
# silently ignoring it.
option(JONES3D_SANITIZE "Add address and undefined behavior sanitizer flags to native builds" OFF)

# Added: the Babylon column: the Null column with platform services moved onto the Babylon Engine one by one.
# Altered: the Win32/DirectX game is gone (ADR-0011), so Windows builds the Babylon column only: the
# option defaults ON there, and the Null column stays non-Windows.
if (WIN32)
    option(JONES3D_PLATFORM_BABYLON "Build the Babylon platform column instead of the Null column" ON)
    if (NOT JONES3D_PLATFORM_BABYLON)
        message(FATAL_ERROR "The Null column is non-Windows; Windows builds the Babylon column: configure with -DJONES3D_PLATFORM_BABYLON=ON.")
    endif()
    if (CMAKE_SIZEOF_VOID_P EQUAL 4)
        message(FATAL_ERROR "32-bit Windows is not supported: the Babylon column builds as a 64-bit Windows program (MSVC x64, or cmake/mingw-x86_64.cmake).")
    endif()
else()
    option(JONES3D_PLATFORM_BABYLON "Build the Babylon platform column instead of the Null column" OFF)
endif()

# Altered: tests stay ON on the Null platform; the portable unit suites run natively.
set(JONES3D_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)

if (JONES3D_QOL_IMPROVEMENTS)
    set(J3D_QOL_IMPROVEMENTS ON)
else()
    # Legacy build, enable the speedrun build option to restore all vanilla engine quirks and bugs
    set(JONES3D_SPEEDRUN_BUILD ON)
endif()

if (JONES3D_SPEEDRUN_BUILD)
    set(J3D_SPEEDRUN_BUILD on)
    if (JONES3D_QOL_IMPROVEMENTS)
      set(JONES3D_BUILD_SUFFIX "-sr") # Add '-sr' version suffix when not legacy build
    endif()
endif()

if (JONES3D_RUNTIME_GUARDS)
    set(J3D_RUNTIME_GUARDS ON)
endif()

# Altered: testing is enabled even without JONES3D_BUILD_TESTS: the native CRT shim test
# (j3dcore.Crt in Libs/j3dcore/Tests) needs it enabled from the root.
enable_testing()

# Babylon Engine: built before the game's compile options so it keeps its own flags.
option(JONES3D_BUILD_BABYLON "Build the Babylon Engine" ON)

# Added: the Babylon column replaces the Null column's stdPlatform time functions with Babylon ones,
# so it needs the Babylon Engine.
# Altered: the column also builds on Windows (64-bit only); the plain Null column stays non-Windows only.
if (JONES3D_PLATFORM_BABYLON)
    if (NOT JONES3D_BUILD_BABYLON)
        message(FATAL_ERROR "JONES3D_PLATFORM_BABYLON needs the Babylon Engine: configure with -DJONES3D_BUILD_BABYLON=ON.")
    endif()
    set(J3D_PLATFORM_BABYLON ON)
endif()

# Use the static CRT for optimized configurations and the debug DLL CRT for Debug.
set(CMAKE_MSVC_RUNTIME_LIBRARY
    "$<$<CONFIG:Debug>:MultiThreadedDebugDLL>$<$<CONFIG:Release>:MultiThreaded>$<$<CONFIG:RelWithDebInfo>:MultiThreaded>$<$<CONFIG:MinSizeRel>:MultiThreaded>"
)

if (JONES3D_BUILD_BABYLON)
    set(BABYLON_BUILD_TESTS ${JONES3D_BUILD_TESTS} CACHE BOOL "" FORCE)
    set(BABYLON_SANITIZE ${JONES3D_SANITIZE} CACHE BOOL "" FORCE)
    add_subdirectory(Babylon)
endif()

# Added: The Null platform has no graphics backend yet (the Null/Babylon columns only).
# Altered: the DirectX 6 and 9 selection is gone with the Win32/DirectX game (ADR-0011); nothing sets
# J3D_DIRECTX6, J3D_DIRECTX9 or J3D_COLORKEYSUPPORTED any more, and the code no longer tests them.
set(JONES3D_GAPI_NAME "Null")

# Keep configuration-specific headers in the build tree so differently configured builds can coexist.
set(JONES3D_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${JONES3D_GENERATED_INCLUDE_DIR}/j3dcore")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/Libs/j3dcore/j3d.h.in"
    "${JONES3D_GENERATED_INCLUDE_DIR}/j3dcore/j3d.h"
)
include_directories(BEFORE "${JONES3D_GENERATED_INCLUDE_DIR}")

# The release workflow reads this when it builds without a tag, so a local build names its
# package exactly as --version prints it.
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/VERSION" "${JONES3D_VERSION_TEXT}\n")

if (MSVC)
    # Clion IDE can't read the preprocessor macro below and needs special treatment
    if($ENV{CLION_IDE})
        message(STATUS "Generating in Clion environment")
        add_compile_definitions(__FILE_NAME__=__FILE__)
    else()
        add_compile_definitions("__FILE_NAME__=\"%(Filename)%(Extension)\"")
    endif()

    add_compile_options(
        /utf-8
        /Zc:__STDC__
        /Zc:__cplusplus
        /diagnostics:caret
        /sdl
        #"$<$<CONFIG:DEBUG>:/Gm>" # minimal rebuild TODO: uncomment
        /W4 # warning level 4
        /Zc:preprocessor # This option enables a token-based preprocessor that conforms to C99 and C++11 and later standards.
        "$<$<NOT:$<CXX_COMPILER_ID:Clang>>:/MP>" # TODO: remove when /Gm is uncommented
        #$<$<AND:$<NOT:$<CXX_COMPILER_ID:Clang>>,$<NOT:$<CONFIG:DEBUG>>>:/MP> TODO: uncomment when /Gm is uncommented
        "$<$<CONFIG:DEBUG>:/ZI>"
    )
    add_link_options("/Brepro")
elseif(MINGW)
    # Altered: the MinGW-w64 x86_64 build of the Babylon column (cmake/mingw-x86_64.cmake), used for
    # the Windows unit tests on Linux; the i686 build went with the DirectX game. -mlong-double-64
    # matches MSVC x64's 8-byte long double.
    # -msse2/-mfpmath=sse to match the MSVC SSE2 code generation, -fno-strict-aliasing to
    # keep bit relayout behavior of the original code paths the same.
    # -mlong-double-64 makes long double 8 bytes like on MSVC (i686 GCC defaults to 12) and keeps
    # the 64-bit form that the UCRT scanf/printf conversion specifiers expect.
    add_compile_options(
        "$<$<COMPILE_LANGUAGE:C>:-std=gnu11>" # keep CMAKE_C_EXTENSIONS from forcing -std=c11, tests rely on GNU behavior
        -fms-extensions
        -msse2
        -mfpmath=sse
        -fno-strict-aliasing
        -mlong-double-64
        -Wall
        -Wno-unused
        -Wno-missing-braces
        -Wno-switch
        -Wno-parentheses
    )
    add_link_options(-static-libgcc)
elseif(NOT WIN32 AND (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU"))
    # Added: Native Clang/GCC non-Windows build of the engine libraries (Null platform,
    # Windows engine .c files are intentionally not validated). -fms-extensions like the
    # MinGW branch, -fno-strict-aliasing to keep the original bit relayout of the code paths.
    add_compile_options(
        "$<$<COMPILE_LANGUAGE:C>:-std=gnu11>"
        -fms-extensions
        -fno-strict-aliasing
        -Wno-switch
        -Wno-parentheses
        -Wno-unknown-pragmas
    )
    # Added: glibc's backtrace_symbols in stdPlatformNull needs the engine symbols exported to the
    # dynamic symbol table to name the frames of the headless runner. The option is not Linux-only:
    # on Apple hosts the Clang driver turns -rdynamic into ld64's -export_dynamic (and ignores it on
    # linkers too old for that option), so the same flag line works on both native platforms.
    add_link_options(-rdynamic)
    # Added: glibc keeps the math functions (sinf, atan2f, sqrtf) in libm; the Windows CRT has them
    # in the default libraries. Native test executables call engine code that uses them directly.
    # Altered: macOS has no libm to name: its math functions are in libSystem, which the driver
    # always links, so the Apple link line stays without it. Linux and Windows are unchanged.
    if (NOT APPLE)
        link_libraries(m)
    endif()
    if (CMAKE_C_COMPILER_ID MATCHES "Clang")
        # Added: fail the native build on any cast that truncates a pointer (or widens an int
        # into one) so 64-bit builds stay pointer-safe. Clang only: these warning groups have
        # no GCC equivalent. Windows compile flags are unchanged.
        add_compile_options(
            -Werror=pointer-to-int-cast
            -Werror=int-to-pointer-cast
            -Werror=void-pointer-to-int-cast
            -Werror=void-pointer-to-enum-cast
            -Werror=pointer-to-enum-cast
            -Werror=int-conversion
        )
    endif()
else()
    message(FATAL_ERROR "Unsupported compiler: ${CMAKE_CXX_COMPILER_ID}")
endif()

# Added: Sanitizer flags for the native Null build; must be set before the subdirectories
# so every native target (engine libs, Jones3DGame, Jones3D-headless) is instrumented.
if (JONES3D_SANITIZE)
    if (WIN32)
        message(FATAL_ERROR "JONES3D_SANITIZE is only supported on native (non-Windows) builds")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)

    # Added: the GPU unit suites create a real Vulkan device, and the loader dlcloses the driver
    # when that device is destroyed. LeakSanitizer then sees the driver's still-owned allocations
    # as leaks, with stacks under libc's thread start rather than in our code. Keeping the driver
    # loaded for the test process (LD_PRELOAD) avoids the false report without suppressing leaks.
    set(JONES3D_SANITIZE_GPU_DRIVER_PRELOAD "" CACHE STRING
        "Semicolon-separated Vulkan driver libraries to LD_PRELOAD in the GPU unit suites under sanitizers")
    if (NOT JONES3D_SANITIZE_GPU_DRIVER_PRELOAD)
        find_library(JONES3D_VULKAN_LVP_LIBRARY NAMES vulkan_lvp)
        if (JONES3D_VULKAN_LVP_LIBRARY)
            set(JONES3D_SANITIZE_GPU_DRIVER_PRELOAD "${JONES3D_VULKAN_LVP_LIBRARY}" CACHE STRING
                "Semicolon-separated Vulkan driver libraries to LD_PRELOAD in the GPU unit suites under sanitizers" FORCE)
        else()
            message(STATUS "JONES3D_SANITIZE: Mesa lavapipe (vulkan_lvp) was not found; "
                "GPU unit suites may report driver allocations as leaks")
        endif()
    endif()
endif()

# Added: appends LD_PRELOAD to a test's ENVIRONMENT, keeping whatever the test already sets.
# The GPU suites call this even when sanitizers are off, so the function itself checks the option.
function(jones3d_sanitize_preload_gpu_driver test_name)
    if (NOT JONES3D_SANITIZE OR NOT JONES3D_SANITIZE_GPU_DRIVER_PRELOAD)
        return()
    endif()

    string(REPLACE ";" ":" jones3d_preload_paths "${JONES3D_SANITIZE_GPU_DRIVER_PRELOAD}")
    get_test_property("${test_name}" ENVIRONMENT jones3d_test_environment)
    if (jones3d_test_environment STREQUAL "NOTFOUND")
        set(jones3d_test_environment "")
    endif()
    list(APPEND jones3d_test_environment "LD_PRELOAD=${jones3d_preload_paths}")
    set_tests_properties("${test_name}" PROPERTIES ENVIRONMENT "${jones3d_test_environment}")
endfunction()

# Added: the UTF-8 application manifest helper. Windows executables carry the manifest so the
# UCRT's char* file APIs use the UTF-8 code page, matching the UTF-8 paths the game passes around.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/WindowsManifest.cmake")

# Add Libs subdirectory
add_subdirectory(Libs)

# Add main project Jones3D
add_subdirectory(Jones3D)

if (JONES3D_BUILD_PROGRAMS)
    add_subdirectory(Programs)
endif()

# Added: give every executable of the game and the Libs tests the UTF-8 manifest. Babylon's own
# test programs take Babylon's copy through babylon_add_module_tests(), so skip targets whose
# sources live under Babylon/: Babylon must not depend on files outside its own tree.
if (WIN32)
    function(jones3d_add_windows_manifests directory)
        get_property(jones3d_dir_targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
        foreach(jones3d_target IN LISTS jones3d_dir_targets)
            get_target_property(jones3d_target_type "${jones3d_target}" TYPE)
            if (NOT jones3d_target_type STREQUAL "EXECUTABLE")
                continue()
            endif()

            get_target_property(jones3d_target_source_dir "${jones3d_target}" SOURCE_DIR)
            string(FIND "${jones3d_target_source_dir}" "${PROJECT_SOURCE_DIR}/Babylon"
                jones3d_babylon_pos)
            if (jones3d_babylon_pos EQUAL 0)
                continue()
            endif()

            j3d_add_windows_manifest("${jones3d_target}")
        endforeach()

        get_property(jones3d_dir_subdirs DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
        foreach(jones3d_subdir IN LISTS jones3d_dir_subdirs)
            jones3d_add_windows_manifests("${jones3d_subdir}")
        endforeach()
    endfunction()

    jones3d_add_windows_manifests("${PROJECT_SOURCE_DIR}")
endif()

if (CMAKE_CONFIGURATION_TYPES)
    string(REPLACE ";" ", " JONES3D_CONFIGURATION_SUMMARY "${CMAKE_CONFIGURATION_TYPES}")
else()
    if (CMAKE_BUILD_TYPE)
        set(JONES3D_CONFIGURATION_SUMMARY "${CMAKE_BUILD_TYPE}")
    else()
        set(JONES3D_CONFIGURATION_SUMMARY "<default>")
    endif()
endif()

message(STATUS "")
message(STATUS "OpenJones3D configuration summary")
jones3d_print_config_entry("Version" "v${JONES3D_VERSION_TEXT}${JONES3D_BUILD_SUFFIX}")
jones3d_print_config_entry("Generator" "${CMAKE_GENERATOR}")
if (CMAKE_GENERATOR_PLATFORM)
    jones3d_print_config_entry("Platform" "${CMAKE_GENERATOR_PLATFORM}")
endif()
if (CMAKE_CONFIGURATION_TYPES)
    jones3d_print_config_entry("Configurations" "${JONES3D_CONFIGURATION_SUMMARY}")
else()
    jones3d_print_config_entry("Build type" "${JONES3D_CONFIGURATION_SUMMARY}")
endif()
jones3d_print_config_entry("Graphics API" "${JONES3D_GAPI_NAME}")
jones3d_print_config_option("QOL improvements" JONES3D_QOL_IMPROVEMENTS)
jones3d_print_config_option("Runtime guards" JONES3D_RUNTIME_GUARDS)
jones3d_print_config_option("Speedrun build" JONES3D_SPEEDRUN_BUILD)
jones3d_print_config_option("Build programs" JONES3D_BUILD_PROGRAMS)
jones3d_print_config_option("Build tests" JONES3D_BUILD_TESTS)

# Added: CPack packages the game component only (M8.5). Windows gets the player
# zip; the same configuration makes a tar.gz for local checks on Linux, whose
# release artifact comes from packaging/linux/make-appimage.sh instead. The
# headless runner's tools component is deliberately not packaged.
if (JONES3D_PLATFORM_BABYLON)
    set(CPACK_PACKAGE_NAME "Jones3D_EX")
    set(CPACK_PACKAGE_VERSION "${JONES3D_VERSION_TEXT}")
    set(CPACK_COMPONENTS_ALL game)
    set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
    # Files at the archive root, like the Windows zip layout: Jones3D.exe and
    # Data/ next to each other, then licenses/, README.md and CHANGELOG.md.
    set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY OFF)
    if (WIN32)
        set(CPACK_GENERATOR "ZIP")
        set(CPACK_PACKAGE_FILE_NAME "Jones3D_EX-${JONES3D_VERSION_TEXT}-windows-x64")
        set(CPACK_ARCHIVE_GAME_FILE_NAME "Jones3D_EX-${JONES3D_VERSION_TEXT}-windows-x64")
    else()
        set(CPACK_GENERATOR "TGZ")
        set(CPACK_PACKAGE_FILE_NAME "Jones3D_EX-${JONES3D_VERSION_TEXT}-linux-x86_64")
        set(CPACK_ARCHIVE_GAME_FILE_NAME "Jones3D_EX-${JONES3D_VERSION_TEXT}-linux-x86_64")
    endif()
    include(CPack)
endif()

# Added: bundle innoextract.exe in the Windows package so the setup wizard can
# unpack GOG offline installers beside Jones3D.exe, like the Linux AppImage
# bundles it. Fill JONES3D_INNOEXTRACT_DIR with the output of
# packaging/windows/fetch-innoextract.sh (it holds innoextract.exe and a
# license/ directory); leave it unset to package without innoextract.
set(JONES3D_INNOEXTRACT_DIR "" CACHE PATH
    "Directory with innoextract.exe and license/ to bundle in the Windows package (see packaging/windows/fetch-innoextract.sh)")
if (JONES3D_INNOEXTRACT_DIR AND WIN32)
    if (NOT EXISTS "${JONES3D_INNOEXTRACT_DIR}/innoextract.exe")
        message(FATAL_ERROR
            "JONES3D_INNOEXTRACT_DIR is set but ${JONES3D_INNOEXTRACT_DIR}/innoextract.exe does not exist; "
            "run packaging/windows/fetch-innoextract.sh <dir> and point JONES3D_INNOEXTRACT_DIR at <dir>, or clear it.")
    endif()
    install(PROGRAMS "${JONES3D_INNOEXTRACT_DIR}/innoextract.exe"
        DESTINATION "." COMPONENT game)
    install(DIRECTORY "${JONES3D_INNOEXTRACT_DIR}/license/"
        DESTINATION "licenses/innoextract" COMPONENT game)
endif()
