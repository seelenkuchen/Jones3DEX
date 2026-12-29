# Added: the Babylon column's stdPlatform time, files, stdControl device and simulation cvar adapter
# tests. Only the Babylon column builds them (guarded by the caller), matching how stdTests is
# registered in Libs/std/Tests.
set(STDBABYLON_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_executable(stdBabylonTests
    stdPlatformTimeBabylonTest.cpp
    stdFileBabylonTest.cpp
    stdControlBabylonTest.cpp
    stdBabylonEventsTest.cpp
    stdBabylonMouseCaptureTest.cpp
    stdBabylonLogSinkTest.cpp
    stdBabylonTourTest.cpp
    stdCvarBabylonTest.cpp
    "${STDBABYLON_SOURCE_DIR}/stdBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonCvars.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonEvents.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonMouseCapture.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonLogSink.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonTour.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdPlatformTimeBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonPath.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdFileBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdFileUtilBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdControlDevicesBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdCvarBabylon.cpp"
    # The Null-column key states the device adapter writes into: the suite drives the whole
    # stdControl read, so stdControlNull.c is compiled with the adapter it tests.
    "${STDBABYLON_SOURCE_DIR}/../Null/stdControlNull.c"
)

target_compile_definitions(stdBabylonTests PRIVATE
    J3D_TEST
    # The stdControlNull.c this suite compiles has to agree with the game's Babylon column.
    STDCONTROL_BABYLON_DEVICES=1
    # Added: keep Unity's malloc/free macros out of C++: inline STL code compiled here would share
    # one COMDAT with production and free CRT memory through unity_free, corrupting the heap in Release.
    $<$<COMPILE_LANGUAGE:CXX>:UNITY_FIXTURE_NO_EXTRAS>
)

# The test and the adapter files include <std/...> (via Libs) and <babylon/...> (via the links).
target_include_directories(stdBabylonTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

target_link_libraries(stdBabylonTests PRIVATE
    j3dcore
    j3dTestSupport
    babylon::time
    babylon::files
    babylon::log
    babylon::platform
    babylon::render
    babylon::input
    babylon::cvars
)

set_target_properties(stdBabylonTests PROPERTIES
    FOLDER "Tests/Libs/std"
    LINKER_LANGUAGE CXX
)

source_group("Tested Sources" FILES
    "${STDBABYLON_SOURCE_DIR}/stdBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonCvars.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonEvents.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonMouseCapture.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonLogSink.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonTour.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdPlatformTimeBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdBabylonPath.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdFileBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdFileUtilBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdControlDevicesBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdCvarBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/../Null/stdControlNull.c"
)

add_test(NAME std.Babylon COMMAND stdBabylonTests)
set_tests_properties(std.Babylon PROPERTIES
    LABELS "unit;std"
)

# Added: the run log and its parts. Their own executable, because the program's one log and the
# stand-ins for the display do not mix with the suites above.
add_executable(stdRunLogTests
    stdRunLogFileTest.cpp
    stdRunLogRepeatsTest.cpp
    stdRunLogRedactTest.cpp
    stdRunLogWriterTest.cpp
    stdRunLogLastLineTest.cpp
    stdRunLogBabylonTest.cpp
    stdRunLogTestSupport.cpp
    "${STDBABYLON_SOURCE_DIR}/stdBabylonLogSink.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdRunLogBabylon.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdRunLogFile.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdRunLogInfo.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdRunLogRedact.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdRunLogRepeats.cpp"
    "${STDBABYLON_SOURCE_DIR}/stdRunLogWriter.cpp"
)

target_compile_definitions(stdRunLogTests PRIVATE
    J3D_TEST
    # As for stdBabylonTests: no Unity malloc macros in C++.
    $<$<COMPILE_LANGUAGE:CXX>:UNITY_FIXTURE_NO_EXTRAS>
)

target_link_libraries(stdRunLogTests PRIVATE
    j3dcore
    j3dTestSupport
    babylon::files
    babylon::log
    babylon::platform
    babylon::render
    # stdBabylon.h names the types of these.
    babylon::time
    babylon::input
    babylon::cvars
)

set_target_properties(stdRunLogTests PROPERTIES
    FOLDER "Tests/Libs/std"
    LINKER_LANGUAGE CXX
)

add_test(NAME std.RunLog COMMAND stdRunLogTests)
set_tests_properties(std.RunLog PROPERTIES
    LABELS "unit;std"
)
