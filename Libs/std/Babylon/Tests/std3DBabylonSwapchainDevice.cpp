// The Null device with a swapchain and refusable creations (std3DBabylonSwapchainDevice.h).
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#include "std3DBabylonSwapchainDevice.h"

#include <babylon/log/Log.h>

#include <algorithm>
#include <utility>

namespace render = babylon::render;

namespace std3DBabylonTest
{
    namespace
    {
        // The entry of handle, live or not; NULL when there is none.
        template <class Entries, class Handle>
        auto* FindEntry(Entries& aEntries, Handle handle)
        {
            const auto it = std::find_if(aEntries.begin(), aEntries.end(),
                [handle](const auto& entry) { return entry.handle == handle; });
            return it != aEntries.end() ? &*it : nullptr;
        }

        template <class Entries, class Handle>
        auto* FindDesc(Entries& aEntries, Handle handle, bool bLiveOnly)
        {
            auto* pEntry = FindEntry(aEntries, handle);
            return pEntry && (pEntry->bLive || !bLiveOnly) ? &pEntry->desc : nullptr;
        }

        template <class Entries>
        size_t CountLive(const Entries& aEntries)
        {
            return (size_t)std::count_if(aEntries.begin(), aEntries.end(),
                [](const auto& entry) { return entry.bLive; });
        }

        // Records a created resource and returns its handle; a null handle is only passed on.
        template <class Entries, class Handle, class Desc>
        Handle Keep(Entries& aEntries, Handle handle, const Desc& desc)
        {
            if ( !handle.isNull() )
            {
                aEntries.push_back({ handle, desc, true });
            }
            return handle;
        }

        template <class Entries, class Handle>
        void MarkDestroyed(Entries& aEntries, Handle handle)
        {
            if ( auto* pEntry = FindEntry(aEntries, handle) )
            {
                pEntry->bLive = false;
            }
        }
    }

    SwapchainDevice::SwapchainDevice(render::TextureFormat swapchainFormat, bool bSwapchain)
        : m_pInner(render::createNullDevice())
        , m_info(m_pInner->info())
    {
        m_info.hasSwapchain    = bSwapchain;
        m_info.swapchainFormat = swapchainFormat;
    }

    size_t SwapchainDevice::GetTextureCount() const
    {
        return CountLive(m_aTextures);
    }

    size_t SwapchainDevice::GetTextureCount(uint32_t width, uint32_t height, render::TextureFormat format) const
    {
        return (size_t)std::count_if(m_aTextures.begin(), m_aTextures.end(),
            [width, height, format](const auto& entry)
            {
                return entry.bLive && entry.desc.width == width && entry.desc.height == height
                    && entry.desc.format == format;
            });
    }

    size_t SwapchainDevice::GetSamplerCount() const
    {
        return CountLive(m_aSamplers);
    }

    size_t SwapchainDevice::GetPipelineCount() const
    {
        return CountLive(m_aPipelines);
    }

    const render::TextureDesc* SwapchainDevice::GetTextureDesc(render::TextureHandle texture) const
    {
        return FindDesc(m_aTextures, texture, false);
    }

    const render::SamplerDesc* SwapchainDevice::GetSamplerDesc(render::SamplerHandle sampler) const
    {
        return FindDesc(m_aSamplers, sampler, false);
    }

    const render::PipelineDesc* SwapchainDevice::GetPipelineDesc(render::PipelineHandle pipeline) const
    {
        return FindDesc(m_aPipelines, pipeline, false);
    }

    const render::DeviceInfo& SwapchainDevice::info() const
    {
        return m_info;
    }

    bool SwapchainDevice::supportsFormat(render::TextureFormat format, render::TextureUsage usage) const
    {
        return !(lacksFormat && lacksFormat(format, usage)) && m_pInner->supportsFormat(format, usage);
    }

    render::PresentModeSupport SwapchainDevice::presentModeSupport() const
    {
        return m_pInner->presentModeSupport();
    }

    render::PresentMode SwapchainDevice::presentMode() const
    {
        return m_pInner->presentMode();
    }

    bool SwapchainDevice::setPresentMode(render::PresentMode mode)
    {
        return m_pInner->setPresentMode(mode);
    }

    const render::TextureDesc* SwapchainDevice::findTexture(render::TextureHandle texture) const
    {
        return FindDesc(m_aTextures, texture, true);
    }

    const render::BufferDesc* SwapchainDevice::findBuffer(render::BufferHandle buffer) const
    {
        return FindDesc(m_aBuffers, buffer, true);
    }

    bool SwapchainDevice::hasSampler(render::SamplerHandle sampler) const
    {
        return FindDesc(m_aSamplers, sampler, true) != nullptr;
    }

    const render::PipelineDesc* SwapchainDevice::findPipeline(render::PipelineHandle pipeline) const
    {
        return FindDesc(m_aPipelines, pipeline, true);
    }

    render::TextureHandle SwapchainDevice::doCreateTexture(const render::TextureDesc& desc)
    {
        ++numTexturesAsked;
        if ( refuseTexture && refuseTexture(desc) )
        {
            babylon::log::warning("render: createTexture: refused by the test");
            return {};
        }
        return Keep(m_aTextures, m_pInner->createTexture(desc), desc);
    }

    void SwapchainDevice::doDestroyTexture(render::TextureHandle texture)
    {
        MarkDestroyed(m_aTextures, texture);
        m_pInner->destroyTexture(texture);
    }

    bool SwapchainDevice::doUploadTexture(render::TextureHandle texture, const render::TextureRegion& region,
        std::span<const std::byte> data)
    {
        return m_pInner->uploadTexture(texture, region, data);
    }

    std::vector<std::byte> SwapchainDevice::doReadTexture(render::TextureHandle texture, std::uint32_t mip)
    {
        std::vector<std::byte> bytes = m_pInner->readTexture(texture, mip);
        if ( bTruncateReads && !bytes.empty() )
        {
            bytes.pop_back();
        }
        return bytes;
    }

    render::BufferHandle SwapchainDevice::doCreateBuffer(const render::BufferDesc& desc)
    {
        return Keep(m_aBuffers, m_pInner->createBuffer(desc), desc);
    }

    void SwapchainDevice::doDestroyBuffer(render::BufferHandle buffer)
    {
        MarkDestroyed(m_aBuffers, buffer);
        m_pInner->destroyBuffer(buffer);
    }

    bool SwapchainDevice::doUploadBuffer(render::BufferHandle buffer, std::uint32_t offset,
        std::span<const std::byte> data)
    {
        return m_pInner->uploadBuffer(buffer, offset, data);
    }

    std::vector<std::byte> SwapchainDevice::doReadBuffer(render::BufferHandle buffer, std::uint32_t offset,
        std::uint32_t size)
    {
        return m_pInner->readBuffer(buffer, offset, size);
    }

    render::SamplerHandle SwapchainDevice::doCreateSampler(const render::SamplerDesc& desc)
    {
        if ( refuseSampler && refuseSampler(desc) )
        {
            babylon::log::warning("render: createSampler: refused by the test");
            return {};
        }
        return Keep(m_aSamplers, m_pInner->createSampler(desc), desc);
    }

    void SwapchainDevice::doDestroySampler(render::SamplerHandle sampler)
    {
        MarkDestroyed(m_aSamplers, sampler);
        m_pInner->destroySampler(sampler);
    }

    render::PipelineHandle SwapchainDevice::doCreatePipeline(const render::PipelineDesc& desc)
    {
        ++numPipelinesAsked;
        if ( refusePipeline && refusePipeline(desc) )
        {
            babylon::log::warning("render: createPipeline: refused by the test");
            return {};
        }
        return Keep(m_aPipelines, m_pInner->createPipeline(desc), desc);
    }

    void SwapchainDevice::doDestroyPipeline(render::PipelineHandle pipeline)
    {
        MarkDestroyed(m_aPipelines, pipeline);
        m_pInner->destroyPipeline(pipeline);
    }

    std::uint64_t SwapchainDevice::doBeginFrame()
    {
        return ++m_frame;
    }

    std::uint64_t SwapchainDevice::currentFrame() const
    {
        return m_frame;
    }

    bool SwapchainDevice::doSubmit(std::vector<render::Command> commands, bool)
    {
        aFrames.push_back(std::move(commands));
        return true;
    }
}
