// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/render/Device.h>

#include "DeviceChecks.h"

#include <babylon/log/Log.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace babylon::render
{

    using detail::checkPipelineDesc;
    using detail::checkRegion;
    using detail::checkTextureDesc;
    using detail::describe;

    void Device::markLost(const char* call, const std::string& reason)
    {
        if ( m_lost )
        {
            return;
        }
        m_lost = true;
        m_lossReason = std::string(call) + ": " + reason;
        log::error("render: the graphics device was lost: {}", m_lossReason);
    }

    TextureHandle Device::createTexture(const TextureDesc& desc)
    {
        if ( m_lost )
        {
            return {};
        }
        if ( const auto reason = checkTextureDesc(*this, desc) )
        {
            log::warning("render: createTexture: {}", *reason);
            return {};
        }
        return doCreateTexture(desc);
    }

    void Device::destroyTexture(TextureHandle texture)
    {
        if ( m_lost )
        {
            return;
        }
        if ( texture.isNull() )
        {
            return;   // like closing something that isn't open
        }
        if ( findTexture(texture) == nullptr )
        {
            log::warning("render: destroyTexture: {}", describe(texture));
            return;
        }
        doDestroyTexture(texture);
    }

    bool Device::uploadTexture(TextureHandle texture, const TextureRegion& region,
        std::span<const std::byte> data)
    {
        if ( m_lost )
        {
            return false;
        }
        const TextureDesc* const desc = findTexture(texture);
        if ( desc == nullptr )
        {
            log::warning("render: uploadTexture: {}", describe(texture));
            return false;
        }
        if ( desc->layers > 1 )
        {
            log::warning("render: uploadTexture: layered textures can't be uploaded");
            return false;
        }
        if ( isDepthFormat(desc->format) )
        {
            log::warning("render: uploadTexture: depth textures can't be uploaded");
            return false;
        }
        if ( const auto reason = checkRegion(*desc, region) )
        {
            log::warning("render: uploadTexture: {}", *reason);
            return false;
        }
        const std::uint64_t expected = std::uint64_t{ region.width } * region.height
            * bytesPerTexel(desc->format);
        if ( data.size() != expected )
        {
            log::warning("render: uploadTexture: {} bytes for a {}x{} region, expected {}",
                data.size(), region.width, region.height, expected);
            return false;
        }
        return doUploadTexture(texture, region, data);
    }

    bool Device::uploadTexture(TextureHandle texture, std::uint32_t mip,
        std::span<const std::byte> data)
    {
        if ( m_lost )
        {
            return false;
        }
        const TextureDesc* const desc = findTexture(texture);
        if ( desc == nullptr )
        {
            log::warning("render: uploadTexture: {}", describe(texture));
            return false;
        }
        return uploadTexture(texture, wholeMip(*desc, mip), data);
    }

    std::vector<std::byte> Device::readTexture(TextureHandle texture, std::uint32_t mip)
    {
        if ( m_lost )
        {
            return {};
        }
        const TextureDesc* const desc = findTexture(texture);
        if ( desc == nullptr )
        {
            log::warning("render: readTexture: {}", describe(texture));
            return {};
        }
        if ( desc->layers > 1 )
        {
            log::warning("render: readTexture: layered textures can't be read back");
            return {};
        }
        if ( isDepthFormat(desc->format) )
        {
            log::warning("render: readTexture: depth textures can't be read back");
            return {};
        }
        if ( mip >= desc->mipLevels )
        {
            log::warning("render: readTexture: mip {} out of range, the texture has {}",
                mip, desc->mipLevels);
            return {};
        }
        return doReadTexture(texture, mip);
    }

    BufferHandle Device::createBuffer(const BufferDesc& desc)
    {
        if ( m_lost )
        {
            return {};
        }
        const std::uint32_t maxSize = info().limits.maxBufferSize;
        if ( desc.size == 0 || desc.size > maxSize )
        {
            log::warning("render: createBuffer: size {} must be within 1 and {}",
                desc.size, maxSize);
            return {};
        }
        if ( desc.usage == BufferUsage::None )
        {
            log::warning("render: createBuffer: the usage names no flag");
            return {};
        }
        return doCreateBuffer(desc);
    }

    void Device::destroyBuffer(BufferHandle buffer)
    {
        if ( m_lost )
        {
            return;
        }
        if ( buffer.isNull() )
        {
            return;
        }
        if ( findBuffer(buffer) == nullptr )
        {
            log::warning("render: destroyBuffer: {}", describe(buffer));
            return;
        }
        doDestroyBuffer(buffer);
    }

    bool Device::uploadBuffer(BufferHandle buffer, std::uint32_t offset,
        std::span<const std::byte> data)
    {
        if ( m_lost )
        {
            return false;
        }
        const BufferDesc* const desc = findBuffer(buffer);
        if ( desc == nullptr )
        {
            log::warning("render: uploadBuffer: {}", describe(buffer));
            return false;
        }
        if ( data.empty() || std::uint64_t{ offset } + data.size() > desc->size )
        {
            log::warning("render: uploadBuffer: {} bytes at {} in a buffer of {}: empty or "
                "past the end", data.size(), offset, desc->size);
            return false;
        }
        return doUploadBuffer(buffer, offset, data);
    }

    std::vector<std::byte> Device::readBuffer(BufferHandle buffer, std::uint32_t offset,
        std::uint32_t size)
    {
        if ( m_lost )
        {
            return {};
        }
        const BufferDesc* const desc = findBuffer(buffer);
        if ( desc == nullptr )
        {
            log::warning("render: readBuffer: {}", describe(buffer));
            return {};
        }
        if ( size == 0 || std::uint64_t{ offset } + size > desc->size )
        {
            log::warning("render: readBuffer: {} bytes at {} in a buffer of {}: empty or past "
                "the end", size, offset, desc->size);
            return {};
        }
        return doReadBuffer(buffer, offset, size);
    }

    SamplerHandle Device::createSampler(const SamplerDesc& desc)
    {
        if ( m_lost )
        {
            return {};
        }
        return doCreateSampler(desc);
    }

    void Device::destroySampler(SamplerHandle sampler)
    {
        if ( m_lost )
        {
            return;
        }
        if ( sampler.isNull() )
        {
            return;
        }
        if ( !hasSampler(sampler) )
        {
            log::warning("render: destroySampler: {}", describe(sampler));
            return;
        }
        doDestroySampler(sampler);
    }

    PipelineHandle Device::createPipeline(const PipelineDesc& desc)
    {
        if ( m_lost )
        {
            return {};
        }
        if ( const auto reason = checkPipelineDesc(*this, desc) )
        {
            log::warning("render: createPipeline: {}", *reason);
            return {};
        }
        return doCreatePipeline(desc);
    }

    void Device::destroyPipeline(PipelineHandle pipeline)
    {
        if ( m_lost )
        {
            return;
        }
        if ( pipeline.isNull() )
        {
            return;
        }
        if ( findPipeline(pipeline) == nullptr )
        {
            log::warning("render: destroyPipeline: {}", describe(pipeline));
            return;
        }
        doDestroyPipeline(pipeline);
    }

    CommandList Device::beginFrame()
    {
        return CommandList(this, doBeginFrame());
    }

}
