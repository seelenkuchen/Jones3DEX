# Added: the HUD regressions compile the real JonesHud.c, Sound.c and sithSoundMixer.c with
# synthetic driver buffers and a test clock, then link the engine libraries for everything else.
add_executable(jonesHudTests JonesHudTest.c "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudPrompt.c" "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudDpad.c" "${CMAKE_CURRENT_SOURCE_DIR}/../../Main/JonesGamesaveStep.c")
target_include_directories(jonesHudTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHudTests PRIVATE J3D_TEST)
# Added: the HUD test supplies its own save-process stub; the shared step calls the recording one.
set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../Main/JonesGamesaveStep.c" PROPERTY COMPILE_DEFINITIONS
    sithGamesave_Process=JonesHudTest_GamesaveProcess
)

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
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconsLayout.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconsRow.c"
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

# Added: the icon maker's carried row items, further 6 x 3 passes and menu-id lookup, with the
# same host stubs as the fixed set test.
add_executable(jonesHudIconsRowTests
    JonesHudIconsRowTest.c
    JonesHudIconImageTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconImage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconsLayout.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconsRow.c"
    "${CMAKE_SOURCE_DIR}/Libs/std/Tests/stdGeneralTest.c"
)
target_include_directories(jonesHudIconsRowTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
    "${CMAKE_SOURCE_DIR}/Libs/std/Tests"
)

get_property(JONES3D_HUD_ICONS_ROW_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHudIconsRowTests PRIVATE
        ${JONES3D_HUD_ICONS_ROW_TEST_LIBS}
        j3dTestSupport
        unity
    )
else()
    target_link_libraries(jonesHudIconsRowTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HUD_ICONS_ROW_TEST_LIBS}
        j3dTestSupport
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHudIconsRowTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHudIconsRowTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHudIconsRowTest.c
    JonesHudIconImageTest.c
)

add_test(NAME Jones3D.HudIconsRow COMMAND jonesHudIconsRowTests)
set_tests_properties(Jones3D.HudIconsRow PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the row icon request gating and failed row pass tests, with the shared row icon stubs.
add_executable(jonesHudIconsRowRequestTests
    JonesHudIconsRowRequestTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconImage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconsLayout.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudIconsRow.c"
    "${CMAKE_SOURCE_DIR}/Libs/std/Tests/stdGeneralTest.c"
)
target_include_directories(jonesHudIconsRowRequestTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
    "${CMAKE_SOURCE_DIR}/Libs/std/Tests"
)

get_property(JONES3D_HUD_ICONS_ROW_REQUEST_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHudIconsRowRequestTests PRIVATE
        ${JONES3D_HUD_ICONS_ROW_REQUEST_TEST_LIBS}
        j3dTestSupport
        unity
    )
else()
    target_link_libraries(jonesHudIconsRowRequestTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HUD_ICONS_ROW_REQUEST_TEST_LIBS}
        j3dTestSupport
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHudIconsRowRequestTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHudIconsRowRequestTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHudIconsRowRequestTest.c
)

add_test(NAME Jones3D.HudIconsRowRequest COMMAND jonesHudIconsRowRequestTests)
set_tests_properties(Jones3D.HudIconsRowRequest PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the new inventory's pure item row state, compiled directly without game state.
add_executable(jonesItemRowTests
    JonesItemRowTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRow.c"
)
target_include_directories(jonesItemRowTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesItemRowTests PRIVATE J3D_TEST)

get_property(JONES3D_ITEMROW_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesItemRowTests PRIVATE
        ${JONES3D_ITEMROW_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesItemRowTests PRIVATE
        -Wl,--start-group
        ${JONES3D_ITEMROW_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesItemRowTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesItemRowTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesItemRowTest.c
)

add_test(NAME Jones3D.ItemRow COMMAND jonesItemRowTests)
set_tests_properties(Jones3D.ItemRow PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the new inventory item row's game connection, with stubbed HUD menu getters and sith
# inventory state; the real item row state is compiled beside it.
add_executable(jonesItemRowGameTests
    JonesItemRowGameTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRow.c"
)
target_include_directories(jonesItemRowGameTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesItemRowGameTests PRIVATE J3D_TEST)

get_property(JONES3D_ITEMROWGAME_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesItemRowGameTests PRIVATE
        ${JONES3D_ITEMROWGAME_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesItemRowGameTests PRIVATE
        -Wl,--start-group
        ${JONES3D_ITEMROWGAME_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesItemRowGameTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesItemRowGameTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesItemRowGameTest.c
)

add_test(NAME Jones3D.ItemRowGame COMMAND jonesItemRowGameTests)
set_tests_properties(Jones3D.ItemRowGame PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the new inventory row's opening decision over all input combinations.
add_executable(jonesNewInventoryTests
    JonesNewInventoryTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesNewInventory.c"
)
target_include_directories(jonesNewInventoryTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesNewInventoryTests PRIVATE J3D_TEST)

get_property(JONES3D_NEWINVENTORY_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesNewInventoryTests PRIVATE
        ${JONES3D_NEWINVENTORY_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesNewInventoryTests PRIVATE
        -Wl,--start-group
        ${JONES3D_NEWINVENTORY_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesNewInventoryTests PROPERTIES LINKER_LANGUAGE CXX)
endif()
set_target_properties(jonesNewInventoryTests PROPERTIES FOLDER "Tests/Jones3D")
source_group("Tests" FILES JonesNewInventoryTest.c)
add_test(NAME Jones3D.NewInventory COMMAND jonesNewInventoryTests)
set_tests_properties(Jones3D.NewInventory PROPERTIES LABELS "unit;Jones3D" TIMEOUT 60)

# Added: the new inventory item row's layout and pointer round trip.
add_executable(jonesItemRowLayoutTests
    JonesItemRowLayoutTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowLayout.c"
)
target_include_directories(jonesItemRowLayoutTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesItemRowLayoutTests PRIVATE J3D_TEST)

get_property(JONES3D_ITEMROWLAYOUT_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesItemRowLayoutTests PRIVATE
        ${JONES3D_ITEMROWLAYOUT_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesItemRowLayoutTests PRIVATE
        -Wl,--start-group
        ${JONES3D_ITEMROWLAYOUT_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesItemRowLayoutTests PROPERTIES LINKER_LANGUAGE CXX)
endif()
set_target_properties(jonesItemRowLayoutTests PROPERTIES FOLDER "Tests/Jones3D")
source_group("Tests" FILES JonesItemRowLayoutTest.c)
add_test(NAME Jones3D.ItemRowLayout COMMAND jonesItemRowLayoutTests)
set_tests_properties(Jones3D.ItemRowLayout PROPERTIES LABELS "unit;Jones3D" TIMEOUT 60)

# Added: the new inventory row's session with stubbed input, game fill and HUD actions.
add_executable(jonesItemRowMenuTests
    JonesItemRowMenuTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowMenu.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRow.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowLayout.c"
)
target_include_directories(jonesItemRowMenuTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesItemRowMenuTests PRIVATE J3D_TEST)

get_property(JONES3D_ITEMROWMENU_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesItemRowMenuTests PRIVATE
        ${JONES3D_ITEMROWMENU_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesItemRowMenuTests PRIVATE
        -Wl,--start-group
        ${JONES3D_ITEMROWMENU_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesItemRowMenuTests PROPERTIES LINKER_LANGUAGE CXX)
endif()
set_target_properties(jonesItemRowMenuTests PROPERTIES FOLDER "Tests/Jones3D")
source_group("Tests" FILES JonesItemRowMenuTest.c)
add_test(NAME Jones3D.ItemRowMenu COMMAND jonesItemRowMenuTests)
set_tests_properties(Jones3D.ItemRowMenu PROPERTIES LABELS "unit;Jones3D" TIMEOUT 60)

# Added: the weapon wheel's pure state machine tests. The module needs no game state, so the
# test compiles it directly and drives every frame and clock boundary.
add_executable(jonesWeaponWheelTests
    JonesWeaponWheelTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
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
    JonesWeaponWheelGameTestSupport.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponPendingKey.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelOwner.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelPointer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthKeyMute.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelMouse.c"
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
    JonesWeaponWheelGameTestSupport.c
)

add_test(NAME Jones3D.WeaponWheelGame COMMAND jonesWeaponWheelGameTests)
set_tests_properties(Jones3D.WeaponWheelGame PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the weapon wheel's pointing rule for a stick already pushed at opening. The module is
# pure, so the test compiles it directly and drives every frame and angle directly.
add_executable(jonesWeaponWheelOpeningPointTests
    JonesWeaponWheelOpeningPointTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
)
target_include_directories(jonesWeaponWheelOpeningPointTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelOpeningPointTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELOPENINGPOINT_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelOpeningPointTests PRIVATE
        ${JONES3D_WEAPONWHEELOPENINGPOINT_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelOpeningPointTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELOPENINGPOINT_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelOpeningPointTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelOpeningPointTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelOpeningPointTest.c
)

add_test(NAME Jones3D.WeaponWheelOpeningPoint COMMAND jonesWeaponWheelOpeningPointTests)
set_tests_properties(Jones3D.WeaponWheelOpeningPoint PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the weapon wheel's left-stick movement hold, right-stick freedom and hidden-HUD rule,
# with stubs for the input reader, controls, HUD, simulation state and fixed tick.
add_executable(jonesWeaponWheelMovementHoldTests
    JonesWeaponWheelMovementHoldTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponPendingKey.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelOwner.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelPointer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthKeyMute.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelMouse.c"
)
target_include_directories(jonesWeaponWheelMovementHoldTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelMovementHoldTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELMOVEMENTHOLD_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelMovementHoldTests PRIVATE
        ${JONES3D_WEAPONWHEELMOVEMENTHOLD_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelMovementHoldTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELMOVEMENTHOLD_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelMovementHoldTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelMovementHoldTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelMovementHoldTest.c
)

add_test(NAME Jones3D.WeaponWheelMovementHold COMMAND jonesWeaponWheelMovementHoldTests)
set_tests_properties(Jones3D.WeaponWheelMovementHold PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the D-pad display's assigned weapon slots while the wheel feature is active, with local
# inventory, quick-select, config and clock stubs.
add_executable(jonesHudDpadSlotsTests
    JonesHudDpadSlotsTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudDpad.c"
)
target_include_directories(jonesHudDpadSlotsTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHudDpadSlotsTests PRIVATE J3D_TEST)

get_property(JONES3D_HUDDPADSLOTS_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHudDpadSlotsTests PRIVATE
        ${JONES3D_HUDDPADSLOTS_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesHudDpadSlotsTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HUDDPADSLOTS_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHudDpadSlotsTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHudDpadSlotsTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHudDpadSlotsTest.c
)

add_test(NAME Jones3D.HudDpadSlots COMMAND jonesHudDpadSlotsTests)
set_tests_properties(Jones3D.HudDpadSlots PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the assigned weapon slots' game rules, with stubs for the wheel state, controls,
# inventory and fixed tick.
add_executable(jonesWeaponSlotsGameTests
    JonesWeaponSlotsGameTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponPendingKey.c"
)
target_include_directories(jonesWeaponSlotsGameTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponSlotsGameTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONSLOTSGAME_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponSlotsGameTests PRIVATE
        ${JONES3D_WEAPONSLOTSGAME_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponSlotsGameTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONSLOTSGAME_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponSlotsGameTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponSlotsGameTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponSlotsGameTest.c
)

add_test(NAME Jones3D.WeaponSlotsGame COMMAND jonesWeaponSlotsGameTests)
set_tests_properties(Jones3D.WeaponSlotsGame PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the healing item choice's game rules, with stubs for the wheel state, input reader,
# controls and inventory; the real sith health choice and quick-select getters are linked.
add_executable(jonesHealthChoiceGameTests
    JonesHealthChoiceGameTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
)
target_include_directories(jonesHealthChoiceGameTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHealthChoiceGameTests PRIVATE J3D_TEST)

get_property(JONES3D_HEALTHCHOICEGAME_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHealthChoiceGameTests PRIVATE
        ${JONES3D_HEALTHCHOICEGAME_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesHealthChoiceGameTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HEALTHCHOICEGAME_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHealthChoiceGameTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHealthChoiceGameTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHealthChoiceGameTest.c
)

add_test(NAME Jones3D.HealthChoiceGame COMMAND jonesHealthChoiceGameTests)
set_tests_properties(Jones3D.HealthChoiceGame PROPERTIES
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

# Added: the weapon wheel's virtual mouse pointer, pure and tested for units, clamping and
# non-finite motion.
add_executable(jonesWeaponWheelPointerTests
    JonesWeaponWheelPointerTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelPointer.c"
)
target_include_directories(jonesWeaponWheelPointerTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelPointerTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELPOINTER_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelPointerTests PRIVATE
        ${JONES3D_WEAPONWHEELPOINTER_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelPointerTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELPOINTER_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelPointerTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelPointerTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelPointerTest.c
)

add_test(NAME Jones3D.WeaponWheelPointer COMMAND jonesWeaponWheelPointerTests)
set_tests_properties(Jones3D.WeaponWheelPointer PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the weapon wheel on Modern keyboard and mouse, with the game connection, owner,
# pointer and state machine compiled against stubs for the input reader and simulation state.
add_executable(jonesWeaponWheelKeyboardTests
    JonesWeaponWheelKeyboardTest.c
    JonesWeaponWheelKeyboardTestSupport.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponPendingKey.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelOwner.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelPointer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthKeyMute.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelMouse.c"
)
target_include_directories(jonesWeaponWheelKeyboardTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelKeyboardTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELKEYBOARD_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelKeyboardTests PRIVATE
        ${JONES3D_WEAPONWHEELKEYBOARD_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelKeyboardTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELKEYBOARD_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelKeyboardTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelKeyboardTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelKeyboardTest.c
    JonesWeaponWheelKeyboardTestSupport.c
)

add_test(NAME Jones3D.WeaponWheelKeyboard COMMAND jonesWeaponWheelKeyboardTests)
set_tests_properties(Jones3D.WeaponWheelKeyboard PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the weapon wheel's Q tap behavior on Modern keyboard and mouse, with the same shared
# stubs and the same sources as the keyboard test.
add_executable(jonesWeaponWheelKeyboardTapTests
    JonesWeaponWheelKeyboardTapTest.c
    JonesWeaponWheelKeyboardTestSupport.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponPendingKey.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelOwner.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelPointer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthKeyMute.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelMouse.c"
)
target_include_directories(jonesWeaponWheelKeyboardTapTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelKeyboardTapTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelKeyboardTapTests PRIVATE
        ${JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelKeyboardTapTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelKeyboardTapTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelKeyboardTapTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelKeyboardTapTest.c
    JonesWeaponWheelKeyboardTestSupport.c
)

add_test(NAME Jones3D.WeaponWheelKeyboardTap COMMAND jonesWeaponWheelKeyboardTapTests)
set_tests_properties(Jones3D.WeaponWheelKeyboardTap PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the Health key weapon wheel: tap and hold boundaries, healing page use, ownership,
# mutes, page switching and option/style off cases, with the shared keyboard test support.
add_executable(jonesWeaponWheelKeyboardHealthTests
    JonesWeaponWheelKeyboardHealthTest.c
    JonesWeaponWheelKeyboardTestSupport.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponPendingKey.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelOwner.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelPointer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthKeyMute.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelMouse.c"
)
target_include_directories(jonesWeaponWheelKeyboardHealthTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelKeyboardHealthTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelKeyboardHealthTests PRIVATE
        ${JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelKeyboardHealthTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelKeyboardHealthTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelKeyboardHealthTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelKeyboardHealthTest.c
    JonesWeaponWheelKeyboardTestSupport.c
)

add_test(NAME Jones3D.WeaponWheelKeyboardHealth COMMAND jonesWeaponWheelKeyboardHealthTests)
set_tests_properties(Jones3D.WeaponWheelKeyboardHealth PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)


# Added: the mouse page switch, right-button set/clear and target-lock mute beside the keyboard
# weapon wheel, the pad wheel unaffected and every reset mute, with the shared keyboard support.
add_executable(jonesWeaponWheelKeyboardMouseTests
    JonesWeaponWheelKeyboardMouseTest.c
    JonesWeaponWheelKeyboardTestSupport.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponPendingKey.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCount.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelOwner.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelPointer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthKeyMute.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelMouse.c"
)
target_include_directories(jonesWeaponWheelKeyboardMouseTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWeaponWheelKeyboardMouseTests PRIVATE J3D_TEST)

get_property(JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWeaponWheelKeyboardMouseTests PRIVATE
        ${JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWeaponWheelKeyboardMouseTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WEAPONWHEELKEYBOARDTAP_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWeaponWheelKeyboardMouseTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWeaponWheelKeyboardMouseTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWeaponWheelKeyboardMouseTest.c
    JonesWeaponWheelKeyboardTestSupport.c
)

add_test(NAME Jones3D.WeaponWheelKeyboardMouse COMMAND jonesWeaponWheelKeyboardMouseTests)
set_tests_properties(Jones3D.WeaponWheelKeyboardMouse PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)


# Added: the shared wheel pointing rule, pure and tested for both place rings, every border's
# hold, awaiting sticks and NaN as the centre.
add_executable(jonesWheelPointingTests
    JonesWheelPointingTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
)
target_include_directories(jonesWheelPointingTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesWheelPointingTests PRIVATE J3D_TEST)

get_property(JONES3D_WHEELPOINTING_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesWheelPointingTests PRIVATE
        ${JONES3D_WHEELPOINTING_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesWheelPointingTests PRIVATE
        -Wl,--start-group
        ${JONES3D_WHEELPOINTING_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesWheelPointingTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesWheelPointingTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesWheelPointingTest.c
)

add_test(NAME Jones3D.WheelPointing COMMAND jonesWheelPointingTests)
set_tests_properties(Jones3D.WheelPointing PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the pure healing page rules, tested frame by frame without game state.
add_executable(jonesHealthPageTests
    JonesHealthPageTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
)
target_include_directories(jonesHealthPageTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHealthPageTests PRIVATE J3D_TEST)

get_property(JONES3D_HEALTHPAGE_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHealthPageTests PRIVATE
        ${JONES3D_HEALTHPAGE_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesHealthPageTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HEALTHPAGE_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHealthPageTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHealthPageTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHealthPageTest.c
)

add_test(NAME Jones3D.HealthPage COMMAND jonesHealthPageTests)
set_tests_properties(Jones3D.HealthPage PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the healing page's inactive reset and drawing snapshot, split from the main game test
# to keep each file under the 800-line limit.
add_executable(jonesHealthChoiceGameSnapshotTests
    JonesHealthChoiceGameSnapshotTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
)
target_include_directories(jonesHealthChoiceGameSnapshotTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHealthChoiceGameSnapshotTests PRIVATE J3D_TEST)

get_property(JONES3D_HEALTHCHOICEGAMESNAPSHOT_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHealthChoiceGameSnapshotTests PRIVATE
        ${JONES3D_HEALTHCHOICEGAMESNAPSHOT_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesHealthChoiceGameSnapshotTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HEALTHCHOICEGAMESNAPSHOT_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHealthChoiceGameSnapshotTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHealthChoiceGameSnapshotTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHealthChoiceGameSnapshotTest.c
)

add_test(NAME Jones3D.HealthChoiceGameSnapshot COMMAND jonesHealthChoiceGameSnapshotTests)
set_tests_properties(Jones3D.HealthChoiceGameSnapshot PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the healing page's real release-to-USER0 path and dropped requests. The real player
# controls, health choice, quick-select and inventory run with the COG send recorded by a seam.
set(JONES_SITH_PLAYERCONTROLS_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Libs/sith/Gameplay/sithPlayerControls.c"
)
add_executable(jonesHealthChoiceGamePathTests
    JonesHealthChoiceGamePathTest.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelAllowed.c"
    ${JONES_SITH_PLAYERCONTROLS_PATH}
)
set_property(SOURCE "${JONES_SITH_PLAYERCONTROLS_PATH}" PROPERTY COMPILE_DEFINITIONS
    sithCog_SendMessage=JonesHealthChoiceGamePathTest_SendMessage
)
target_include_directories(jonesHealthChoiceGamePathTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
target_compile_definitions(jonesHealthChoiceGamePathTests PRIVATE J3D_TEST)

get_property(JONES3D_HEALTHCHOICEGAMEPATH_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)
if (APPLE OR MSVC)
    target_link_libraries(jonesHealthChoiceGamePathTests PRIVATE
        ${JONES3D_HEALTHCHOICEGAMEPATH_TEST_LIBS}
        unity
    )
else()
    target_link_libraries(jonesHealthChoiceGamePathTests PRIVATE
        -Wl,--start-group
        ${JONES3D_HEALTHCHOICEGAMEPATH_TEST_LIBS}
        unity
        -Wl,--end-group
        m
    )
endif()
if (J3D_PLATFORM_BABYLON)
    set_target_properties(jonesHealthChoiceGamePathTests PROPERTIES LINKER_LANGUAGE CXX)
endif()

set_target_properties(jonesHealthChoiceGamePathTests PROPERTIES
    FOLDER "Tests/Jones3D"
)

source_group("Tests" FILES
    JonesHealthChoiceGamePathTest.c
)

add_test(NAME Jones3D.HealthChoiceGamePath COMMAND jonesHealthChoiceGamePathTests)
set_tests_properties(Jones3D.HealthChoiceGamePath PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)
