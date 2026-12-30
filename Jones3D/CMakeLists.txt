cmake_minimum_required(VERSION 3.15)
project(Jones3D)

# Added: The Null platform compiles the application layer into an object library so native builds
# validate it. The Platform/Null headless runner and the tests are excluded from the object library;
# the headless runner links it in below.
# Altered: the Windows-only Platform/Win32 files and the DirectX 9 Jones3D.exe went with the
# Win32/DirectX game (ADR-0011).
file(GLOB_RECURSE JONES3D_GAME_SOURCES CONFIGURE_DEPENDS *.c)
file(GLOB_RECURSE JONES3D_GAME_HEADERS CONFIGURE_DEPENDS *.h)
list(FILTER JONES3D_GAME_SOURCES EXCLUDE REGEX ".*/Tests/.*")
list(FILTER JONES3D_GAME_HEADERS EXCLUDE REGEX ".*/Tests/.*")
list(FILTER JONES3D_GAME_SOURCES EXCLUDE REGEX ".*/Platform/Null/.*")
list(FILTER JONES3D_GAME_HEADERS EXCLUDE REGEX ".*/Platform/Null/.*")
# Added: the Babylon column's platform directory (JonesBabylon.c) is linked into the
# executables that own it, never globbed into the shared application layer.
list(FILTER JONES3D_GAME_SOURCES EXCLUDE REGEX ".*/Platform/Babylon/.*")
list(FILTER JONES3D_GAME_HEADERS EXCLUDE REGEX ".*/Platform/Babylon/.*")

add_library(Jones3DGame OBJECT ${JONES3D_GAME_SOURCES} ${JONES3D_GAME_HEADERS})

# Same include directory as the Jones3D targets built for Windows.
target_include_directories(Jones3DGame PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(Jones3DGame PUBLIC Libs)

# Added: The Null headless runner: the application layer object library plus the
# Platform/Null main(). Link groups/repeated libs resolve the static-library cycles.
file(GLOB JONES3D_NULL_SOURCES CONFIGURE_DEPENDS Platform/Null/*.c)

# Added: the menu skin, assets, context and screens (ADR-0026, ADR-0035). They are part of the
# Babylon column only, compiled into its executables and its UI tests.
set(JONES3D_BABYLON_UI_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiAssets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiAssets.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiSkin.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiSkin.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiPrompts.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiPrompts.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudOverlay.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudOverlay.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudWidget.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowDraw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowDraw.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowWidget.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowTreasureView.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowTreasureView.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowNameView.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowNameView.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowHint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowHint.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowShapes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowShapes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudItemNames.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudItemNames.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudPadIcons.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudPadIcons.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudPromptWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudPromptWidget.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudDpadWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudDpadWidget.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudShapes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudShapes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudWheelShapes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHudWheelShapes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelLayout.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelHint.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelCanvas.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelCanvas.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHealthPageWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesHealthPageWidget.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelSlotsHint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelSlotsHint.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelHealthHint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelHealthHint.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelWidget.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelWidgetFade.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelWidgetFade.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiModal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiModal.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWindowMode.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWindowMode.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiModalMessage.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiContext.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiNavigation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiNavigation.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiText.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiSaveLoad.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiSaveLoad.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiMainMenu.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiMainMenu.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiEndScreens.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiEndScreens.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiDisplaySettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiDisplayChoices.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiDisplayConfig.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiDisplayModes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiDisplayScreen.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiDisplaySettings.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiBrightnessCalibration.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiBrightnessCalibration.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiSoundSettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiSoundSettings.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiPauseMenu.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiPauseMenu.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiGameplaySettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiGameplaySettings.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiStore.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiStore.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiControls.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiControlsEdit.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiControlsScreen.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiControlsSchemeList.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiControlsSchemeList.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiControlsText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiControls.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiButtonLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiButtonLayoutControls.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiButtonLayoutModel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiButtonLayoutDraw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiButtonLayoutCallouts.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiButtonLayoutCallouts.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiButtonLayout.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiOptions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiOptions.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiOptionsHelp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiOptionsHelp.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiOptionsBackground.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUiOptionsBackground.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesGogInstaller.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesGogInstaller.h"
)

# Added: the Babylon column's control scheme files (M7.17a), shared by the headless and windowed
# executables and the unit tests.
set(JONES3D_CONTROL_SCHEME_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesControlSchemes.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesControlSchemes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesBabylonWindow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesBabylonWindow.h"
)

# Added: the Null message/insert-CD stubs, split from JonesPlatformNull.c so the Babylon column
# can provide its in-game screens for exactly those two and keep the other Null stubs.
set(JONES3D_NULL_MESSAGE_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullMessageDialog.c"
)

# Added: the Null save/load/exit stubs, split from JonesPlatformNull.c so the Babylon column can
# provide its in-game screens for exactly those three.
set(JONES3D_NULL_SAVELOAD_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullSaveLoad.c"
)

# Added: the Null start-mode mapping and main menu stub, split so the Babylon column can provide
# its real menu.
set(JONES3D_NULL_MAINMENU_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullMainMenu.c"
)

# Added: the Null statistics/level-completed/game-over stubs, split from JonesPlatformNull.c so
# the Babylon column can provide its in-game screens for exactly those three.
set(JONES3D_NULL_ENDSCREENS_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullEndScreens.c"
)

# Added: the Null Display and Sound settings stubs, split from JonesPlatformNull.c so the Babylon
# column can provide its in-game screens for exactly those two.
set(JONES3D_NULL_SETTINGS_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullSettingsDialog.c"
)

# Added: the Null pause menu stub, split from JonesPlatformNull.c so the Babylon column can provide
# the in-game screen and the headless runner still answers at once.
set(JONES3D_NULL_PAUSEMENU_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullPauseMenu.c"
)

# Added: the Null Gameplay settings stub, split from JonesPlatformNull.c so the Babylon column can
# provide its in-game screen.
set(JONES3D_NULL_GAMEPLAY_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullGameplayDialog.c"
)

# Added: the Null jonesConfig startup/shutdown and active-scheme no-op, split from
# JonesPlatformNull.c so the Babylon column's control scheme module provides them.
set(JONES3D_NULL_CONFIG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullConfig.c"
)

# Added: the Null Controls dialog stub, split from JonesPlatformNull.c so the Babylon column can
# provide its in-game screen (JonesUiControls.cpp). The headless runner keeps this stub.
set(JONES3D_NULL_CONTROLOPTIONS_DIALOG_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullControlOptions.c"
)

# Added: the Null PostCloseMessage stub, split from JonesPlatformNull.c so the Babylon column's
# own JonesBabylonMainSys.cpp can record the quit request that really ends its loop.
set(JONES3D_NULL_MAINSYS_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesPlatformNullMainSys.c"
)

# Added: the Babylon column's JonesMainSys replacements, compiled into its headless and windowed
# executables and the UI tests.
set(JONES3D_BABYLON_MAINSYS_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesBabylonMainSys.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesDeviceLost.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesDeviceLost.h"
)

# Added: the weapon wheel's platform input reader. The Null column uses the Null reader (no
# pad); the Babylon column replaces it with the one reading stdBabylonEvents_InputState.
set(JONES3D_NULL_WEAPONWHEELINPUT_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesWeaponWheelInput.c"
)
set(JONES3D_BABYLON_WEAPONWHEELINPUT_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponWheelInput.cpp"
)

# Added: the weapon slots' platform input reader, swapped like the weapon wheel's reader.
set(JONES3D_NULL_WEAPONSLOTSINPUT_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesWeaponSlotsInput.c"
)
set(JONES3D_BABYLON_WEAPONSLOTSINPUT_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesWeaponSlotsInput.cpp"
)
set(JONES3D_BABYLON_PADCONTROL_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesPadControl.cpp"
)
set(JONES3D_BABYLON_KEYBOARDCONTROL_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesKeyboardControl.cpp"
)

# Added: the new inventory row's platform input reader, swapped like the weapon wheel's reader.
set(JONES3D_NULL_ITEMROWDEVICEINPUT_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/JonesItemRowDeviceInput.c"
)
set(JONES3D_BABYLON_ITEMROWDEVICEINPUT_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesItemRowDeviceInput.cpp"
)

# Added: the Babylon column swaps the Null main() for the Platform/Babylon composition root.
set(JONES3D_HEADLESS_SOURCES ${JONES3D_NULL_SOURCES})
if (J3D_PLATFORM_BABYLON)
    enable_language(CXX)
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Null/main.c")
    # Added: the Babylon headless runner uses the Babylon message screens too; with no window
    # they answer the Null value without blocking, so the Null stub file must not be linked.
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_MESSAGE_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_SAVELOAD_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_MAINMENU_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_ENDSCREENS_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_SETTINGS_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_PAUSEMENU_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_GAMEPLAY_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_CONFIG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_CONTROLOPTIONS_DIALOG_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_MAINSYS_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_WEAPONWHEELINPUT_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_WEAPONSLOTSINPUT_SOURCE}")
    list(REMOVE_ITEM JONES3D_HEADLESS_SOURCES "${JONES3D_NULL_ITEMROWDEVICEINPUT_SOURCE}")
    list(APPEND JONES3D_HEADLESS_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/main.cpp"
        ${JONES3D_BABYLON_UI_SOURCES}
        ${JONES3D_CONTROL_SCHEME_SOURCES}
        ${JONES3D_BABYLON_MAINSYS_SOURCE}
        "${JONES3D_BABYLON_WEAPONWHEELINPUT_SOURCE}"
        "${JONES3D_BABYLON_WEAPONSLOTSINPUT_SOURCE}"
        "${JONES3D_BABYLON_ITEMROWDEVICEINPUT_SOURCE}"
        "${JONES3D_BABYLON_PADCONTROL_SOURCE}"
        "${JONES3D_BABYLON_KEYBOARDCONTROL_SOURCE}"
    )
endif()

add_executable(Jones3D-headless ${JONES3D_HEADLESS_SOURCES})
target_include_directories(Jones3D-headless PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

if (J3D_PLATFORM_BABYLON)
    set_target_properties(Jones3D-headless PROPERTIES LINKER_LANGUAGE CXX)
endif()

# Added: The same "Libs" interface dependencies as the Windows Jones3D targets link,
# repeated inside a GNU ld start/end group so the static-library cycles resolve.
get_property(JONES3D_LIBS_INTERFACE TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)

# Added: --start-group/--end-group are GNU ld and lld options; macOS's ld64 has no such options
# and rescans static libraries by itself, so the Apple branch links the same libraries without
# the group flags. Linux and Windows link lines are unchanged.
# Added: MSVC's link.exe has no group options either and also resolves symbols across all static
# libraries on its own, so the Babylon column under MSVC takes the same branch.
if (APPLE OR MSVC)
    target_link_libraries(Jones3D-headless PRIVATE
        Jones3DGame
        ${JONES3D_LIBS_INTERFACE}
    )
else()
    target_link_libraries(Jones3D-headless PRIVATE
        -Wl,--start-group
        Jones3DGame
        ${JONES3D_LIBS_INTERFACE}
        -Wl,--end-group
    )
endif()

# Added: The Null platform links libm directly (the Windows CRT math functions come
# with the CRT shim wherever they are shimmed). macOS has no libm: its math functions are
# in libSystem, which the driver always links, so naming it there would fail to resolve.
# Added: on Windows the math functions are in the CRT, and MSVC has no m.lib at all.
if (NOT APPLE AND NOT WIN32)
    target_link_libraries(Jones3D-headless PRIVATE m)
endif()

if (J3D_PLATFORM_BABYLON)
    # Added: the painter's TrueType and PNG support (ADR-0031).
    target_link_libraries(Jones3D-headless PRIVATE babylon::ui babylon::uirender babylon::font babylon::image babylon::process)
endif()

# Added: the windowed Jones3D of the Babylon column: the Platform/Babylon composition root
# and run, plus the Platform/Null helpers except its main() and the headless runner. Linked
# exactly like Jones3D-headless. Jones3D-headless itself never sees these sources.
if (J3D_PLATFORM_BABYLON)
    set(JONES3D_WINDOWED_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/mainWindowed.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesBabylon.c"
        # Added: the setup wizard and its host values (M8 wizard); the GOG installer adapter is in the UI sources.
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesSetupWizard.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesSetupWizard.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesSetupWindow.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesSetupWindow.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesSetupHost.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesSetupHost.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/JonesUtf8Path.h"
        ${JONES3D_BABYLON_UI_SOURCES}
        ${JONES3D_CONTROL_SCHEME_SOURCES}
        ${JONES3D_BABYLON_MAINSYS_SOURCE}
    )
    foreach(JONES3D_NULL_SOURCE ${JONES3D_NULL_SOURCES})
        if (NOT JONES3D_NULL_SOURCE MATCHES "/Platform/Null/(main|JonesHeadless)\\.c$"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_MESSAGE_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_SAVELOAD_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_MAINMENU_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_ENDSCREENS_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_SETTINGS_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_PAUSEMENU_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_GAMEPLAY_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_CONFIG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_CONTROLOPTIONS_DIALOG_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_MAINSYS_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_WEAPONWHEELINPUT_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_WEAPONSLOTSINPUT_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_ITEMROWDEVICEINPUT_SOURCE}"
            AND NOT JONES3D_NULL_SOURCE STREQUAL "${JONES3D_NULL_ITEMROWBACKDROP_SOURCE}")
            list(APPEND JONES3D_WINDOWED_SOURCES ${JONES3D_NULL_SOURCE})
        endif()
    endforeach()
    list(APPEND JONES3D_WINDOWED_SOURCES
        "${JONES3D_BABYLON_WEAPONWHEELINPUT_SOURCE}"
        "${JONES3D_BABYLON_WEAPONSLOTSINPUT_SOURCE}"
        "${JONES3D_BABYLON_ITEMROWDEVICEINPUT_SOURCE}"
        "${JONES3D_BABYLON_PADCONTROL_SOURCE}"
        "${JONES3D_BABYLON_KEYBOARDCONTROL_SOURCE}")

    # Added: on Windows this is a console-subsystem program with the plain main() of
    # mainWindowed.cpp: SDL3 needs no SDL_main on desktop Windows, so MinGW and MSVC link it
    # as is, and its stderr diagnostics stay visible like on the other hosts.
    add_executable(Jones3D ${JONES3D_WINDOWED_SOURCES})
    target_include_directories(Jones3D PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
    set_target_properties(Jones3D PROPERTIES LINKER_LANGUAGE CXX)

    # Added: no group flags on macOS and MSVC, as for Jones3D-headless above.
    if (APPLE OR MSVC)
        target_link_libraries(Jones3D PRIVATE
            Jones3DGame
            ${JONES3D_LIBS_INTERFACE}
        )
    else()
        target_link_libraries(Jones3D PRIVATE
            -Wl,--start-group
            Jones3DGame
            ${JONES3D_LIBS_INTERFACE}
            -Wl,--end-group
        )
    endif()
    if (NOT APPLE AND NOT WIN32)
        target_link_libraries(Jones3D PRIVATE m)
    endif()

    target_link_libraries(Jones3D PRIVATE babylon::ui babylon::font babylon::image
        babylon::uirender babylon::process)

    # Added: the Windows application icon (packaging/windows/jones3d-ex.rc + .ico) so Explorer,
    # the taskbar and installer shortcuts show the game's art instead of a blank default. The
    # committed multi-size .ico needs no image tools at build time. Only this windowed executable
    # gets it, never Jones3D-headless or the tests.
    #
    # Under MinGW CMake compiles the icon .rc with windres into its own object, separate from the
    # manifest's .rc object (resource 1 24) that WindowsManifest.cmake adds; the two resource types
    # (RT_GROUP_ICON/RT_ICON vs RT_MANIFEST) do not clash and both link into the exe. Under MSVC
    # rc.exe turns the .rc into a .res that link.exe embeds alongside the manifest mt.exe embeds
    # from the .manifest source, so adding the .rc does not disable the manifest. The .rc names
    # the .ico by relative path, so packaging/windows goes on the resource include path: CMake
    # passes it as -I to windres and /I to rc.exe, which both resolve data files that way.
    if (WIN32)
        # Added: the VERSIONINFO resource (packaging/windows/jones3d-ex-version.rc.in) so Explorer's
        # Details tab and security tools show the game's name, version and licence. It is
        # configured from the root project version (OpenJones3D_VERSION_*, since the project()
        # above resets PROJECT_VERSION_*) into the build tree and embedded only in Jones3D,
        # never in Jones3D-headless or the tests.
        if (JONES3D_VERSION_PRERELEASE)
            set(JONES3D_VERSION_FILEFLAGS "VS_FF_PRERELEASE")
        else()
            set(JONES3D_VERSION_FILEFLAGS "0x0L")
        endif()
        configure_file(
            "${CMAKE_SOURCE_DIR}/packaging/windows/jones3d-ex-version.rc.in"
            "${CMAKE_CURRENT_BINARY_DIR}/jones3d-ex-version.rc"
            @ONLY
        )
        target_sources(Jones3D PRIVATE
            "${CMAKE_SOURCE_DIR}/packaging/windows/jones3d-ex.rc"
            "${CMAKE_CURRENT_BINARY_DIR}/jones3d-ex-version.rc"
        )
        target_include_directories(Jones3D PRIVATE "${CMAKE_SOURCE_DIR}/packaging/windows")
    endif()
endif()

if (JONES3D_BUILD_TESTS)
    add_subdirectory(Main/Tests)
    add_subdirectory(Display/Tests)
    if (J3D_PLATFORM_BABYLON)
        add_subdirectory(Platform/Babylon/Tests)
    endif()

    # Added: --version answers before any engine code runs, so these tests need no game data.
    # The expected text is built from the root project's version so a version bump updates the tests.
    string(REPLACE "." "\\." JONES3D_VERSION_REGEX "${JONES3D_VERSION_TEXT}")
    set(JONES3D_VERSION_REGEX "^${JONES3D_PRODUCT_NAME} v${JONES3D_VERSION_REGEX}")
    add_test(NAME Jones3D.Version COMMAND Jones3D-headless --version)
    set_tests_properties(Jones3D.Version PROPERTIES
        LABELS "unit;Jones3D"
        PASS_REGULAR_EXPRESSION "${JONES3D_VERSION_REGEX}"
    )
    if (TARGET Jones3D)
        add_test(NAME Jones3D.WindowedVersion COMMAND Jones3D --version)
        set_tests_properties(Jones3D.WindowedVersion PROPERTIES
            LABELS "unit;Jones3D"
            PASS_REGULAR_EXPRESSION "${JONES3D_VERSION_REGEX}"
        )

        if (WIN32)
            # Added: checks the VERSIONINFO resource embedded in Jones3D.exe against the root
            # project version and the expected fixed strings.
            add_executable(Jones3DVersionInfoTest
                "${CMAKE_SOURCE_DIR}/packaging/windows/Tests/VersionInfoTest.c"
            )
            target_link_libraries(Jones3DVersionInfoTest PRIVATE version)
            add_test(NAME Jones3D.WindowsVersionInfo
                COMMAND Jones3DVersionInfoTest
                    "$<TARGET_FILE:Jones3D>"
                    "${JONES3D_VERSION_TEXT}"
                    "${OpenJones3D_VERSION_MAJOR}"
                    "${OpenJones3D_VERSION_MINOR}"
                    "${OpenJones3D_VERSION_PATCH}"
            )
            set_tests_properties(Jones3D.WindowsVersionInfo PROPERTIES
                LABELS "unit;Jones3D"
            )
        endif()

        # Added: the windowed data tools must not need SDL video. This runs --hash-data over an
        # empty folder with no DISPLAY/WAYLAND_DISPLAY and expects the tool's exit 1 and message,
        # never the SDL platform error.
        add_test(NAME Jones3D.HashDataWithoutDisplay
            COMMAND ${CMAKE_COMMAND}
                "-DTOOL=$<TARGET_FILE:Jones3D>"
                "-DHASH_DIR=${CMAKE_CURRENT_BINARY_DIR}/hash-data-empty"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/Tests/RunHashDataTool.cmake"
        )
        set_tests_properties(Jones3D.HashDataWithoutDisplay PROPERTIES
            LABELS "unit;Jones3D"
            ENVIRONMENT "DISPLAY=;WAYLAND_DISPLAY="
            PASS_REGULAR_EXPRESSION "no game data found"
            FAIL_REGULAR_EXPRESSION "could not create the SDL platform"
            TIMEOUT 60
        )

        # Added: every package is made from the installed game component, so this checks that the
        # shipped game files (Data/resource, #49) are in it.
        add_test(NAME Jones3D.PackageFiles
            COMMAND ${CMAKE_COMMAND}
                "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
                "-DCONFIG=$<CONFIG>"
                "-DSOURCE_DATA_DIR=${CMAKE_SOURCE_DIR}/Data"
                "-DSTAGING_DIR=${CMAKE_CURRENT_BINARY_DIR}/package-files-check"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Babylon/Tests/CheckPackageFiles.cmake"
        )
        set_tests_properties(Jones3D.PackageFiles PROPERTIES
            LABELS "unit;Jones3D"
            TIMEOUT 120
        )
    endif()
endif()

# Added: the committed UI assets (fonts, prompt PNGs, licenses) and, in Data/resource,
# the game files no original archive has (#49) sit next to
# the Babylon-column executables and the same tree installs next to them
# (ADR-0031). The game finds it below FileSystem::basePath(), so a checkout
# run needs no configuration path.
if (J3D_PLATFORM_BABYLON)
    set(JONES3D_UI_DATA_DIR "${CMAKE_SOURCE_DIR}/Data")
    # Added: both executables share one output directory, so one custom command copies Data/
    # once; two POST_BUILD copies raced when ninja linked them in parallel. The stamp reruns the
    # copy when a file in Data/ changes. Visual Studio puts the executables in a per-configuration
    # subdirectory; single-config generators do not.
    get_property(JONES3D_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if (JONES3D_MULTI_CONFIG)
        set(JONES3D_BABYLON_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
    else()
        set(JONES3D_BABYLON_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}")
    endif()
    set(JONES3D_UI_DATA_STAMP "${JONES3D_BABYLON_OUTPUT_DIR}/Data.stamp")
    file(GLOB_RECURSE JONES3D_UI_DATA_FILES CONFIGURE_DEPENDS LIST_DIRECTORIES false
        "${JONES3D_UI_DATA_DIR}/*")
    add_custom_command(
        OUTPUT "${JONES3D_UI_DATA_STAMP}"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${JONES3D_UI_DATA_DIR}" "${JONES3D_BABYLON_OUTPUT_DIR}/Data"
        COMMAND ${CMAKE_COMMAND} -E touch "${JONES3D_UI_DATA_STAMP}"
        DEPENDS ${JONES3D_UI_DATA_FILES}
        COMMENT "Copying Data/ next to the game executables"
        VERBATIM)
    add_custom_target(Jones3DData DEPENDS "${JONES3D_UI_DATA_STAMP}")
    foreach (JONES3D_BABYLON_EXECUTABLE Jones3D-headless Jones3D)
        if (TARGET ${JONES3D_BABYLON_EXECUTABLE})
            add_dependencies(${JONES3D_BABYLON_EXECUTABLE} Jones3DData)
        endif()
    endforeach()

    # Added: the player package layout (M8.5). The game component carries the
    # windowed program and the UI data next to it; the headless runner is a
    # tool and is not part of a package. `cmake --install --component game`
    # produces the tree both the AppImage script and CPack start from.
    install(TARGETS Jones3D RUNTIME DESTINATION "." COMPONENT game)
    install(DIRECTORY "${JONES3D_UI_DATA_DIR}" DESTINATION "." COMPONENT game)
    install(TARGETS Jones3D-headless RUNTIME DESTINATION "." COMPONENT tools)
    install(FILES "${CMAKE_SOURCE_DIR}/README.md" "${CMAKE_SOURCE_DIR}/CHANGELOG.md"
        DESTINATION "." COMPONENT game)

    # Added: the licenses of everything compiled into the windowed program:
    # the game, Babylon, SDL3, miniaudio, stb, jansson, SMAA and CAS. Data/ already
    # carries the font and prompt licenses of the UI assets.
    install(FILES "${CMAKE_SOURCE_DIR}/LICENSE"
        DESTINATION "licenses" COMPONENT game)
    install(FILES "${CMAKE_SOURCE_DIR}/Babylon/LICENSE"
        DESTINATION "licenses/Babylon" COMPONENT game)
    install(FILES "${CMAKE_SOURCE_DIR}/Babylon/third_party/miniaudio/LICENSE"
        DESTINATION "licenses/miniaudio" COMPONENT game)
    install(FILES "${CMAKE_SOURCE_DIR}/Babylon/third_party/stb/LICENSE"
        DESTINATION "licenses/stb" COMPONENT game)
    install(FILES "${CMAKE_SOURCE_DIR}/Libs/external/jansson/LICENSE"
        DESTINATION "licenses/jansson" COMPONENT game)
    install(FILES "${CMAKE_SOURCE_DIR}/Libs/std/Babylon/Shaders/SMAA-LICENSE.txt"
        DESTINATION "licenses/smaa" COMPONENT game)
    install(FILES "${CMAKE_SOURCE_DIR}/Libs/std/Babylon/Shaders/CAS-LICENSE.txt"
        DESTINATION "licenses/cas" COMPONENT game)
    get_property(JONES3D_SDL3_SOURCE_DIR GLOBAL PROPERTY BABYLON_SDL3_SOURCE_DIR)
    if (JONES3D_SDL3_SOURCE_DIR AND EXISTS "${JONES3D_SDL3_SOURCE_DIR}/LICENSE.txt")
        install(FILES "${JONES3D_SDL3_SOURCE_DIR}/LICENSE.txt"
            DESTINATION "licenses/SDL3" COMPONENT game)
    else()
        message(WARNING "SDL3's license file was not found; packages will lack licenses/SDL3")
    endif()
endif()
