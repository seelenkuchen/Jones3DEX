# Added: the command-line parser is pure C, so its tests run without the rest of the game.
add_executable(jonesCaptureTests
    JonesCaptureTestRunner.c
    JonesCaptureTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesCapture.c"
)

target_include_directories(jonesCaptureTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

get_property(JONES3D_CAPTURE_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
# Added: MSVC's link.exe has no group options and no m.lib; like ld64 it rescans the static
# libraries itself, so the Babylon column under MSVC links as on macOS.
if (APPLE OR MSVC)
    target_link_libraries(jonesCaptureTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesCaptureTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesCaptureTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesCaptureTestRunner.c
    JonesCaptureTest.c
)

add_test(NAME Jones3D.Capture COMMAND jonesCaptureTests)
set_tests_properties(Jones3D.Capture PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the F12 screenshot hotkey (JonesScreenshot.c). The module is compiled with a counting
# JonesMain_OnScreenshotKey, and the real sithControl key state comes from the column's scripted
# stdControl device, so a press, a held key and a release are checked without game assets.
add_executable(jonesScreenshotTests
    JonesScreenshotTestRunner.c
    JonesScreenshotTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesScreenshot.c"
)

target_include_directories(jonesScreenshotTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../JonesScreenshot.c" PROPERTY COMPILE_DEFINITIONS
    JonesMain_OnScreenshotKey=JonesScreenshotTest_OnScreenshotKey
    JonesScreenshot_WriteBugReport=JonesScreenshotTest_WriteBugReport
)

target_compile_definitions(jonesScreenshotTests PRIVATE J3D_TEST)

set(STDBABYLON_TEST_MAIN_DIR "${CMAKE_SOURCE_DIR}/Libs/std/Babylon")
std_use_babylon_test_main(jonesScreenshotTests "${CMAKE_CURRENT_SOURCE_DIR}/JonesScreenshotTestRunner.c")

if (APPLE OR MSVC)
    target_link_libraries(jonesScreenshotTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesScreenshotTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesScreenshotTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesScreenshotTestRunner.c
    JonesScreenshotTest.c
)

add_test(NAME Jones3D.Screenshot COMMAND jonesScreenshotTests)
set_tests_properties(Jones3D.Screenshot PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the game data check (ADR-0021, M8.3). It is plain C and needs no platform, so its test
# links the module directly, like jonesCaptureTests above.
add_executable(jonesDataTests
    JonesDataTestRunner.c
    JonesDataTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesData.c"
)

target_include_directories(jonesDataTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

if (APPLE OR MSVC)
    target_link_libraries(jonesDataTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesDataTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesDataTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesDataTestRunner.c
    JonesDataTest.c
)

add_test(NAME Jones3D.Data COMMAND jonesDataTests)
set_tests_properties(Jones3D.Data PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 120
)

# Added: the game data search, prompt loop and install tool (ADR-0021, M8.4). The candidate list
# and libraryfolders.vdf parser are pure, and the search and install cases use temporary folders,
# so the test needs no game assets.
add_executable(jonesDataLocateTests
    JonesDataLocateTestRunner.c
    JonesDataLocateTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesDataLocate.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesData.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesInstall.c"
)

target_include_directories(jonesDataLocateTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

# Added: the Startup-level user-data case uses stdUserDir, which reaches the file utilities; the
# Babylon column provides them through the adapter context.
set(STDBABYLON_TEST_MAIN_DIR "${CMAKE_SOURCE_DIR}/Libs/std/Babylon")
std_use_babylon_test_main(jonesDataLocateTests "${CMAKE_CURRENT_SOURCE_DIR}/JonesDataLocateTestRunner.c")

if (APPLE OR MSVC)
    target_link_libraries(jonesDataLocateTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesDataLocateTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesDataLocateTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesDataLocateTestRunner.c
    JonesDataLocateTest.c
)

add_test(NAME Jones3D.DataLocate COMMAND jonesDataLocateTests)
set_tests_properties(Jones3D.DataLocate PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 120
)

# Added: the game data install engine (M8 wizard, W2). Source finding, the copy plan and the copy
# run use temporary folders and a fake host, so the test needs no game assets.
add_executable(jonesInstallTests
    JonesInstallTestRunner.c
    JonesInstallTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesInstall.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesDataLocate.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesData.c"
)

target_include_directories(jonesInstallTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

set(STDBABYLON_TEST_MAIN_DIR "${CMAKE_SOURCE_DIR}/Libs/std/Babylon")
std_use_babylon_test_main(jonesInstallTests "${CMAKE_CURRENT_SOURCE_DIR}/JonesInstallTestRunner.c")

if (APPLE OR MSVC)
    target_link_libraries(jonesInstallTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesInstallTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesInstallTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesInstallTestRunner.c
    JonesInstallTest.c
)

add_test(NAME Jones3D.Install COMMAND jonesInstallTests)
set_tests_properties(Jones3D.Install PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 120
)


# Added: JonesFile_OpenResource must build every GOB path from the resource directory, not from the
# buffer it writes. The test supplies two tiny fake GOBs and a directory-search test double.
add_executable(jonesFileTests
    JonesFileTestRunner.c
    JonesFileTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesFile.c"
)

target_include_directories(jonesFileTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

if (APPLE OR MSVC)
    target_link_libraries(jonesFileTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesFileTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesFileTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesFileTestRunner.c
    JonesFileTest.c
)

add_test(NAME Jones3D.File COMMAND jonesFileTests)
set_tests_properties(Jones3D.File PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: JonesGamesaveStep ends the fixed-tick draw, processes the pending save or restore and
# re-captures the snapshots. The test renames the three calls to recording stubs so it checks the
# order and that the process result is passed through on success and failure.
add_executable(jonesGamesaveStepTests
    JonesGamesaveStepTestRunner.c
    JonesGamesaveStepTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesGamesaveStep.c"
)

target_include_directories(jonesGamesaveStepTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesGamesaveStepTests PRIVATE
    JonesFixedTick_EndDraw=JonesGamesaveStepTest_EndDraw
    JonesFixedTick_SyncToSimulation=JonesGamesaveStepTest_SyncToSimulation
    sithGamesave_Process=JonesGamesaveStepTest_Process
)

if (APPLE OR MSVC)
    target_link_libraries(jonesGamesaveStepTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesGamesaveStepTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesGamesaveStepTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesGamesaveStepTestRunner.c
    JonesGamesaveStepTest.c
)

add_test(NAME Jones3D.GamesaveStep COMMAND jonesGamesaveStepTests)
set_tests_properties(Jones3D.GamesaveStep PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: JonesGamesaveStep with the real fixed tick. The stub sithGamesave_Process clears
# SITH_TF_DISABLED as the level intro does, and the next drawn frame must keep the flag clear.
add_executable(jonesGamesaveStepFixedTickTests
    JonesGamesaveStepFixedTickTestRunner.c
    JonesGamesaveStepFixedTickTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesGamesaveStep.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesFixedTick.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesFixedTickAccumulator.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesFixedTickCameraSector.c"
)

target_include_directories(jonesGamesaveStepFixedTickTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesGamesaveStepFixedTickTests PRIVATE
    sithGamesave_Process=JonesGamesaveStepFixedTickTest_Process
)

if (APPLE OR MSVC)
    target_link_libraries(jonesGamesaveStepFixedTickTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesGamesaveStepFixedTickTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesGamesaveStepFixedTickTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesGamesaveStepFixedTickTestRunner.c
    JonesGamesaveStepFixedTickTest.c
)

add_test(NAME Jones3D.GamesaveStepFixedTick COMMAND jonesGamesaveStepFixedTickTests)
set_tests_properties(Jones3D.GamesaveStepFixedTick PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the video mode lookup JonesMain_FindClosestVideoMode (JonesMainTest.c). JonesMain.c needs
# the rest of the application layer, so the test links the Jones3DGame objects and the platform
# helpers of Platform/Null without its main(), like the Babylon column's Jones3D-headless. The
# tests only call the pure lookup function, so no platform is started. It ran in the Windows
# jones3dTests of the DirectX 9 Jones3D.exe until that went (ADR-0011); the capture cases that
# executable also ran are Jones3D.Capture above.
file(GLOB JONES3D_MAIN_TEST_PLATFORM_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../../Platform/Null/*.c")
list(FILTER JONES3D_MAIN_TEST_PLATFORM_SOURCES EXCLUDE REGEX "/Platform/Null/main\\.c$")

if (J3D_PLATFORM_BABYLON)
    # Added: the Babylon column's control scheme logic and its tests (M7.17a). The test supplies
    # the windowed/headless test double, so the real Platform/Babylon/JonesBabylonWindow.cpp is
    # not compiled here. The Babylon module replaces the split Null jonesConfig startup file.
    list(FILTER JONES3D_MAIN_TEST_PLATFORM_SOURCES EXCLUDE REGEX "/Platform/Null/JonesPlatformNullConfig\\.c$")
    list(APPEND JONES3D_MAIN_TEST_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/../../Platform/Babylon/JonesControlSchemes.c"
        "JonesControlSchemesTest.cpp"
        "JonesControlInvertTest.cpp"
        "JonesControlDefaultRunTest.cpp"
        "JonesQuickWhipKeyboardTest.cpp"
        "JonesDeviceLostGameTest.cpp"
    )
endif()

add_executable(jones3dTests
    jones3dTestRunner.c
    JonesMainTest.c
    JonesFixedTickTest.c
    ${JONES3D_MAIN_TEST_PLATFORM_SOURCES}
    ${JONES3D_MAIN_TEST_SOURCES}
)

if (J3D_PLATFORM_BABYLON)
    target_compile_definitions(jones3dTests PRIVATE
        JONES3D_CONTROL_SCHEMES_TEST
        JONES3D_CONTROL_INVERT_TEST
        JONES3D_CONTROL_DEFAULTRUN_TEST
        JONES3D_QUICKWHIP_KEYBOARD_TEST
        JONES3D_DEVICE_LOST_TEST
        # Added: keep Unity's malloc/free macros out of C++: inline STL code compiled here would
        # share one COMDAT with production and free CRT memory through unity_free, corrupting the
        # heap in Release.
        $<$<COMPILE_LANGUAGE:CXX>:UNITY_FIXTURE_NO_EXTRAS>
    )
endif()

target_include_directories(jones3dTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

# Added: no group options on macOS and MSVC, as for jonesCaptureTests above.
if (APPLE OR MSVC)
    target_link_libraries(jones3dTests PRIVATE
        Jones3DGame
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jones3dTests PRIVATE
        -Wl,--start-group
        Jones3DGame
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
    )
endif()
if (NOT APPLE AND NOT WIN32)
    target_link_libraries(jones3dTests PRIVATE m)
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jones3dTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jones3dTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    jones3dTestRunner.c
    JonesMainTest.c
    JonesFixedTickTest.c
)

add_test(NAME Jones3D.Main COMMAND jones3dTests)
set_tests_properties(Jones3D.Main PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the F5/F8 quick save and load hotkeys (JonesQuickSave.c). The module is compiled with
# counting JonesMain seams and a controllable gamesave state, while the real sithControl binding
# table and scripted stdControl key state drive the keys without game assets.
add_executable(jonesQuickSaveTests
    JonesQuickSaveTestRunner.c
    JonesQuickSaveTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesQuickSave.c"
)

target_include_directories(jonesQuickSaveTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../JonesQuickSave.c" PROPERTY COMPILE_DEFINITIONS
    JonesMain_CanOpenPauseMenu=JonesQuickSaveTest_CanOpenPauseMenu
    JonesMain_OnQuickSaveKey=JonesQuickSaveTest_OnQuickSaveKey
    JonesMain_OnQuickLoadKey=JonesQuickSaveTest_OnQuickLoadKey
    sithGamesave_GetState=JonesQuickSaveTest_GetState
)

target_compile_definitions(jonesQuickSaveTests PRIVATE J3D_TEST)

set(STDBABYLON_TEST_MAIN_DIR "${CMAKE_SOURCE_DIR}/Libs/std/Babylon")
std_use_babylon_test_main(jonesQuickSaveTests "${CMAKE_CURRENT_SOURCE_DIR}/JonesQuickSaveTestRunner.c")

if (APPLE OR MSVC)
    target_link_libraries(jonesQuickSaveTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesQuickSaveTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesQuickSaveTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesQuickSaveTestRunner.c
    JonesQuickSaveTest.c
)

add_test(NAME Jones3D.QuickSave COMMAND jonesQuickSaveTests)
set_tests_properties(Jones3D.QuickSave PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: what the game writes to the run log (JonesRunLog.c, JonesRunLogFilter.c). The run log and the
# config are replaced by recording functions, so the test writes no file.
add_executable(jonesRunLogTests
    JonesRunLogTestRunner.c
    JonesRunLogTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesRunLog.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesRunLogFilter.c"
)

target_include_directories(jonesRunLogTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../JonesRunLog.c" PROPERTY COMPILE_DEFINITIONS
    stdRunLog_Write=JonesRunLogTest_Write
    stdRunLog_WriteDisplay=JonesRunLogTest_WriteDisplay
    stdConfig_GetObjectText=JonesRunLogTest_GetObjectText
)

if (APPLE OR MSVC)
    target_link_libraries(jonesRunLogTests PRIVATE
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesRunLogTests PRIVATE
        -Wl,--start-group
        ${JONES3D_CAPTURE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()

set_target_properties(jonesRunLogTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesRunLogTestRunner.c
    JonesRunLogTest.c
)

add_test(NAME Jones3D.RunLog COMMAND jonesRunLogTests)
set_tests_properties(Jones3D.RunLog PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)
