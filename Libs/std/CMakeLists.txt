project(std C CXX)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS *.c)
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS *.h)

list(FILTER SOURCES EXCLUDE REGEX ".*/Tests/.*")
list(FILTER HEADERS EXCLUDE REGEX ".*/Tests/.*")

# Added: the replay tool's main() lives under Tools/ and is built as its own executable below, not
# as part of the std library.
list(FILTER SOURCES EXCLUDE REGEX ".*/Tools/.*")
list(FILTER HEADERS EXCLUDE REGEX ".*/Tools/.*")

# Altered: the Win95 backend tree (DX6/DX9 device code, Windows console/comm services and the
# Win32-specific files) went with the Win32/DirectX game (ADR-0011); the Null backend is the only
# one left. stdGob.c is built here: its memory-mapped-file branch, which is dead because the
# streamed path is always chosen, is the only part guarded out for non-Windows.

# Added: the Babylon column is the Null column with the stdPlatform time functions, the host file
# services and the simulation cvar seam moved onto Babylon. Drop the Null time file, the stdFile CRT
# wrappers, the Posix file utilities, the Null device read of stdControl and the fixed simulation
# cvar table, and compile the adapters in their place; the .cpp files are never globbed (the GLOB
# above is .c only), so they are added explicitly.
if (J3D_PLATFORM_BABYLON)
    list(FILTER SOURCES EXCLUDE REGEX "stdPlatformTimeNull\\.c$")
    list(FILTER SOURCES EXCLUDE REGEX "/General/stdFile\\.c$")
    list(FILTER SOURCES EXCLUDE REGEX "/Null/stdFileUtilPosix\\.c$")
    list(FILTER SOURCES EXCLUDE REGEX "/Null/stdControlDevicesNull\\.c$")
    list(FILTER SOURCES EXCLUDE REGEX "/Null/stdCvarNull\\.c$")
    # Added: std3D draws on the Babylon render device (M6.6), through the frame owner stdRenderBabylon.
    list(FILTER SOURCES EXCLUDE REGEX "/Null/std3DNull\\.c$")
    # Added: stdDisplay presents on the same device and owns the frame (M6.7).
    list(FILTER SOURCES EXCLUDE REGEX "/Null/stdDisplayNull\\.c$")
    # Added: the run log writes its file in this column only.
    list(FILTER SOURCES EXCLUDE REGEX "/Null/stdRunLogNull\\.c$")
    list(APPEND SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdBabylonCvars.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdBabylonEvents.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdBabylonMouseCapture.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdBabylonLogSink.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdBabylonTour.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRunLogBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRunLogFile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRunLogInfo.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRunLogRedact.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRunLogRepeats.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRunLogWriter.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdPlatformTimeBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdBabylonPath.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdFileBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdFileUtilBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdControlDevicesBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdCvarBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonBloom.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonFullscreenPass.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonSkyLight.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonCameraFx.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonColorGrading.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonContactShadows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonDepthOfField.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonHud.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonLensFlare.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonLevelShadows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonLightShadows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonTorchShadows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonLightShafts.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonMotionBlur.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonOutput.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonPresent.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonProjection.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonResample.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonSharpening.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonSmaa.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonSsao.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonToneMap.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonShadows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonShadowMask.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderBabylonWaterRipples.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdRenderReplayBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonCamera.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonDraw.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonShadowCasters.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonShadowEmitters.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonFormats.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonLightShadows.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonLighting.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonLightShadowSlots.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonSamplers.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonScene.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonHudRead.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/std3DBabylonTextures.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdDisplayBabylon.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdDisplayBabylonBackBuffer.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdDisplayBabylonFlightRecorder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdDisplayBabylonFramePacing.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdDisplayBabylonModes.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdDisplayBabylonScreenshot.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/stdDisplayBabylonVBuffer.cpp"
    )

    # Added: the shaders of the Babylon render adapter, compiled at build time (ADR-0022) into their own
    # library with a public header, so the adapter's test executables, which compile the adapter sources
    # themselves, link and include the same code.
    add_library(stdBabylonShaders STATIC)
    target_link_libraries(stdBabylonShaders PUBLIC babylon::render)
    # Added: M11.4. The point-shadow variant of the lit fragment shader is a wrapper that defines
    # STD3D_LIGHT_SHADOWS and includes std3d_lit.frag.hlsl. babylon_add_shaders() compiles one
    # self-contained file (its cache key and custom command see only that file), so the wrapper is
    # expanded here into a generated source and both files are configure dependencies.
    set(STD3D_LIT_SHADOW_SOURCE "${CMAKE_CURRENT_BINARY_DIR}/Babylon/Shaders/std3d_lit_shadow.frag.hlsl")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Babylon/Shaders")
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_lit_shadow.frag.hlsl" STD3D_LIT_SHADOW_WRAPPER)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_lit.frag.hlsl" STD3D_LIT_SHADOW_BASE)
    string(REPLACE "#include \"std3d_lit.frag.hlsl\"" "${STD3D_LIT_SHADOW_BASE}" STD3D_LIT_SHADOW_EXPANDED "${STD3D_LIT_SHADOW_WRAPPER}")
    set(STD3D_LIT_SHADOW_EXISTING "")
    if (EXISTS "${STD3D_LIT_SHADOW_SOURCE}")
        file(READ "${STD3D_LIT_SHADOW_SOURCE}" STD3D_LIT_SHADOW_EXISTING)
    endif()
    if (NOT STD3D_LIT_SHADOW_EXISTING STREQUAL STD3D_LIT_SHADOW_EXPANDED)
        file(WRITE "${STD3D_LIT_SHADOW_SOURCE}" "${STD3D_LIT_SHADOW_EXPANDED}")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_lit_shadow.frag.hlsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_lit.frag.hlsl")
    babylon_add_shaders(stdBabylonShaders
        NAMESPACE stdBabylon::shaders
        PUBLIC_HEADER
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/present.vert.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/present.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/tonemap.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d.vert.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_wireframe.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_lit.vert.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_lit.frag.hlsl"
            "${STD3D_LIT_SHADOW_SOURCE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/std3d_shadow_mask.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/smaa_edge.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/smaa_weights.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/smaa_blend.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/cas.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/bloom_prefilter.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/bloom_downsample.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/bloom_upsample.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/bloom_composite.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/dof_gather.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/dof_composite.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/lightshaft_mask.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/lightshaft_reduce.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/lightshaft_strength.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/lightshaft_blur.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/lightshaft_composite.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/water_ripples.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/ssao.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/ssao_blur.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/ssao_composite.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/motion_blur.frag.hlsl"
            "${CMAKE_CURRENT_SOURCE_DIR}/Babylon/Shaders/lens_flare.frag.hlsl"
    )
    set_target_properties(stdBabylonShaders PROPERTIES FOLDER "Libs")
endif()

# Make project target
add_library(${PROJECT_NAME} STATIC ${SOURCES} ${HEADERS})

# Add global includes
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Added: The Null platform provides its own replacement backend types header here.
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Null)

# Link libraries
target_link_libraries(${PROJECT_NAME} PUBLIC
    j3dcore
)

# Added: the Babylon column's adapters run on the Babylon clock, file system, platform event queue,
# input state and cvar registry.
if (J3D_PLATFORM_BABYLON)
    target_link_libraries(${PROJECT_NAME} PUBLIC
        babylon::time
        babylon::files
        babylon::log
        babylon::platform
        babylon::input
        babylon::cvars
        babylon::render
        babylon::postfx
        babylon::shadow
        stdBabylonShaders
    )

    # Added: lets the shared stdControlNull.c know that the Babylon device adapter supplies the
    # joystick enumeration and needs its mouse axes registered at startup.
    target_compile_definitions(${PROJECT_NAME} PRIVATE STDCONTROL_BABYLON_DEVICES=1)
endif()

# Added: the Null platform links no DirectX backend, but stdJSON.c still needs jansson.
target_link_libraries(${PROJECT_NAME} PUBLIC
    jansson::jansson
)

# Added: the render capture replay tool. The Null column runs the C entry as it is; the Babylon column
# wraps it in a C++ entry that installs the adapter context with a Null render device first, so a
# capture replays into the Babylon std3D (M6.6).
if (NOT J3D_PLATFORM_BABYLON)
    add_executable(Jones3D-replay Tools/stdRenderReplayMain.c)
else()
    add_executable(Jones3D-replay Tools/stdRenderReplayMain.c Babylon/stdRenderReplayBabylonMain.cpp)
    set_property(SOURCE Tools/stdRenderReplayMain.c APPEND PROPERTY COMPILE_DEFINITIONS
        "STDRENDERREPLAYMAIN_ENTRY=stdRenderReplayMain_Run")
    set_target_properties(Jones3D-replay PROPERTIES LINKER_LANGUAGE CXX)
endif()

target_link_libraries(Jones3D-replay PRIVATE
    ${PROJECT_NAME}
    j3dcore
)

if (UNIX)
    target_link_libraries(Jones3D-replay PRIVATE m)
endif()

set_target_properties(Jones3D-replay PROPERTIES
    FOLDER "Tools"
)

# Organize source files in Visual Studio
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SOURCES} ${HEADERS})

if (JONES3D_BUILD_TESTS)
    add_subdirectory(Tests)
endif()

# Added: the Babylon column's adapter test suite lives next to the adapter it covers.
if (JONES3D_BUILD_TESTS AND J3D_PLATFORM_BABYLON)
    add_subdirectory(Babylon/Tests)
endif()
