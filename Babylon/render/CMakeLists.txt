# SPDX-License-Identifier: MPL-2.0
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

babylon_add_module(render
    SOURCES src/CommandList.cpp src/Device.cpp src/DeviceChecks.cpp
        src/DeviceSubmit.cpp src/NullDevice.cpp
        backends/sdl/SdlGpuConvert.cpp backends/sdl/SdlGpuDevice.cpp
        backends/sdl/SdlGpuDeviceLoss.cpp backends/sdl/SdlGpuSubmit.cpp
        backends/sdl/SdlGpuUploadBatch.cpp
    DEPS log platform
    LIBS ${BABYLON_SDL3_TARGET})
babylon_add_module_tests(render
    DEPS log platform
    SOURCES tests/RenderContractTest.cpp tests/TextureContractTest.cpp
        tests/BufferContractTest.cpp tests/PassContractTest.cpp
        tests/NullDeviceTest.cpp tests/PipelineDescTest.cpp
        tests/DeviceLossTest.cpp tests/UploadContractTest.cpp
        backends/sdl/tests/DeviceLossMessageTest.cpp
        backends/sdl/tests/SdlGpuDeviceTest.cpp)
if (TARGET babylon_render_tests)
    # SDL GPU starts SDL's video subsystem; the offscreen driver needs no
    # display and still offers Vulkan surfaces (VK_EXT_headless_surface), so
    # the windowed path runs too. Without a GPU driver the SDL cases are
    # reported as skipped. macOS has no offscreen driver (see platform).
    set_tests_properties(babylon.render PROPERTIES
        ENVIRONMENT "SDL_VIDEO_DRIVER=$<IF:$<PLATFORM_ID:Darwin>,dummy,offscreen>")
    # KeepGpuDriverLoaded.h calls SDL directly.
    target_link_libraries(babylon_render_tests PRIVATE ${BABYLON_SDL3_TARGET})

    # Draws with compiled shaders; left out with BABYLON_BUILD_SHADERS=OFF.
    if (BABYLON_BUILD_SHADERS)
        babylon_add_shaders(babylon_render_tests
            NAMESPACE babylon::render::test::shaders
            SOURCES tests/shaders/color.vert.hlsl tests/shaders/color.frag.hlsl
                tests/shaders/textured.vert.hlsl tests/shaders/textured.frag.hlsl
                tests/shaders/twotargets.frag.hlsl tests/shaders/storage.frag.hlsl
                tests/shaders/shadowcast.vert.hlsl tests/shaders/shadowcast.frag.hlsl
                tests/shaders/shadowreceive.frag.hlsl
                tests/shaders/storage3.frag.hlsl)
        target_sources(babylon_render_tests PRIVATE tests/ShaderDescTest.cpp
            tests/ShaderDrawTest.cpp tests/ShadowDrawTest.cpp
            tests/UnfilledSlotTest.cpp tests/ManyBindingsTest.cpp)

        # Puts failing Vulkan functions between the static SDL and the driver;
        # GNU ld and lld only. The tests of the lost device replace the same SDL
        # function as FaultyVulkanDriver.cpp, so they are a program of their own.
        get_property(sdl3_source GLOBAL PROPERTY BABYLON_SDL3_SOURCE_DIR)
        if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND sdl3_source)
            target_sources(babylon_render_tests PRIVATE
                backends/sdl/tests/FaultyVulkanDriver.cpp
                backends/sdl/tests/VulkanDescriptorFailureTest.cpp
                backends/sdl/tests/VulkanUniformBufferFailureTest.cpp
                backends/sdl/tests/VulkanUploadBatchTest.cpp)
            target_link_options(babylon_render_tests PRIVATE
                "LINKER:--wrap=SDL_LoadFunction_REAL")

            add_executable(babylon_render_loss_tests
                backends/sdl/tests/VulkanDeviceLossTest.cpp)
            target_link_libraries(babylon_render_loss_tests PRIVATE babylon_render
                babylon_log babylon_platform babylon_doctest_main ${BABYLON_SDL3_TARGET})
            target_link_options(babylon_render_loss_tests PRIVATE
                "LINKER:--wrap=SDL_LoadFunction_REAL")
            babylon_add_shaders(babylon_render_loss_tests
                NAMESPACE babylon::render::test::shaders
                SOURCES tests/shaders/color.vert.hlsl tests/shaders/color.frag.hlsl)
            set_target_properties(babylon_render_loss_tests PROPERTIES
                CXX_EXTENSIONS OFF
                FOLDER Babylon)
            _babylon_target_settings(babylon_render_loss_tests)
            add_test(NAME babylon.render.loss COMMAND babylon_render_loss_tests)
            # Sanitizer builds don't look for leaks here: a lost device is left
            # to the end of the process with all it owns, on purpose.
            set_tests_properties(babylon.render.loss PROPERTIES
                LABELS "babylon;unit"
                ENVIRONMENT "SDL_VIDEO_DRIVER=offscreen;ASAN_OPTIONS=detect_leaks=0")
        endif()
    endif()
endif()
