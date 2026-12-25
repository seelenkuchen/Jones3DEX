// Shared helpers of the suites that present through the output chain on a device with a swapchain.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#ifndef STD_STD3DBABYLONOUTPUTTESTSUPPORT_H
#define STD_STD3DBABYLONOUTPUTTESTSUPPORT_H

#include "std3DBabylonTestSupport.h"
#include "std3DBabylonSwapchainDevice.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <std/types.h>

namespace std3DBabylonOutputTest
{
    using std3DBabylonTest::SwapchainDevice;

    inline constexpr uint32_t kWidth  = 64u;
    inline constexpr uint32_t kHeight = 48u;

    extern std::string outputEffectsTest_errors;   // what the adapter logged as errors
    extern std::string outputEffectsTest_status;   // what it logged as status, in a test that captures it
    extern std::string outputEffectsTest_warnings; // what Babylon warned about while presenting or capturing

    // For the host services: append the line to outputEffectsTest_errors or outputEffectsTest_status.
    int J3DAPI CaptureError(const char* pFormat, ...);
    int J3DAPI CaptureStatus(const char* pFormat, ...);

    size_t Count(const std::string& log, const char* pText);
    size_t CountErrors(const char* pText);
    size_t CountWarnings(const char* pText);
    void KeepWarnings(const babylon::log::CaptureSink& sink);

    SwapchainDevice& UseWindowDevice(bool bSwapchain = true);

    // std3D on a new device with a swapchain and every effect of the output chain off. Without
    // bSampledDepth the device can't sample the scene's depth.
    SwapchainDevice& OpenWindow(bool bSampledDepth = true);
    void CloseWindow();

    // Presents one scene; the refusals' warnings are kept off the test output. The scene must reach
    // the window whatever failed.
    void PresentScene(SwapchainDevice& device);

    // Captures the presented frame; false when the capture is refused. The refusals' warnings are kept
    // off the test output.
    bool Capture(SwapchainDevice& device);

    // True when the last frame drew with fragment shader shader.
    bool FrameUses(const SwapchainDevice& device, const render::ShaderDesc& shader);

    // Refuses the pipelines with fragment shader shader, only those for format when it is given.
    void RefusePipeline(SwapchainDevice& device, const render::ShaderDesc& shader,
        std::optional<render::TextureFormat> format = std::nullopt);

    // Refuses the textures of that size and format.
    void RefuseTexture(SwapchainDevice& device, uint32_t width, uint32_t height, render::TextureFormat format);
    void RefuseNothing(SwapchainDevice& device);

    // With the refusal set: the first frame fails the setup or, for an Hdr effect, the recording and logs
    // pMessage once, and two more frames, which could succeed, neither ask the device for anything nor log
    // it again. Setting the option brings the effect, which draws with shader, back.
    void AssertSetupFailureSticks(SwapchainDevice& device, const bool& bFailed, const char* pMessage,
        const render::ShaderDesc& shader, void (*pfSetOption)());

    // Each sets its option and gives the effect something to do until the option is set again: a camera
    // that turned, a focus. The water ripples and the ambient occlusion need neither.
    void SetWaterRipples();
    void SetAmbientOcclusion();
    void SetMotionBlur();
    void SetDepthOfField();

    void SetLightShafts();
    void SetLensFlare();
    void SetBloom();
}

#endif
