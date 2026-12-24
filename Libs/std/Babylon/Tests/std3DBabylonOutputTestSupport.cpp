// Shared helpers of the suites that present through the output chain on a device with a swapchain.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonOutputTestSupport.h"

#include <cstdarg>

using namespace std3DBabylonTest;
namespace gameShaders = stdBabylon::shaders;

namespace std3DBabylonOutputTest
{
    std::string outputEffectsTest_errors;
    std::string outputEffectsTest_status;
    std::string outputEffectsTest_warnings;

    int J3DAPI CaptureError(const char* pFormat, ...)
    {
        char aLine[1024];
        va_list args;
        va_start(args, pFormat);
        const int length = std::vsnprintf(aLine, sizeof(aLine), pFormat, args);
        va_end(args);
        outputEffectsTest_errors += aLine;
        return length;
    }

    int J3DAPI CaptureStatus(const char* pFormat, ...)
    {
        char aLine[1024];
        va_list args;
        va_start(args, pFormat);
        const int length = std::vsnprintf(aLine, sizeof(aLine), pFormat, args);
        va_end(args);
        outputEffectsTest_status += aLine;
        return length;
    }

    size_t Count(const std::string& log, const char* pText)
    {
        size_t count = 0;
        for ( size_t at = log.find(pText); at != std::string::npos; at = log.find(pText, at + 1u) )
        {
            ++count;
        }
        return count;
    }

    size_t CountErrors(const char* pText)
    {
        return Count(outputEffectsTest_errors, pText);
    }

    size_t CountWarnings(const char* pText)
    {
        return Count(outputEffectsTest_warnings, pText);
    }

    void KeepWarnings(const babylon::log::CaptureSink& sink)
    {
        for ( const babylon::log::CapturedRecord& record : sink.records() )
        {
            outputEffectsTest_warnings += record.message + "\n";
        }
    }

    SwapchainDevice& UseWindowDevice(bool bSwapchain)
    {
        std::unique_ptr<SwapchainDevice> pOwned = std::make_unique<SwapchainDevice>(
            render::TextureFormat::Bgra8, bSwapchain);
        SwapchainDevice* pDevice = pOwned.get();
        UseDevice(std::move(pOwned));
        return *pDevice;
    }

    SwapchainDevice& OpenWindow(bool bSampledDepth)
    {
        SwapchainDevice& device = UseWindowDevice();
        if ( !bSampledDepth )
        {
            device.lacksFormat = [](render::TextureFormat format, render::TextureUsage usage)
            {
                return format == render::TextureFormat::D24S8 && render::hasUsage(usage, render::TextureUsage::Sampled);
            };
        }
        OpenStd3D(kWidth, kHeight);
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetContactShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetShadows(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(false, false, 1.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(0));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetAntiAliasing(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSharpening(0.0f));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetVignette(false));
        TEST_ASSERT_TRUE(stdRenderBabylon_SetFilmGrain(false));
        outputEffectsTest_errors.clear();
        outputEffectsTest_warnings.clear();
        return device;
    }

    void CloseWindow()
    {
        CloseStd3D();
        stdRenderBabylon_Close();
        DropDevice();
    }

    void PresentScene(SwapchainDevice& device)
    {
        device.aFrames.clear();
        int startResult  = 1;
        int updateResult = 1;
        {
            babylon::log::CaptureSink sink;
            startResult = std3D_StartScene();
            if ( startResult == 0 )
            {
                DrawQuad(nullptr, (Std3DRenderState)0, 0.0f, 0.0f, 32.0f, 48.0f, 0.5f, 0xFF3080C0u);
                std3D_EndScene();
                updateResult = stdDisplay_Update();
            }
            KeepWarnings(sink);
        }
        TEST_ASSERT_EQUAL_INT(0, startResult);
        TEST_ASSERT_EQUAL_INT(0, updateResult);
        TEST_ASSERT_EQUAL_size_t(1u, device.aFrames.size());

        size_t numWindowPasses = 0;
        for ( const render::Command& command : device.aFrames[0] )
        {
            const render::BeginPass* pBegin = std::get_if<render::BeginPass>(&command);
            numWindowPasses += pBegin && !pBegin->desc.colorTargets.empty()
                && pBegin->desc.colorTargets[0].target.isNull() ? 1u : 0u;
        }
        TEST_ASSERT_EQUAL_size_t(1u, numWindowPasses);
    }

    bool FrameUses(const SwapchainDevice& device, const render::ShaderDesc& shader)
    {
        for ( const render::Command& command : device.aFrames.back() )
        {
            const render::SetPipeline* pSet = std::get_if<render::SetPipeline>(&command);
            const render::PipelineDesc* pDesc = pSet ? device.GetPipelineDesc(pSet->pipeline) : nullptr;
            if ( pDesc && pDesc->fragmentShader == shader )
            {
                return true;
            }
        }
        return false;
    }

    void RefusePipeline(SwapchainDevice& device, const render::ShaderDesc& shader,
        std::optional<render::TextureFormat> format)
    {
        device.refusePipeline = [&shader, format](const render::PipelineDesc& desc)
        {
            return desc.fragmentShader == shader && (!format || desc.colorTargets[0].format == *format);
        };
    }

    void RefuseTexture(SwapchainDevice& device, uint32_t width, uint32_t height, render::TextureFormat format)
    {
        device.refuseTexture = [width, height, format](const render::TextureDesc& desc)
        {
            return desc.width == width && desc.height == height && desc.format == format;
        };
    }

    void RefuseNothing(SwapchainDevice& device)
    {
        device.refuseTexture  = nullptr;
        device.refuseSampler  = nullptr;
        device.refusePipeline = nullptr;
    }

    void AssertSetupFailureSticks(SwapchainDevice& device, const bool& bFailed, const char* pMessage,
        const render::ShaderDesc& shader, void (*pfSetOption)())
    {
        pfSetOption();
        PresentScene(device);
        TEST_ASSERT_TRUE_MESSAGE(bFailed, pMessage);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, CountErrors(pMessage), outputEffectsTest_errors.c_str());
        TEST_ASSERT_FALSE_MESSAGE(FrameUses(device, shader), pMessage);

        RefuseNothing(device);
        const size_t numAsked = device.numTexturesAsked + device.numPipelinesAsked;
        for ( int frame = 0; frame < 2; ++frame )
        {
            PresentScene(device);
            TEST_ASSERT_TRUE_MESSAGE(bFailed, pMessage);
            TEST_ASSERT_FALSE_MESSAGE(FrameUses(device, shader), pMessage);
        }
        TEST_ASSERT_EQUAL_size_t_MESSAGE(numAsked, device.numTexturesAsked + device.numPipelinesAsked, pMessage);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(1u, CountErrors(pMessage), pMessage);

        pfSetOption();
        PresentScene(device);
        TEST_ASSERT_FALSE_MESSAGE(bFailed, pMessage);
        TEST_ASSERT_TRUE_MESSAGE(FrameUses(device, shader), pMessage);
    }

    void SetWaterRipples()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetWaterRipples(true));
    }

    void SetAmbientOcclusion()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetSsao(1));
    }

    void SetMotionBlur()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetMotionBlur(1));
        std3D_SetFrameTime(0.016f);
        for ( const float yaw : { 0.0f, 0.07f } )
        {
            const float aCamera[12] = { std::cos(yaw), std::sin(yaw), 0.0f, -std::sin(yaw), std::cos(yaw), 0.0f,
                0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
            std3D_SetCameraTransform(aCamera, false);
        }
    }

    void SetDepthOfField()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetDepthOfField(true, true, 1.0f));
        std3D_SetFocus(1.0f, false, 0.0f);
    }

    void SetLightShafts()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLightShafts(1));
    }

    void SetLensFlare()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetLensFlare(true));
    }

    void SetBloom()
    {
        TEST_ASSERT_TRUE(stdRenderBabylon_SetBloom(0.3f));
    }

    bool Capture(SwapchainDevice& device)
    {
        const render::TextureHandle target = device.createTexture(render::TextureDesc{ kWidth, kHeight, 1,
            render::TextureFormat::Bgra8, render::TextureUsage::ColorTarget });
        TEST_ASSERT_FALSE(target.isNull());
        bool bCaptured = false;
        {
            babylon::log::CaptureSink sink;
            bCaptured = stdRenderBabylon_RenderPresentToTexture(target, kWidth, kHeight);
            KeepWarnings(sink);
        }
        device.destroyTexture(target);
        return bCaptured;
    }
}
