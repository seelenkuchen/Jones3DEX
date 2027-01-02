# Added: the GPU and logic tests of the game's menus (ADR-0026, ADR-0035), beside the
# std/render-on-Babylon tests. They compile the menu assets, skin, context and screens, link the
# Babylon column's std stack and the SDL GPU device, and run only with the Babylon column.
set(JONES3D_UI_TEST_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../..")

add_executable(Jones3DUiPainterTests
    JonesUiRenderTest.cpp
    JonesUiModalTest.cpp
    JonesUiNavigationTest.cpp
    JonesDeviceLostTest.cpp
    JonesUiPromptsTest.cpp
    JonesUiSaveLoadTest.cpp
    JonesUiMainMenuTest.cpp
    JonesUiTextTest.cpp
    JonesUiEndScreensTest.cpp
    JonesUiSettingsTestSupport.cpp
    JonesUiDisplaySettingsTest.cpp
    JonesUiSoundSettingsTest.cpp
    JonesUiGameplaySettingsTest.cpp
    JonesUiDefaultRunTest.cpp
    JonesMoveAssistOptionTest.cpp
    JonesAutoMoveOptionsTest.cpp
    JonesUiOptionsTest.cpp
    JonesUiBrightnessTest.cpp
    JonesUiPauseMenuTest.cpp
    JonesUiStoreTest.cpp
    JonesUiStoreNavigationTest.cpp
    JonesUiControlsTest.cpp
    JonesUiControlsSchemeTest.cpp
    JonesUiControlsSchemeListTest.cpp
    JonesUiControlsInvertTest.cpp
    JonesUiControlsLayoutTest.cpp
    JonesUiButtonLayoutTest.cpp
    JonesUiButtonLayoutCalloutsTest.cpp
    JonesUiActionIdsTest.cpp
    JonesHudOverlayTest.cpp
    JonesHudDpadWidgetTest.cpp
    JonesHudShapesTest.cpp
    JonesHudWheelShapesTest.cpp
    JonesPadControlTest.cpp
    JonesWeaponWheelSlotsHintTest.cpp
    JonesWeaponWheelHealthHintTest.cpp
    JonesWeaponWheelKeyboardBadgeTest.cpp
    JonesWeaponWheelKeyboardHintsTest.cpp
    JonesWeaponWheelWidgetTest.cpp
    JonesItemRowWidgetTest.cpp
    JonesItemRowWidgetTestSupport.cpp
    JonesItemRowHeaderHintTest.cpp
    JonesHealthPageWidgetTest.cpp
    JonesHealthPageSetIconTest.cpp
    JonesHealthPageSampleTest.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiAssets.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiSkin.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiPrompts.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiModal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiModalMessage.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWindowMode.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiContext.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiNavigation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiSaveLoad.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiMainMenu.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiEndScreens.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiDisplaySettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiDisplayChoices.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiDisplayConfig.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiDisplayModes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiDisplayScreen.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiBrightnessCalibration.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiSoundSettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiPauseMenu.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiGameplaySettings.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiStore.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiControls.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiControlsEdit.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiControlsScreen.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiControlsSchemeList.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiControlsText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiButtonLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiButtonLayoutControls.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiButtonLayoutModel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiButtonLayoutDraw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiButtonLayoutCallouts.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiOptions.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiOptionsHelp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiOptionsBackground.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesBabylonMainSys.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesDeviceLost.cpp"
    # Added: the control-scheme module the Controls screen reads and writes (M7.17a). It is part of
    # the Babylon column, not of Jones3DGame, so the test compiles it itself.
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesControlSchemes.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudOverlay.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudPadIcons.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudPromptWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudDpadWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudItemNames.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudShapes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHudWheelShapes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesPadControl.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesKeyboardControl.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelLayout.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelCanvas.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesHealthPageWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelSlotsHint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelHealthHint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelWidgetFade.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowDraw.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowWidget.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowTreasureView.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowNameView.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowHint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowShapes.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesItemRow.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesItemRowLayout.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesItemRowMenu.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesNewInventory.c"
    # Added: the two application-layer modules the Gameplay screen calls. The rest of the game
    # layer is not linked, so the test needs only what these two compile units use.
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesReticle.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesDisplay.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesHudPrompt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesHudDpad.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesHudIconImage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponWheel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWheelPointing.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesHealthPage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponPendingKey.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponSlotsGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesHealthChoiceGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponWheelGame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponWheelAllowed.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponWheelCount.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponWheelOwner.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponWheelPointer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesHealthKeyMute.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Display/JonesWeaponWheelMouse.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Play/jonesInventory.c"
    # Added: the release table the menu language detection reads through JonesMain_GetDataRelease;
    # the test stubs that getter, so only this table module is compiled in.
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Main/JonesData.c"
    # Added: the pause menu's Quick Save row asks the F5 quick save module whether saving is
    # allowed.
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Main/JonesQuickSave.c"
    # Added: the sound layer compiled with J3D_TEST, so the Game Over case can install a synthetic
    # sound bank without a game asset. The library's copy is not pulled because this object
    # defines every Sound function.
    "${JONES3D_UI_TEST_ROOT}/Libs/sound/Sound.c"
)

target_compile_definitions(Jones3DUiPainterTests PRIVATE J3D_TEST)

# Added: the pause menu tests set the pending save/restore state the Quick Save row checks
# without writing a save file; only the quick save module's sithGamesave_GetState is replaced.
set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../../Main/JonesQuickSave.c" PROPERTY COMPILE_DEFINITIONS
    sithGamesave_GetState=JonesUiPauseMenuTest_GetState
)

target_include_directories(Jones3DUiPainterTests PRIVATE
    "${JONES3D_UI_TEST_ROOT}"
)

get_property(JONES3D_UI_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)

if (APPLE OR MSVC)
    target_link_libraries(Jones3DUiPainterTests PRIVATE
        ${JONES3D_UI_TEST_LIBS}
        babylon::ui
        babylon::uirender
        babylon::render
        babylon::font
        babylon::image
        babylon_doctest
        # Added: SDL_getenv reads BABYLON_REQUIRE_GPU. Babylon links SDL privately, so its headers
        # come from the SDL target itself (static when Babylon fetched SDL).
        $<IF:$<TARGET_EXISTS:SDL3::SDL3-static>,SDL3::SDL3-static,SDL3::SDL3>
    )
else()
    target_link_libraries(Jones3DUiPainterTests PRIVATE
        -Wl,--start-group
        ${JONES3D_UI_TEST_LIBS}
        -Wl,--end-group
        babylon::ui
        babylon::uirender
        babylon::render
        babylon::font
        babylon::image
        babylon_doctest
        $<IF:$<TARGET_EXISTS:SDL3::SDL3-static>,SDL3::SDL3-static,SDL3::SDL3>
        m
    )
endif()

set_target_properties(Jones3DUiPainterTests PROPERTIES
    FOLDER "Tests/Jones3D"
    LINKER_LANGUAGE CXX
)

# The SDL GPU cases need SDL's video subsystem; the offscreen driver needs no display. Without a GPU
# the case prints a skip and passes, unless BABYLON_REQUIRE_GPU=1.
add_test(NAME Jones3D.UiPainter COMMAND Jones3DUiPainterTests)
set_tests_properties(Jones3D.UiPainter PROPERTIES
    LABELS "unit;Jones3D"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    ENVIRONMENT "SDL_VIDEO_DRIVER=$<IF:$<PLATFORM_ID:Darwin>,dummy,offscreen>"
    TIMEOUT 120
)
# Added: keep the Vulkan driver loaded under ASan so the device teardown is not a false leak.
jones3d_sanitize_preload_gpu_driver(Jones3D.UiPainter)

# Added: the menu asset cases read the committed Data/ui files through the file system's base path,
# so the test executable needs Data/ beside it just like the game (ADR-0031).
add_custom_command(TARGET Jones3DUiPainterTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${JONES3D_UI_TEST_ROOT}/Data" "$<TARGET_FILE_DIR:Jones3DUiPainterTests>/Data"
    COMMENT "Copying Data/ next to Jones3DUiPainterTests")

# Added: the setup wizard's model and screen builders (M8 wizard, W4a). The model tests use
# NullPlatform, NullProcess and temporary folders holding fake game data; the screen test lays
# every screen out with a NullPainter, so neither needs a GPU or game assets.
add_executable(Jones3DSetupWizardTests
    JonesSetupWizardTest.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesSetupWizard.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesSetupWindow.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesSetupHost.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesGogInstaller.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiSkin.cpp"
    # Added: JonesUiSkin reads the menu text table for the Toggle value words; the wizard test
    # compiles the table too and stubs the two game getters JonesUiText_ApplyConfig reads.
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesUiText.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Main/JonesInstall.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Main/JonesData.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../Main/JonesDataLocate.c"
)

target_compile_definitions(Jones3DSetupWizardTests PRIVATE J3D_TEST)

target_include_directories(Jones3DSetupWizardTests PRIVATE
    "${JONES3D_UI_TEST_ROOT}"
)

get_property(JONES3D_SETUP_TEST_LIBS TARGET Libs PROPERTY INTERFACE_LINK_LIBRARIES)

if (APPLE OR MSVC)
    target_link_libraries(Jones3DSetupWizardTests PRIVATE
        ${JONES3D_SETUP_TEST_LIBS}
        babylon::ui
        babylon::uirender
        babylon::process
        babylon::render
        babylon::font
        babylon::image
        babylon_doctest
        $<IF:$<TARGET_EXISTS:SDL3::SDL3-static>,SDL3::SDL3-static,SDL3::SDL3>
    )
else()
    target_link_libraries(Jones3DSetupWizardTests PRIVATE
        -Wl,--start-group
        ${JONES3D_SETUP_TEST_LIBS}
        -Wl,--end-group
        babylon::ui
        babylon::uirender
        babylon::process
        babylon::render
        babylon::font
        babylon::image
        babylon_doctest
        $<IF:$<TARGET_EXISTS:SDL3::SDL3-static>,SDL3::SDL3-static,SDL3::SDL3>
        m
    )
endif()

set_target_properties(Jones3DSetupWizardTests PROPERTIES
    FOLDER "Tests/Jones3D"
    LINKER_LANGUAGE CXX
)

add_test(NAME Jones3D.SetupWizard COMMAND Jones3DSetupWizardTests)
set_tests_properties(Jones3D.SetupWizard PROPERTIES
    LABELS "unit;Jones3D"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    TIMEOUT 120
)

# The GOG installer driver is driven by babylon::process::NullProcess, so its test needs no
# installer, innoextract program or window.
add_executable(Jones3DGogInstallerTests
    JonesGogInstallerTest.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesGogInstaller.cpp"
)

target_include_directories(Jones3DGogInstallerTests PRIVATE
    "${JONES3D_UI_TEST_ROOT}"
)

target_link_libraries(Jones3DGogInstallerTests PRIVATE
    babylon::process
    babylon_doctest
)

set_target_properties(Jones3DGogInstallerTests PROPERTIES
    FOLDER "Tests/Jones3D"
    LINKER_LANGUAGE CXX
)

add_test(NAME Jones3D.GogInstaller COMMAND Jones3DGogInstallerTests)
set_tests_properties(Jones3D.GogInstaller PROPERTIES
    LABELS "unit;Jones3D"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    TIMEOUT 120
)

# Added: the Babylon weapon wheel input reader's Q and mouse reporting across simulation ticks.
# The test supplies the shared event pump and game focus stubs, so only the reader and a real
# InputState are exercised.
add_executable(JonesWeaponWheelInputTests
    JonesWeaponWheelInputTest.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesWeaponWheelInput.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesKeyboardControl.cpp"
)
target_include_directories(JonesWeaponWheelInputTests PRIVATE
    "${JONES3D_UI_TEST_ROOT}"
)
target_compile_definitions(JonesWeaponWheelInputTests PRIVATE J3D_TEST)

target_link_libraries(JonesWeaponWheelInputTests PRIVATE
    Libs
    babylon::input
    babylon_doctest_main
)
set_target_properties(JonesWeaponWheelInputTests PROPERTIES
    FOLDER "Tests/Jones3D"
    LINKER_LANGUAGE CXX
)

add_test(NAME Jones3D.WeaponWheelInput COMMAND JonesWeaponWheelInputTests)
set_tests_properties(Jones3D.WeaponWheelInput PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)

# Added: the Babylon new inventory row input reader across scripted InputState events.
add_executable(JonesItemRowDeviceInputTests
    JonesItemRowDeviceInputTest.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesItemRowDeviceInput.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../JonesKeyboardControl.cpp"
)
target_include_directories(JonesItemRowDeviceInputTests PRIVATE
    "${JONES3D_UI_TEST_ROOT}"
)
target_compile_definitions(JonesItemRowDeviceInputTests PRIVATE J3D_TEST)
target_link_libraries(JonesItemRowDeviceInputTests PRIVATE
    Libs
    babylon::input
    babylon::platform
    babylon_doctest_main
)
set_target_properties(JonesItemRowDeviceInputTests PROPERTIES
    FOLDER "Tests/Jones3D"
    LINKER_LANGUAGE CXX
)
add_test(NAME Jones3D.ItemRowDeviceInput COMMAND JonesItemRowDeviceInputTests)
set_tests_properties(Jones3D.ItemRowDeviceInput PROPERTIES
    LABELS "unit;Jones3D"
    TIMEOUT 60
)
