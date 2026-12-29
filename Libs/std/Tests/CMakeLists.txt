set(STD_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(STD_GENERAL_SOURCE_DIR "${STD_SOURCE_DIR}/General")
set(STD_GENERAL_TEST_DIR "${STD_GENERAL_SOURCE_DIR}/Tests")

set(STD_TEST_SUPPORT_SOURCES
    stdTestRunner.c
    stdGeneralTest.c
)

set(STD_GENERAL_TEST_SOURCES
    "${STD_GENERAL_TEST_DIR}/stdTest.c"
    "${STD_GENERAL_TEST_DIR}/stdMemoryTest.c"
    "${STD_GENERAL_TEST_DIR}/stdMathTest.c"
    "${STD_GENERAL_TEST_DIR}/stdUtilTest.c"
    "${STD_GENERAL_TEST_DIR}/stdHashtblTest.c"
    "${STD_GENERAL_TEST_DIR}/stdFnamesTest.c"
    "${STD_GENERAL_TEST_DIR}/stdLinkListTest.c"
    "${STD_GENERAL_TEST_DIR}/stdEffectTest.c"
    "${STD_GENERAL_TEST_DIR}/stdColorTest.c"
    "${STD_GENERAL_TEST_DIR}/stdCircBufTest.c"
    "${STD_GENERAL_TEST_DIR}/stdConffileTest.c"
    "${STD_GENERAL_TEST_DIR}/stdConfigTest.c"
    "${STD_GENERAL_TEST_DIR}/stdRenderCaptureTest.c"
    "${STD_GENERAL_TEST_DIR}/stdFileUtilTest.c"
    "${STD_GENERAL_TEST_DIR}/stdJSONTest.c"
    "${STD_GENERAL_TEST_DIR}/stdStrTableTest.c"
    "${STD_GENERAL_TEST_DIR}/stdUserDirTest.c"
    # Added: the suites of surviving code that only the Win32/DirectX build ran (M6.3f): stdGob.c and
    # stdPlatform.c, and the header contracts of std3D, stdDisplay, stdControl, stdComm and stdWin95,
    # restored from std/Win95/Tests against the Null backends below.
    "${STD_GENERAL_TEST_DIR}/stdGobTest.c"
    "${STD_GENERAL_TEST_DIR}/stdPlatformTest.c"
    "${STD_GENERAL_TEST_DIR}/std3DTest.c"
    "${STD_GENERAL_TEST_DIR}/stdDisplayTest.c"
    "${STD_GENERAL_TEST_DIR}/stdControlTest.c"
    "${STD_GENERAL_TEST_DIR}/stdCommTest.c"
    "${STD_GENERAL_TEST_DIR}/stdWin95Test.c"
)

set(STD_GENERAL_TESTED_SOURCES
    "${STD_GENERAL_SOURCE_DIR}/std.c"
    "${STD_GENERAL_SOURCE_DIR}/stdFile.c"
    "${STD_GENERAL_SOURCE_DIR}/stdBmp.c"
    "${STD_GENERAL_SOURCE_DIR}/stdConffile.c"
    "${STD_GENERAL_SOURCE_DIR}/stdConfig.c"
    "${STD_GENERAL_SOURCE_DIR}/stdFileUtil.c"
    "${STD_GENERAL_SOURCE_DIR}/stdJSON.c"
    "${STD_GENERAL_SOURCE_DIR}/stdMath.c"
    "${STD_GENERAL_SOURCE_DIR}/stdMemory.c"
    "${STD_GENERAL_SOURCE_DIR}/stdPlatform.c"
    "${STD_GENERAL_SOURCE_DIR}/stdStrTable.c"
    "${STD_GENERAL_SOURCE_DIR}/stdUserDir.c"
    "${STD_GENERAL_SOURCE_DIR}/stdUtil.c"
    "${STD_GENERAL_SOURCE_DIR}/stdHashtbl.c"
    "${STD_GENERAL_SOURCE_DIR}/stdFnames.c"
    "${STD_GENERAL_SOURCE_DIR}/stdGob.c"
    "${STD_GENERAL_SOURCE_DIR}/stdLinkList.c"
    "${STD_GENERAL_SOURCE_DIR}/stdEffect.c"
    "${STD_GENERAL_SOURCE_DIR}/stdColor.c"
    "${STD_GENERAL_SOURCE_DIR}/stdCircBuf.c"
    "${STD_GENERAL_SOURCE_DIR}/stdRenderCapture.c"
)

# Added: The Null platform runs only the portable std/General suites. stdConsoleNull.c is not listed:
# stdGeneralTest.c provides the stdConsole_WriteConsole stub the way it does on Windows.
# stdCvarNull.c is the Null column's simulation cvar seam, covered by stdCvarNullTest.c below; the
# Babylon column covers its replacement, stdCvarBabylon.cpp, in stdBabylonTests.
set(STD_NULL_TESTED_SOURCES
    "${STD_SOURCE_DIR}/Null/stdFileUtilPosix.c"
    "${STD_SOURCE_DIR}/Null/stdPlatformNull.c"
    "${STD_SOURCE_DIR}/Null/stdPlatformTimeNull.c"
    "${STD_SOURCE_DIR}/Null/stdCvarNull.c"
    # Added: the renderer forwarding layer and the Null backends it forwards to, tested by
    # stdRenderCaptureForwardTest.c (the std tests only link the files they compile here).
    "${STD_SOURCE_DIR}/Null/std3DNull.c"
    "${STD_SOURCE_DIR}/Null/stdDisplayNull.c"
    "${STD_GENERAL_SOURCE_DIR}/std3DCapture.c"
    "${STD_GENERAL_SOURCE_DIR}/stdDisplayCapture.c"
    # Added: the replay library calls the public renderer functions above.
    "${STD_GENERAL_SOURCE_DIR}/stdRenderReplay.c"
    # Added: the Null backends of stdControl (with the Null column's scripted device side), stdComm and
    # stdWin95, tested by stdControlTest.c, stdCommTest.c and stdWin95Test.c. The Babylon column links
    # the same stdControlNull.c in the game, with its own device side.
    "${STD_SOURCE_DIR}/Null/stdControlNull.c"
    "${STD_SOURCE_DIR}/Null/stdControlDevicesNull.c"
    "${STD_SOURCE_DIR}/Null/stdCommNull.c"
    "${STD_SOURCE_DIR}/Null/stdWin95Null.c"
)

# Altered: every std/General test is listed above except stdBmpTest.c: stdBmp_WriteVBuffer and
# stdBmp_Load lived in the Win32 backend (std/Win95/stdBmpWin32.c) and went with it (ADR-0011), so it
# tests nothing that is still built. stdPlatformTest.c lost its Windows-only cases (stack frame
# probes, minidumps, the CreateProcessA death child) and covers the shared stdPlatform.c and the Null
# platform layer. stdCvarNullTest.c covers the Null column's simulation cvar seam.
list(APPEND STD_GENERAL_TEST_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/stdCvarNullTest.c"
    # Added: the renderer forwarding layer records through the Null backend.
    "${CMAKE_CURRENT_SOURCE_DIR}/stdRenderCaptureForwardTest.c"
    # Added: the replay reads those captures back through the same Null forwarders.
    "${CMAKE_CURRENT_SOURCE_DIR}/stdRenderReplayTest.c"
    # Added: stdControl's axis hold for the weapon wheel's left-stick movement.
    "${CMAKE_CURRENT_SOURCE_DIR}/stdControlHoldTest.c"
)
set(STD_TESTED_SOURCES ${STD_GENERAL_TESTED_SOURCES} ${STD_NULL_TESTED_SOURCES})

# Added: the Babylon column on Windows skips stdTests: it is the Null column's suite over the POSIX file
# utilities (Null/stdFileUtilPosix.c: dirent, fnmatch), which Windows does not build. The same
# std/General suites run there through the Babylon files adapter as std.OnBabylon below.
if (NOT WIN32)
add_executable(stdTests
    ${STD_TEST_SUPPORT_SOURCES}
    ${STD_GENERAL_TEST_SOURCES}
    ${STD_TESTED_SOURCES}
)

target_compile_definitions(stdTests PRIVATE
    J3D_TEST
    STD_GENERAL_TEST_TV_DIR="${STD_GENERAL_TEST_DIR}/tv"
)

target_include_directories(stdTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Added: The Null platform compiles its own stdPlatformNull.c/stdFileUtilPosix.c, whose
# stdBackendTypes.h lives here.
target_include_directories(stdTests PRIVATE
    "${STD_SOURCE_DIR}/Null"
)

target_link_libraries(stdTests PRIVATE
    j3dcore
    j3dTestSupport
    jansson::jansson
)

set_target_properties(stdTests PROPERTIES
    FOLDER "Tests/Libs/std"
)

source_group("Test Support" FILES ${STD_TEST_SUPPORT_SOURCES})
source_group("Tests" FILES ${STD_GENERAL_TEST_SOURCES})
source_group("Tested Sources" FILES ${STD_TESTED_SOURCES})

add_test(NAME std COMMAND stdTests)
set_tests_properties(std PROPERTIES
    LABELS "unit;std"
)
endif()

# Added: the same suites once more through the Babylon files adapter: the Null platform's file
# sources General/stdFile.c and Null/stdFileUtilPosix.c are replaced by the adapter files and the
# adapter context, and a C++ entry installs the context and calls stdTestRunner.c's renamed entry.
# Only the Babylon column builds it.
if (J3D_PLATFORM_BABYLON)
    set(STD_BABYLON_SOURCE_DIR "${STD_SOURCE_DIR}/Babylon")

    set(STD_BABYLON_TESTED_SOURCES ${STD_TESTED_SOURCES})
    list(REMOVE_ITEM STD_BABYLON_TESTED_SOURCES
        "${STD_GENERAL_SOURCE_DIR}/stdFile.c"
        "${STD_SOURCE_DIR}/Null/stdFileUtilPosix.c"
    )
    list(APPEND STD_BABYLON_TESTED_SOURCES
        "${STD_BABYLON_SOURCE_DIR}/stdBabylon.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdBabylonCvars.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdBabylonPath.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdFileBabylon.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdFileUtilBabylon.cpp"
    )
    # Added: on Windows the Null time file (clock_gettime, nanosleep) does not build; the suites run
    # on the Babylon clock adapter there, which the game's Babylon column links everywhere.
    if (WIN32)
        list(REMOVE_ITEM STD_BABYLON_TESTED_SOURCES "${STD_SOURCE_DIR}/Null/stdPlatformTimeNull.c")
        list(APPEND STD_BABYLON_TESTED_SOURCES "${STD_BABYLON_SOURCE_DIR}/stdPlatformTimeBabylon.cpp")
    endif()

    add_executable(stdTestsBabylon
        stdTestRunner.c
        stdGeneralTest.c
        ${STD_GENERAL_TEST_SOURCES}
        ${STD_BABYLON_TESTED_SOURCES}
        "${STD_BABYLON_SOURCE_DIR}/Tests/stdBabylonTestMain.cpp"
    )

    # Added: stdTestRunner.c is shared with stdTests, and the source-level entry rename in
    # std_use_babylon_test_main would rename that executable's main too; this target therefore
    # renames the entry with a target definition. Everything else matches what the function does.
    target_compile_definitions(stdTestsBabylon PRIVATE
        J3D_TEST
        J3D_TEST_RUNNER_ENTRY=j3dTestRunner_Main
        STD_GENERAL_TEST_TV_DIR="${STD_GENERAL_TEST_DIR}/tv"
    )

    # The test sources include <std/...> (via Libs through j3dcore), the Null backend types and
    # the adapter headers next to the tested sources.
    target_include_directories(stdTestsBabylon PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${STD_SOURCE_DIR}/Null"
    )

    target_link_libraries(stdTestsBabylon PRIVATE
        j3dcore
        j3dTestSupport
        jansson::jansson
        babylon::time
        babylon::files
        babylon::platform
        babylon::cvars
        babylon::audio
        babylon::render
    )

    set_target_properties(stdTestsBabylon PROPERTIES
        FOLDER "Tests/Libs/std"
        LINKER_LANGUAGE CXX
    )

    source_group("Tested Sources" FILES ${STD_BABYLON_TESTED_SOURCES})

    # Run in a private working directory: the suites create their temporary files and directories
    # relative to it, and the std suite does the same next door.
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/OnBabylon")
    add_test(NAME std.OnBabylon COMMAND stdTestsBabylon)
    set_tests_properties(std.OnBabylon PROPERTIES
        LABELS "std;unit"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/OnBabylon"
    )

    # Added: the Babylon std3D and stdDisplay backends and their frame owner (M6.6, M6.7), tested
    # through the public std3D_ and stdDisplay_ functions on the Babylon render devices: the sources of
    # stdTestsBabylon with std3DBabylon.cpp and stdDisplayBabylon.cpp in place of std3DNull.c and
    # stdDisplayNull.c. stdRenderReplayTest.c runs here once more, replaying into those backends. The
    # suite's own main installs the adapter context (std3DBabylonTest.cpp).
    set(STD3D_BABYLON_TESTED_SOURCES ${STD_BABYLON_TESTED_SOURCES})
    list(REMOVE_ITEM STD3D_BABYLON_TESTED_SOURCES
        "${STD_SOURCE_DIR}/Null/std3DNull.c"
        "${STD_SOURCE_DIR}/Null/stdDisplayNull.c"
    )
    list(APPEND STD3D_BABYLON_TESTED_SOURCES
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylon.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonBloom.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonFullscreenPass.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonSkyLight.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonCameraFx.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonColorGrading.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonContactShadows.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonDepthOfField.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonHud.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonLensFlare.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonLevelShadows.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonLightShadows.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonTorchShadows.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonLightShafts.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonMotionBlur.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonOutput.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonPresent.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonProjection.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonResample.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonSharpening.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonSmaa.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonSsao.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonToneMap.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonShadows.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonShadowMask.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderBabylonWaterRipples.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdRenderReplayBabylon.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylon.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonCamera.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonDraw.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonShadowCasters.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonShadowEmitters.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonFormats.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonLightShadows.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonLighting.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonLightShadowSlots.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonSamplers.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonScene.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonHudRead.cpp"
        "${STD_BABYLON_SOURCE_DIR}/std3DBabylonTextures.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdDisplayBabylon.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdDisplayBabylonBackBuffer.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdDisplayBabylonFlightRecorder.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdDisplayBabylonFramePacing.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdDisplayBabylonModes.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdDisplayBabylonScreenshot.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdDisplayBabylonVBuffer.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdBabylonTour.cpp"
        # Added: the display's Shift+F12 trigger reads the shared key state this pump owns.
        "${STD_BABYLON_SOURCE_DIR}/stdBabylonEvents.cpp"
        "${STD_BABYLON_SOURCE_DIR}/stdBabylonMouseCapture.cpp"
    )

    add_executable(std3DBabylonTests
        stdGeneralTest.c
        stdRenderReplayTest.c
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonTestEffect.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonTestEffect.h"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonTestSupport.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonTestSupport.h"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonDrawTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonPostTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/stdRenderBabylonOptionTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuRunner.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuToneMapTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuHudReadTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuEffectsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuContactShadowTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuShadowTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonLightShadowsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonLightShadowsWiringTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/stdRenderBabylonTorchShadowsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonLevelShadowsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonStageResourcesTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonShadowCastersTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonLightShadowSlotsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuSsaoMotionTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuShaftsFlareTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuCameraFxTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuMotionFocusTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuOcclusionTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuParityTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuShadowStagesTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuWaterShiftTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonGpuWaterTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonHdrEffectsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonOutputEffectsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonOutputPipelinesTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonOutputSceneTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonOutputTestSupport.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonOutputTestSupport.h"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonPresentPathTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonShadowEffectsTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonSkyLightTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonSwapchainDevice.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonSwapchainDevice.h"
        "${STD_BABYLON_SOURCE_DIR}/Tests/stdDisplayBabylonTest.cpp"
        "${STD_BABYLON_SOURCE_DIR}/Tests/std3DBabylonFlightRecorderTest.cpp"
        ${STD3D_BABYLON_TESTED_SOURCES}
    )

    # STDRENDERREPLAYTEST_VBUFFERFILL_OK: stdDisplayDX9.c's VBufferFill answer for a filled
    # software VBuffer, which stdDisplayBabylon.cpp keeps (stdDisplayNull.c answers 0).
    target_compile_definitions(std3DBabylonTests PRIVATE
        J3D_TEST
        STD_GENERAL_TEST_TV_DIR="${STD_GENERAL_TEST_DIR}/tv"
        STDRENDERREPLAYTEST_VBUFFERFILL_OK=1
        # Added: keep Unity's malloc/free macros out of C++: inline STL code compiled here would share
        # one COMDAT with production and free CRT memory through unity_free, corrupting the heap in Release.
        $<$<COMPILE_LANGUAGE:CXX>:UNITY_FIXTURE_NO_EXTRAS>
    )

    target_include_directories(std3DBabylonTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${STD_SOURCE_DIR}/Null"
    )

    target_link_libraries(std3DBabylonTests PRIVATE
        j3dcore
        j3dTestSupport
        jansson::jansson
        babylon::time
        babylon::files
        babylon::platform
        babylon::input
        babylon::cvars
        babylon::render
        babylon::postfx
        babylon::shadow
        babylon::log
        stdBabylonShaders
        # Added: the tests read BABYLON_REQUIRE_GPU through SDL_getenv. Babylon links SDL privately, so
        # its headers come from the SDL target itself (static when Babylon fetched SDL).
        $<IF:$<TARGET_EXISTS:SDL3::SDL3-static>,SDL3::SDL3-static,SDL3::SDL3>
    )

    set_target_properties(std3DBabylonTests PROPERTIES
        FOLDER "Tests/Libs/std"
        LINKER_LANGUAGE CXX
    )

    # Added: the post-processing passes the tests add to stdRenderBabylon's chain (M6.9a).
    babylon_add_shaders(std3DBabylonTests
        NAMESPACE std3DBabylonTest::shaders
        SOURCES
            "${STD_BABYLON_SOURCE_DIR}/Tests/Shaders/post_invert.frag.hlsl"
            "${STD_BABYLON_SOURCE_DIR}/Tests/Shaders/post_normal.frag.hlsl"
            "${STD_BABYLON_SOURCE_DIR}/Tests/Shaders/post_double.frag.hlsl"
    )

    source_group("Tested Sources" FILES ${STD3D_BABYLON_TESTED_SOURCES})

    # The SDL GPU cases need SDL's video subsystem: the offscreen driver needs no display and still
    # offers Vulkan surfaces for the windowed case, as in Babylon's render tests. Without a GPU those
    # cases are ignored, unless BABYLON_REQUIRE_GPU=1.
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/std3DOnBabylon")
    add_test(NAME std.std3DOnBabylon COMMAND std3DBabylonTests)
    set_tests_properties(std.std3DOnBabylon PROPERTIES
        LABELS "std;unit"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/std3DOnBabylon"
        ENVIRONMENT "SDL_VIDEO_DRIVER=$<IF:$<PLATFORM_ID:Darwin>,dummy,offscreen>"
    )
    # Unity runs only the tests its group runners name, so a forgotten entry would go unnoticed.
    add_test(NAME std.BabylonTestsRegistered
        COMMAND "${CMAKE_COMMAND}" "-DTEST_DIR=${STD_BABYLON_SOURCE_DIR}/Tests"
            -P "${STD_BABYLON_SOURCE_DIR}/Tests/CheckTestsRegistered.cmake"
    )
    set_tests_properties(std.BabylonTestsRegistered PROPERTIES
        LABELS "std;unit"
    )
    # Added: keep the Vulkan driver loaded under ASan so the device teardown is not a false leak.
    jones3d_sanitize_preload_gpu_driver(std.std3DOnBabylon)
endif()
