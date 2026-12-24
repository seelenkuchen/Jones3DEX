// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The argument checks of the render device.

#include "DeviceChecks.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace babylon::render::detail
{

    std::optional<std::string> checkTextureDesc(const Device& device, const TextureDesc& desc)
    {
        const std::uint32_t maxDimension = device.info().limits.maxTextureDimension;
        if ( desc.width == 0 || desc.height == 0 )
        {
            return std::format("size {}x{}: both dimensions must be at least 1",
                desc.width, desc.height);
        }
        if ( desc.width > maxDimension || desc.height > maxDimension )
        {
            return std::format("size {}x{}: both dimensions must be at most {}",
                desc.width, desc.height, maxDimension);
        }
        const std::uint32_t maxLevels = maxMipLevels(desc.width, desc.height);
        if ( desc.mipLevels == 0 || desc.mipLevels > maxLevels )
        {
            return std::format("{} mip levels: a {}x{} texture has 1 to {}",
                desc.mipLevels, desc.width, desc.height, maxLevels);
        }
        const std::uint32_t maxLayers = device.info().limits.maxTextureLayers;
        if ( desc.layers == 0 || desc.layers > maxLayers )
        {
            return std::format("{} layers: a texture has 1 to {}", desc.layers, maxLayers);
        }
        if ( desc.usage == TextureUsage::None )
        {
            return std::string("the usage names no flag");
        }
        if ( hasUsage(desc.usage, TextureUsage::ColorTarget)
            && hasUsage(desc.usage, TextureUsage::DepthTarget) )
        {
            return std::string("a texture can't be both a color and a depth target");
        }
        if ( !device.supportsFormat(desc.format, desc.usage) )
        {
            return std::format("format {} is not supported for usage {} on this device",
                static_cast<int>(desc.format), static_cast<int>(desc.usage));
        }
        return std::nullopt;
    }

    std::optional<std::string> checkRegion(const TextureDesc& desc, const TextureRegion& region)
    {
        if ( region.mip >= desc.mipLevels )
        {
            return std::format("mip {} out of range, the texture has {}", region.mip,
                desc.mipLevels);
        }
        const std::uint64_t mipWidth = mipDimension(desc.width, region.mip);
        const std::uint64_t mipHeight = mipDimension(desc.height, region.mip);
        if ( region.width == 0 || region.height == 0
            || std::uint64_t{ region.x } + region.width > mipWidth
            || std::uint64_t{ region.y } + region.height > mipHeight )
        {
            return std::format("region {}x{} at {},{} is empty or outside mip {} ({}x{})",
                region.width, region.height, region.x, region.y, region.mip, mipWidth, mipHeight);
        }
        return std::nullopt;
    }

namespace
{

    std::optional<std::string> checkShader(const Device& device, const ShaderDesc& shader,
        const char* stage)
    {
        bool accepted = false;
        for ( const ShaderBlob& blob : shader.blobs )
        {
            const auto format = static_cast<std::uint8_t>(blob.format);
            const bool oneFlag = format != 0 && (format & (format - 1)) == 0
                && format <= static_cast<std::uint8_t>(ShaderFormat::Msl);
            if ( !oneFlag || blob.code.empty() || blob.entryPoint.empty() )
            {
                return std::format("a {} shader blob needs exactly one format, code and an "
                    "entry point", stage);
            }
            accepted = accepted || hasFormat(device.info().shaderFormats, blob.format);
        }
        if ( !accepted )
        {
            return std::format("the {} shader has no blob in a format this device accepts",
                stage);
        }
        if ( shader.textureCount > kMaxTextureSlots || shader.uniformCount > kMaxUniformSlots )
        {
            return std::format("the {} shader declares {} textures and {} uniform blocks, at "
                "most {} and {}", stage, shader.textureCount, shader.uniformCount,
                kMaxTextureSlots, kMaxUniformSlots);
        }
        if ( shader.storageBufferCount > kMaxStorageBufferSlots )
        {
            return std::format("the {} shader declares {} storage buffers, at most {}", stage,
                shader.storageBufferCount, kMaxStorageBufferSlots);
        }
        return std::nullopt;
    }

    std::optional<std::string> checkVertexLayout(const VertexLayout& layout)
    {
        if ( layout.bufferStrides.size() > kMaxVertexBuffers )
        {
            return std::format("{} vertex buffer slots, at most {}", layout.bufferStrides.size(),
                kMaxVertexBuffers);
        }
        if ( layout.attributes.size() > kMaxVertexAttributes )
        {
            return std::format("{} vertex attributes, at most {}", layout.attributes.size(),
                kMaxVertexAttributes);
        }
        for ( std::size_t i = 0; i < layout.attributes.size(); ++i )
        {
            const VertexAttribute& attribute = layout.attributes[i];
            if ( attribute.location >= kMaxVertexAttributes )
            {
                return std::format("vertex attribute location {}, at most {}",
                    attribute.location, kMaxVertexAttributes - 1);
            }
            if ( attribute.bufferSlot >= layout.bufferStrides.size() )
            {
                return std::format("vertex attribute {} reads slot {}, which has no stride",
                    attribute.location, attribute.bufferSlot);
            }
            const std::uint64_t end = std::uint64_t{ attribute.offset }
                + vertexFormatSize(attribute.format);
            if ( end > layout.bufferStrides[attribute.bufferSlot] )
            {
                return std::format("vertex attribute {} ends at byte {}, past the stride {}",
                    attribute.location, end, layout.bufferStrides[attribute.bufferSlot]);
            }
            for ( std::size_t j = 0; j < i; ++j )
            {
                if ( layout.attributes[j].location == attribute.location )
                {
                    return std::format("vertex attribute location {} is used twice",
                        attribute.location);
                }
            }
        }
        return std::nullopt;
    }

}

    std::optional<std::string> checkPipelineDesc(const Device& device, const PipelineDesc& desc)
    {
        if ( auto reason = checkShader(device, desc.vertexShader, "vertex") )
        {
            return reason;
        }
        if ( auto reason = checkShader(device, desc.fragmentShader, "fragment") )
        {
            return reason;
        }
        if ( desc.colorTargets.size() > kMaxColorTargets )
        {
            return std::format("{} color targets, at most {}", desc.colorTargets.size(),
                kMaxColorTargets);
        }
        if ( desc.colorTargets.empty() && !desc.depthFormat.has_value() )
        {
            return std::string("no color target and no depth format");
        }
        for ( const ColorTargetDesc& target : desc.colorTargets )
        {
            if ( isDepthFormat(target.format)
                || !device.supportsFormat(target.format, TextureUsage::ColorTarget) )
            {
                return std::format("color target format {} can't be rendered to on this device",
                    static_cast<int>(target.format));
            }
        }
        if ( desc.depthFormat.has_value() && (!isDepthFormat(*desc.depthFormat)
            || !device.supportsFormat(*desc.depthFormat, TextureUsage::DepthTarget)) )
        {
            return std::format("depth format {} is no depth format this device supports",
                static_cast<int>(*desc.depthFormat));
        }
        if ( (desc.depth.testEnabled || desc.depth.writeEnabled) && !desc.depthFormat.has_value() )
        {
            return std::string("depth test or write without a depth format");
        }
        const bool biased = desc.depth.depthBiasConstant != 0.0f
            || desc.depth.depthBiasSlope != 0.0f || desc.depth.depthBiasClamp != 0.0f;
        if ( biased && (!std::isfinite(desc.depth.depthBiasConstant)
            || !std::isfinite(desc.depth.depthBiasSlope)
            || !std::isfinite(desc.depth.depthBiasClamp)) )
        {
            return std::string("a non-finite depth bias");
        }
        if ( biased && !desc.depthFormat.has_value() )
        {
            return std::string("depth bias without a depth format");
        }
        return checkVertexLayout(desc.vertexLayout);
    }

}
