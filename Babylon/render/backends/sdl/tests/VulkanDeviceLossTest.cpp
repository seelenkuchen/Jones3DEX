// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The graphics card goes away: Vulkan functions answer VK_ERROR_DEVICE_LOST.
// The device has to notice it wherever it shows first, and from then on leave
// the driver alone, because every wait could be one for ever. Linux with the
// fetched, static SDL only: the linker sends SDL's calls of
// SDL_LoadFunction_REAL to __wrap_SDL_LoadFunction_REAL below
// (render/CMakeLists.txt), which puts these versions of the functions between
// SDL and the driver.
//
// A program of its own, because a lost device is never freed and because only
// one file of a program can define the wrapper.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>
#include <babylon/shaders/babylon_render_loss_tests.h>

#include <babylon/log/CaptureSink.h>
#include <babylon/log/Log.h>
#include <babylon/platform/Platform.h>
#include <babylon/platform/SdlPlatform.h>
#include <babylon/platform/Window.h>

#include "../../../tests/DeviceLossHelpers.h"
#include "GpuRequirement.h"
#include "KeepGpuDriverLoaded.h"

#include <doctest.h>

#include <SDL3/SDL_loadso.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

extern "C" SDL_FunctionPointer __real_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name);
extern "C" SDL_FunctionPointer __wrap_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name);

namespace
{
    using babylon::log::CaptureSink;
    using babylon::log::Level;
    using namespace babylon::render;
    using namespace babylon::render::test;

    static_assert(sizeof(void*) == 8, "Vulkan handles are pointers only on 64-bit systems");

    constexpr std::int32_t kOutOfDeviceMemory = -2;   // VK_ERROR_OUT_OF_DEVICE_MEMORY
    constexpr std::int32_t kDeviceLost = -4;          // VK_ERROR_DEVICE_LOST

    // The Vulkan functions that can be the first to report a loss.
    enum Function
    {
        QueueSubmit,
        QueuePresent,
        AcquireNextImage,
        WaitForFences,
        DeviceWaitIdle,
        AllocateMemory,
        CreateBuffer,
        CreateImage,
        CreateSampler,
        CreateShaderModule,
        CreateGraphicsPipelines,
        CreateSwapchain,
        BeginCommandBuffer,
        GetFenceStatus,
        kNumFunctions,
        kNoFunction = -1,
    };

    constexpr std::array<const char*, kNumFunctions> kNames = {
        "vkQueueSubmit", "vkQueuePresentKHR", "vkAcquireNextImageKHR", "vkWaitForFences",
        "vkDeviceWaitIdle", "vkAllocateMemory", "vkCreateBuffer", "vkCreateImage",
        "vkCreateSampler", "vkCreateShaderModule", "vkCreateGraphicsPipelines",
        "vkCreateSwapchainKHR", "vkBeginCommandBuffer", "vkGetFenceStatus",
    };

    struct Driver
    {
        // Set once and kept: SDL doesn't look them up again while a lost
        // device holds on to the library.
        SDL_FunctionPointer getInstanceProcAddr = nullptr;
        SDL_FunctionPointer getDeviceProcAddr = nullptr;
        std::array<SDL_FunctionPointer, kNumFunctions> functions{};

        // Which function finds the device lost, or runs out of memory once.
        Function losesIn = kNoFunction;
        Function failsIn = kNoFunction;
        bool lost = false;

        // Calls of the functions above, and those of them that wait.
        int calls = 0;
        int waits = 0;
    };
    Driver gDriver;

    void lose(Function function)
    {
        gDriver.losesIn = function;
    }

    // All arguments fit the integer registers, so one signature with as many
    // as the longest function has passes them on for all of them.
    using AnyFunction = std::int32_t (*)(void*, void*, void*, void*, void*, void*);

    template <Function function>
    std::int32_t replacement(void* a, void* b, void* c, void* d, void* e, void* f)
    {
        ++gDriver.calls;
        gDriver.waits += function == WaitForFences || function == DeviceWaitIdle
            || function == AcquireNextImage ? 1 : 0;
        if ( gDriver.losesIn == function )
        {
            gDriver.lost = true;
        }
        if ( gDriver.lost )
        {
            return kDeviceLost;
        }
        if ( gDriver.failsIn == function )
        {
            gDriver.failsIn = kNoFunction;
            return kOutOfDeviceMemory;
        }
        return reinterpret_cast<AnyFunction>(gDriver.functions[function])(a, b, c, d, e, f);
    }

    template <int function = 0>
    SDL_FunctionPointer replace(const char* name, SDL_FunctionPointer original)
    {
        if constexpr ( function < kNumFunctions )
        {
            if ( original != nullptr && std::strcmp(name, kNames[function]) == 0 )
            {
                gDriver.functions[function] = original;
                return reinterpret_cast<SDL_FunctionPointer>(
                    &replacement<static_cast<Function>(function)>);
            }
            return replace<function + 1>(name, original);
        }
        else
        {
            return original;
        }
    }

    using GetProcAddr = SDL_FunctionPointer (*)(void* parent, const char* name);

    SDL_FunctionPointer getDeviceProcAddr(void* device, const char* name)
    {
        return replace(name, reinterpret_cast<GetProcAddr>(gDriver.getDeviceProcAddr)(device, name));
    }

    SDL_FunctionPointer getInstanceProcAddr(void* instance, const char* name)
    {
        const SDL_FunctionPointer original =
            reinterpret_cast<GetProcAddr>(gDriver.getInstanceProcAddr)(instance, name);
        if ( original != nullptr && std::strcmp(name, "vkGetDeviceProcAddr") == 0 )
        {
            gDriver.getDeviceProcAddr = original;
            return reinterpret_cast<SDL_FunctionPointer>(&getDeviceProcAddr);
        }
        return original;
    }

    PipelineDesc colorPipeline()
    {
        PipelineDesc desc;
        desc.vertexShader = shaders::colorVert();
        desc.fragmentShader = shaders::colorFrag();
        desc.vertexLayout.bufferStrides = { 16 };
        desc.vertexLayout.attributes = {
            VertexAttribute{ 0, 0, VertexFormat::Float3, 0 },
            VertexAttribute{ 1, 0, VertexFormat::UByte4Norm, 12 },
        };
        desc.colorTargets = { ColorTargetDesc{ TextureFormat::Rgba8, {} } };
        return desc;
    }

    std::string joined(const CaptureSink& sink)
    {
        std::string text;
        for ( const auto& record : sink.records() )
        {
            text += record.message + "; ";
        }
        return text;
    }

    // The platform and the windows of lost devices stay to the end of the
    // process: after such a window is gone no other may be created
    // (SdlGpuDevice.h), and the next case creates one.
    babylon::platform::Platform* sharedPlatform()
    {
        static auto* const platform = babylon::platform::createSdlPlatform().release();
        return platform;
    }

    void keep(std::unique_ptr<babylon::platform::Window> window)
    {
        static auto* const kept = new std::vector<std::unique_ptr<babylon::platform::Window>>;
        kept->push_back(std::move(window));
    }

    // A device behind the functions above, with a window if asked for.
    struct Fixture
    {
        explicit Fixture(bool windowed)
        {
            keepGpuDriverLoaded();
            gDriver.losesIn = kNoFunction;
            gDriver.failsIn = kNoFunction;
            gDriver.lost = false;
            if ( windowed )
            {
                babylon::platform::Platform* const platform = sharedPlatform();
                REQUIRE(platform != nullptr);
                window = platform->createWindow({ "device loss", { 64, 64 }, false });
                REQUIRE(window != nullptr);
            }
            device = createSdlGpuDevice(window.get());
            if ( device == nullptr )
            {
                noGpuDevice("no GPU device: " + joined(sink));
                return;
            }
            // Else SDL found its functions another way and nothing is checked.
            for ( std::size_t i = 0; i < gDriver.functions.size(); ++i )
            {
                INFO(kNames[i]);
                REQUIRE(gDriver.functions[i] != nullptr);
            }
            REQUIRE_FALSE(device->isLost());
            sink.clear();
        }

        ~Fixture()
        {
            device.reset();
            keep(std::move(window));
        }

        // Submits a frame that clears the window; false when it is refused.
        bool present()
        {
            CommandList list = device->beginFrame();
            PassDesc pass;
            pass.colorTargets.push_back(ColorAttachment{});
            REQUIRE(list.beginPass(pass));
            REQUIRE(list.endPass());
            return device->submit(list);
        }

        // One error line with the driver's code, and nothing else.
        void checkOneError()
        {
            CHECK(device->isLost());
            CHECK(device->lossReason().find("VK_ERROR_DEVICE_LOST") != std::string::npos);
            INFO("captured log: " << joined(sink));
            REQUIRE(sink.records().size() == 1);
            CHECK(sink.records()[0].level == Level::Error);
            CHECK(sink.records()[0].message
                == "render: the graphics device was lost: " + device->lossReason());
            sink.clear();
        }

        // Everything goes on after the loss, up to the end of the device,
        // without a call to the driver and without a line in the log.
        void checkSilentEnd(const LossScene& scene)
        {
            gDriver.calls = 0;
            gDriver.waits = 0;
            checkLostDevice(*device, scene);
            if ( window != nullptr )
            {
                CHECK_FALSE(present());
            }
            device.reset();
            CHECK(gDriver.calls == 0);
            CHECK(gDriver.waits == 0);
            INFO("captured log: " << joined(sink));
            CHECK(sink.records().empty());
        }

        CaptureSink sink;
        std::unique_ptr<babylon::platform::Window> window;
        std::unique_ptr<Device> device;
    };

    struct Case
    {
        const char* name;
        Function losesIn;
        std::function<bool(Device&, const LossScene&)> fails;   // true: refused
    };

    const TextureDesc kLargeTexture{ 2048, 2048, 1, TextureFormat::Rgba8, TextureUsage::Sampled };
    const BufferDesc kLargeBuffer{ 100 << 20, BufferUsage::Vertex };   // always gets memory of its own
}

extern "C" SDL_FunctionPointer __wrap_SDL_LoadFunction_REAL(SDL_SharedObject* object, const char* name)
{
    const SDL_FunctionPointer original = __real_SDL_LoadFunction_REAL(object, name);
    if ( original != nullptr && std::strcmp(name, "vkGetInstanceProcAddr") == 0 )
    {
        gDriver.getInstanceProcAddr = original;
        return reinterpret_cast<SDL_FunctionPointer>(&getInstanceProcAddr);
    }
    return original;
}

TEST_CASE("Vulkan: the first call that finds the device lost is the last one to the driver")
{
    const std::vector<std::byte> texels(64);
    const Case cases[] = {
        { "submit, at the queue", QueueSubmit,
            [](Device&, const LossScene& scene) { return !scene.clear(); } },
        { "submit, starting the command buffer", BeginCommandBuffer,
            [](Device&, const LossScene& scene) { return !scene.clear(); } },
        // More than the uniform buffers that SDL makes with the device hold.
        { "submit, a uniform buffer", CreateBuffer,
            [](Device& device, const LossScene& scene)
            {
                const std::vector<std::byte> uniforms(kMaxUniformBytes);
                CommandList list = device.beginFrame();
                PassDesc pass;
                pass.colorTargets.push_back(ColorAttachment{ scene.texture(), 0, LoadOp::Clear,
                    StoreOp::Store, ClearColor{} });
                REQUIRE(list.beginPass(pass));
                for ( int i = 0; i < 1000; ++i )
                {
                    list.pushUniforms(ShaderStage::Vertex, 0, uniforms);
                }
                REQUIRE(list.endPass());
                return !device.submit(list);
            } },
        { "createTexture, its image", CreateImage,
            [](Device& device, const LossScene&) { return device.createTexture(kLargeTexture).isNull(); } },
        // Not here: a texture whose vkAllocateMemory fails. SDL 3.4.18 destroys
        // its image twice then, also when only the memory runs out.
        { "createBuffer", CreateBuffer,
            [](Device& device, const LossScene&)
            {
                return device.createBuffer(BufferDesc{ 1 << 20, BufferUsage::Vertex }).isNull();
            } },
        // SDL's text says only that it could not bind memory.
        { "createBuffer, its memory", AllocateMemory,
            [](Device& device, const LossScene&) { return device.createBuffer(kLargeBuffer).isNull(); } },
        // Uploads wait for whatever sends them, and that call finds the loss.
        { "submit, sending an upload", QueueSubmit,
            [&texels](Device& device, const LossScene& scene)
            {
                REQUIRE(device.uploadTexture(scene.texture(), 0, texels));
                return !scene.clear();
            } },
        { "submit, starting the uploads", BeginCommandBuffer,
            [&texels](Device& device, const LossScene& scene)
            {
                REQUIRE(device.uploadTexture(scene.texture(), 0, texels));
                return !scene.clear();
            } },
        { "readTexture, sending an upload", QueueSubmit,
            [&texels](Device& device, const LossScene& scene)
            {
                REQUIRE(device.uploadTexture(scene.texture(), 0, texels));
                return device.readTexture(scene.texture(), 0).empty();
            } },
        { "uploadBuffer, sending all it can hold", QueueSubmit,
            [&texels](Device& device, const LossScene& scene)
            {
                const std::vector<std::byte> bytes(64u << 20);
                const BufferHandle buffer = device.createBuffer(kLargeBuffer);
                REQUIRE(device.uploadTexture(scene.texture(), 0, texels));
                return !device.uploadBuffer(buffer, 0, bytes);
            } },
        // The upload is never sent, and its transfer buffer is left alone.
        { "createSampler, with an upload pending", CreateSampler,
            [&texels](Device& device, const LossScene& scene)
            {
                REQUIRE(device.uploadTexture(scene.texture(), 0, texels));
                return device.createSampler(SamplerDesc{}).isNull();
            } },
        { "uploadTexture, its transfer buffer", CreateBuffer,
            [&texels](Device& device, const LossScene& scene)
            {
                return !device.uploadTexture(scene.texture(), 0, texels);
            } },
        { "readTexture, waiting for the copy", WaitForFences,
            [](Device& device, const LossScene& scene)
            {
                return device.readTexture(scene.texture(), 0).empty();
            } },
        { "createSampler", CreateSampler,
            [](Device& device, const LossScene&) { return device.createSampler(SamplerDesc{}).isNull(); } },
        { "createPipeline, its shader", CreateShaderModule,
            [](Device& device, const LossScene&) { return device.createPipeline(colorPipeline()).isNull(); } },
        { "createPipeline", CreateGraphicsPipelines,
            [](Device& device, const LossScene&) { return device.createPipeline(colorPipeline()).isNull(); } },
    };
    for ( const Case& test : cases )
    {
        INFO(test.name);
        Fixture fixture(false);
        if ( fixture.device == nullptr )
        {
            return;
        }
        const LossScene scene(*fixture.device, colorPipeline());
        REQUIRE(scene.clear());
        REQUIRE(fixture.sink.records().empty());

        lose(test.losesIn);
        CHECK(test.fails(*fixture.device, scene));
        REQUIRE(gDriver.lost);
        fixture.checkOneError();
        fixture.checkSilentEnd(scene);
    }
}

TEST_CASE("Vulkan: a device lost while presenting ends without a wait")
{
    const Case cases[] = {
        { "at the queue", QueueSubmit, nullptr },
        { "presenting", QueuePresent, nullptr },
        { "acquiring the image", AcquireNextImage, nullptr },
        { "waiting for an earlier frame", WaitForFences, nullptr },
    };
    for ( const Case& test : cases )
    {
        INFO(test.name);
        Fixture fixture(true);
        if ( fixture.device == nullptr )
        {
            return;
        }
        const LossScene scene(*fixture.device, colorPipeline());
        for ( int i = 0; i < 4; ++i )
        {
            REQUIRE(fixture.present());
        }
        REQUIRE(fixture.sink.records().empty());

        // The frame that loses it, or one of the next: SDL waits for a fence
        // only when a frame is still in flight.
        lose(test.losesIn);
        for ( int i = 0; i < 100 && !gDriver.lost; ++i )
        {
            // Present first: the call is what changes the driver's state.
            const bool presented = fixture.present();
            CHECK(presented == !gDriver.lost);
        }
        REQUIRE(gDriver.lost);
        fixture.checkOneError();
        fixture.checkSilentEnd(scene);
    }
}

TEST_CASE("Vulkan: a device lost while the present mode changes")
{
    Fixture fixture(true);
    if ( fixture.device == nullptr )
    {
        return;
    }
    const LossScene scene(*fixture.device, colorPipeline());
    REQUIRE(fixture.present());
    const PresentModeSupport support = fixture.device->presentModeSupport();
    const PresentMode mode = support.immediate ? PresentMode::Immediate : PresentMode::Mailbox;
    REQUIRE(support.supports(mode));
    lose(DeviceWaitIdle);
    CHECK_FALSE(fixture.device->setPresentMode(mode));
    fixture.checkOneError();
    fixture.checkSilentEnd(scene);
}

TEST_CASE("Vulkan: a device lost while it claims its window is returned lost")
{
    Fixture fixture(true);
    if ( fixture.device == nullptr )
    {
        return;
    }
    fixture.device.reset();
    lose(CreateSwapchain);
    fixture.device = createSdlGpuDevice(fixture.window.get());
    REQUIRE(fixture.device != nullptr);
    fixture.checkOneError();
    gDriver.calls = 0;
    CHECK_FALSE(fixture.present());
    fixture.device.reset();
    CHECK(gDriver.calls == 0);
    CHECK(fixture.sink.records().empty());
}

TEST_CASE("Vulkan: a loss that nobody noticed before the end costs one wait")
{
    Fixture fixture(false);
    if ( fixture.device == nullptr )
    {
        return;
    }
    const LossScene scene(*fixture.device, colorPipeline());
    REQUIRE(scene.clear());
    lose(WaitForFences);
    gDriver.waits = 0;
    fixture.device.reset();
    CHECK(gDriver.waits == 1);
    REQUIRE(fixture.sink.records().size() == 1);
    CHECK(fixture.sink.records()[0].level == Level::Error);
}

TEST_CASE("Vulkan: too little memory is not a lost device")
{
    Fixture fixture(false);
    if ( fixture.device == nullptr )
    {
        return;
    }
    Device& device = *fixture.device;
    const LossScene scene(device, colorPipeline());

    gDriver.failsIn = CreateImage;
    CHECK(device.createTexture(kLargeTexture).isNull());
    REQUIRE(fixture.sink.records().size() == 1);
    CHECK(fixture.sink.records()[0].level == Level::Warning);
    CHECK(fixture.sink.records()[0].message.find("VK_ERROR_OUT_OF_DEVICE_MEMORY") != std::string::npos);
    CHECK_FALSE(device.isLost());
    fixture.sink.clear();

    // SDL tries another kind of memory after the first failure and may get it.
    gDriver.failsIn = AllocateMemory;
    static_cast<void>(device.createBuffer(kLargeBuffer));
    CHECK(gDriver.failsIn == kNoFunction);
    CHECK_FALSE(device.isLost());
    fixture.sink.clear();

    // Uploads that can't be sent are lost, but the frame behind them runs.
    const std::vector<std::byte> texels(64);
    for ( const Function function : { BeginCommandBuffer, QueueSubmit } )
    {
        INFO(kNames[function]);
        REQUIRE(device.uploadTexture(scene.texture(), 0, texels));
        CHECK(fixture.sink.records().empty());
        gDriver.failsIn = function;
        CHECK(scene.clear());
        REQUIRE(fixture.sink.records().size() == 1);
        CHECK(fixture.sink.records()[0].level == Level::Warning);
        CHECK(fixture.sink.records()[0].message.find("VK_ERROR_OUT_OF_DEVICE_MEMORY") != std::string::npos);
        CHECK_FALSE(device.isLost());
        fixture.sink.clear();
    }

    CHECK_FALSE(device.createTexture(kLargeTexture).isNull());
    CHECK(scene.useEverything() == 0);
    INFO("captured log: " << joined(fixture.sink));
    CHECK(fixture.sink.records().empty());
}
