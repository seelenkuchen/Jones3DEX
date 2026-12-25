# Added: the HUD regressions compile the real JonesHud.c, Sound.c and sithSoundMixer.c with
# synthetic driver buffers and a test clock, then link the engine libraries for everything else.
add_executable(jonesHudTests JonesHudTest.c "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudPrompt.c" "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudDpad.c")
target_include_directories(jonesHudTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHudTests PRIVATE J3D_TEST)

get_property(JONES3D_HUD_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
# Same link grouping as jonesCaptureTests: macOS and MSVC rescan static libraries themselves.
if (APPLE OR MSVC)
    target_link_libraries(jonesHudTests PRIVATE
        ${JONES3D_HUD_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesHudTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HUD_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHudTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHudTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHudTest.c
)

add_test(NAME Jones3D.Hud COMMAND jonesHudTests)
set_tests_properties(Jones3D.Hud PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the D-pad display state, fade and hidden-reason cases. The quick-select getters and the
# HUD visibility query are local stubs, so the test counts every query and controls the clock.
add_executable(jonesHudDpadTests
    JonesHudDpadTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudDpad.c"
)
target_include_directories(jonesHudDpadTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHudDpadTests PRIVATE J3D_TEST)

get_property(JONES3D_HUD_DPAD_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHudDpadTests PRIVATE
        ${JONES3D_HUD_DPAD_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesHudDpadTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HUD_DPAD_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHudDpadTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHudDpadTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHudDpadTest.c
)

add_test(NAME Jones3D.HudDpad COMMAND jonesHudDpadTests)
set_tests_properties(Jones3D.HudDpad PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the flat item icon CPU helpers and maker, with the engine calls stubbed in the test.
add_executable(jonesHudIconsTests
    JonesHudIconsTest.c
    JonesHudIconImageTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconImage.c"
    "${CMAKE_SOURCE_DIR}/Libs/std/Tests/stdGeneralTest.c"
)
target_include_directories(jonesHudIconsTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
    "${CMAKE_SOURCE_DIR}/Libs/std/Tests"
)

get_property(JONES3D_HUD_ICON_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHudIconsTests PRIVATE
        ${JONES3D_HUD_ICON_TEST_LIBS}
        j3dTestSupport
        unity
    )
else()
    target_link_libraries(jonesHudIconsTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HUD_ICON_TEST_LIBS}
        j3dTestSupport
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHudIconsTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHudIconsTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHudIconsTest.c
    JonesHudIconImageTest.c
)

add_test(NAME Jones3D.HudIcons COMMAND jonesHudIconsTests)
set_tests_properties(Jones3D.HudIcons PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the weapon wheel's pure state machine tests. The module needs no game state, so the
# test compiles it directly and drives every frame and clock boundary.
add_executable(jonesWeaponWheelTests
    JonesWeaponWheelTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
)
target_include_directories(jonesWeaponWheelTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEEL_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelTests PRIVATE
        ${JONES3D_WEAPONWHEEL_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEEL_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelTest.c
)

add_test(NAME Jones3D.WeaponWheel COMMAND jonesWeaponWheelTests)
set_tests_properties(Jones3D.WeaponWheel PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the weapon wheel's game connection, with stubs for the input reader, controls, HUD,
# simulation state and fixed tick. Both the connection and the pure state machine are compiled.
add_executable(jonesWeaponWheelGameTests
    JonesWeaponWheelGameTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
)
target_include_directories(jonesWeaponWheelGameTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelGameTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELGAME_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelGameTests PRIVATE
        ${JONES3D_WEAPONWHEELGAME_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelGameTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELGAME_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelGameTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelGameTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelGameTest.c
)

add_test(NAME Jones3D.WeaponWheelGame COMMAND jonesWeaponWheelGameTests)
set_tests_properties(Jones3D.WeaponWheelGame PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the weapon wheel's stack-count rule, a pure function tested for every weapon.
add_executable(jonesWeaponWheelCountTests
    JonesWeaponWheelCountTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
)
target_include_directories(jonesWeaponWheelCountTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelCountTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELCOUNT_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelCountTests PRIVATE
        ${JONES3D_WEAPONWHEELCOUNT_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelCountTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELCOUNT_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelCountTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelCountTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelCountTest.c
)

add_test(NAME Jones3D.WeaponWheelCount COMMAND jonesWeaponWheelCountTests)
set_tests_properties(Jones3D.WeaponWheelCount PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)
