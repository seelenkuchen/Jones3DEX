// A render device for tests of the window path: the Null device's checks and memory, plus a swapchain,
// the submitted frames, counts of live resources, and creations the test can refuse.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#ifndef STD_STD3DBABYLONSWAPCHAINDEVICE_H
#define STD_STD3DBABYLONSWAPCHAINDEVICE_H

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/NullDevice.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <vector>

namespace std3DBabylonTest
{
    // The Null device never has a swapchain, so this one wraps it and reports one, unless a test wants
    // only its other half (bSwapchain false). Like the Null device it draws nothing; unlike it, submitted clears and copies change no texture either.
    class SwapchainDevice final : public babylon::render::Device
    {
    public:
        explicit SwapchainDevice(
            babylon::render::TextureFormat swapchainFormat = babylon::render::TextureFormat::Bgra8,
            bool bSwapchain = true);

        // Asked before every creation of its kind: true makes the creation fail, with one warning, as
        // a backend out of memory would. Empty refuses nothing.
        std::function<bool(const babylon::render::TextureDesc&)> refuseTexture;
        std::function<bool(const babylon::render::SamplerDesc&)> refuseSampler;
        std::function<bool(const babylon::render::PipelineDesc&)> refusePipeline;

        // True for a format and usage the device then reports as unsupported. Empty lacks nothing.
        std::function<bool(babylon::render::TextureFormat, babylon::render::TextureUsage)> lacksFormat;

        // Added: return one byte less than the texture holds, to exercise a backend's size check.
        bool bTruncateReads = false;

        // The commands of every submitted frame, after the device's checks, oldest first.
        std::vector<std::vector<babylon::render::Command>> aFrames;

        // Creations the device was asked for, refused ones included.
        size_t numTexturesAsked  = 0;
        size_t numPipelinesAsked = 0;

        // Resources created and not destroyed.
        size_t GetTextureCount() const;
        size_t GetSamplerCount() const;
        size_t GetPipelineCount() const;

        // Of the live textures, those of that size and format.
        size_t GetTextureCount(uint32_t width, uint32_t height, babylon::render::TextureFormat format) const;

        // The desc of a resource, also after it was destroyed; NULL for a handle never handed out.
        const babylon::render::TextureDesc* GetTextureDesc(babylon::render::TextureHandle texture) const;
        const babylon::render::SamplerDesc* GetSamplerDesc(babylon::render::SamplerHandle sampler) const;
        const babylon::render::PipelineDesc* GetPipelineDesc(babylon::render::PipelineHandle pipeline) const;

        const babylon::render::DeviceInfo& info() const override;
        bool supportsFormat(babylon::render::TextureFormat format,
            babylon::render::TextureUsage usage) const override;
        babylon::render::PresentModeSupport presentModeSupport() const override;
        babylon::render::PresentMode presentMode() const override;
        bool setPresentMode(babylon::render::PresentMode mode) override;

    private:
        // One resource the device handed out; kept after its destruction so frames stay readable.
        template <class Handle, class Desc>
        struct Entry
        {
            Handle handle;
            Desc desc;
            bool bLive = true;
        };

        const babylon::render::TextureDesc* findTexture(babylon::render::TextureHandle texture) const override;
        const babylon::render::BufferDesc* findBuffer(babylon::render::BufferHandle buffer) const override;
        bool hasSampler(babylon::render::SamplerHandle sampler) const override;
        const babylon::render::PipelineDesc* findPipeline(
            babylon::render::PipelineHandle pipeline) const override;

        babylon::render::TextureHandle doCreateTexture(const babylon::render::TextureDesc& desc) override;
        void doDestroyTexture(babylon::render::TextureHandle texture) override;
        bool doUploadTexture(babylon::render::TextureHandle texture,
            const babylon::render::TextureRegion& region, std::span<const std::byte> data) override;
        std::vector<std::byte> doReadTexture(babylon::render::TextureHandle texture,
            std::uint32_t mip) override;
        babylon::render::BufferHandle doCreateBuffer(const babylon::render::BufferDesc& desc) override;
        void doDestroyBuffer(babylon::render::BufferHandle buffer) override;
        bool doUploadBuffer(babylon::render::BufferHandle buffer, std::uint32_t offset,
            std::span<const std::byte> data) override;
        std::vector<std::byte> doReadBuffer(babylon::render::BufferHandle buffer, std::uint32_t offset,
            std::uint32_t size) override;
        babylon::render::SamplerHandle doCreateSampler(const babylon::render::SamplerDesc& desc) override;
        void doDestroySampler(babylon::render::SamplerHandle sampler) override;
        babylon::render::PipelineHandle doCreatePipeline(const babylon::render::PipelineDesc& desc) override;
        void doDestroyPipeline(babylon::render::PipelineHandle pipeline) override;
        std::uint64_t doBeginFrame() override;
        std::uint64_t currentFrame() const override;
        bool doSubmit(std::vector<babylon::render::Command> commands, bool drawsToSwapchain) override;

        std::unique_ptr<babylon::render::NullDevice> m_pInner;
        babylon::render::DeviceInfo m_info;
        std::vector<Entry<babylon::render::TextureHandle, babylon::render::TextureDesc>> m_aTextures;
        std::vector<Entry<babylon::render::BufferHandle, babylon::render::BufferDesc>> m_aBuffers;
        std::vector<Entry<babylon::render::SamplerHandle, babylon::render::SamplerDesc>> m_aSamplers;
        std::vector<Entry<babylon::render::PipelineHandle, babylon::render::PipelineDesc>> m_aPipelines;
        std::uint64_t m_frame = 0;
    };
}

#endif
