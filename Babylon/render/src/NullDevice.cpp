// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/render/NullDevice.h>

#include <babylon/log/Log.h>

#include "HandlePool.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace babylon::render
{
namespace
{

    struct NullTexture
    {
        TextureDesc desc;
        // Tightly packed rows per level, layer by layer: layer * mipLevels + mip.
        std::vector<std::vector<std::byte>> mips;
    };

    std::size_t mipIndex(const TextureDesc& desc, std::uint32_t layer, std::uint32_t mip)
    {
        return std::size_t{ layer } * desc.mipLevels + mip;
    }

    struct NullBuffer
    {
        BufferDesc desc;
        std::vector<std::byte> bytes;
    };

    // A clear component in 0..1 as an integer of bits bits, rounded to
    // nearest like a GPU's float to unorm conversion.
    std::uint32_t toUnorm(float value, int bits)
    {
        const float clamped = std::clamp(value, 0.0f, 1.0f);
        const float maxValue = static_cast<float>((1u << bits) - 1u);
        return static_cast<std::uint32_t>(std::lround(clamped * maxValue));
    }

    // A float as an IEEE 754 half's bits, rounding to nearest even, with
    // overflow to infinity and subnormals as the format defines them.
    std::uint16_t toHalf(float value)
    {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        const std::uint16_t sign = static_cast<std::uint16_t>((bits >> 16) & 0x8000u);
        const std::uint32_t exponent = (bits >> 23) & 0xFFu;
        const std::uint32_t mantissa = bits & 0x7FFFFFu;

        if ( exponent == 0xFFu )
        {
            return static_cast<std::uint16_t>(sign | 0x7C00u | (mantissa != 0 ? 0x0200u : 0u));
        }

        const int halfExponent = static_cast<int>(exponent) - 127 + 15;
        if ( halfExponent >= 0x1F )
        {
            return static_cast<std::uint16_t>(sign | 0x7C00u);
        }
        if ( halfExponent <= 0 )
        {
            if ( halfExponent < -10 )
            {
                return sign;
            }
            const std::uint32_t shift = static_cast<std::uint32_t>(14 - halfExponent);
            const std::uint32_t shifted = (mantissa | 0x800000u) >> shift;
            const std::uint32_t remainder = (mantissa | 0x800000u) & ((1u << shift) - 1u);
            const std::uint32_t halfway = 1u << (shift - 1u);
            std::uint32_t result = shifted;
            if ( remainder > halfway || (remainder == halfway && (result & 1u) != 0) )
            {
                ++result;
            }
            return static_cast<std::uint16_t>(sign | result);
        }

        std::uint32_t result = (static_cast<std::uint32_t>(halfExponent) << 10) | (mantissa >> 13);
        const std::uint32_t remainder = mantissa & 0x1FFFu;
        if ( remainder > 0x1000u || (remainder == 0x1000u && (result & 1u) != 0) )
        {
            ++result;
        }
        return static_cast<std::uint16_t>(sign | result);
    }

    // One texel of color in format, as readTexture() returns it. Only color
    // formats come here; the result is padded to 8 bytes, enough for the
    // widest format (Rgba16F).
    std::array<std::byte, 8> encodeTexel(TextureFormat format, const ClearColor& color)
    {
        const auto byte = [](std::uint32_t v) { return static_cast<std::byte>(v & 0xFFu); };
        const auto half = [](float f) { return static_cast<std::uint16_t>(toHalf(f)); };
        const auto word = [&byte](std::uint32_t v)
        {
            return std::array<std::byte, 8>{ byte(v), byte(v >> 8), std::byte{ 0 },
                std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 } };
        };
        const auto dword = [&byte](std::uint32_t v)
        {
            return std::array<std::byte, 8>{ byte(v), byte(v >> 8), byte(v >> 16),
                byte(v >> 24), std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 } };
        };
        const auto halfWord = [&byte, &half](float f)
        {
            const std::uint16_t v = half(f);
            return std::array<std::byte, 8>{ byte(v), byte(v >> 8), std::byte{ 0 },
                std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 } };
        };
        switch ( format )
        {
            case TextureFormat::Rgba8:
                return { byte(toUnorm(color.r, 8)), byte(toUnorm(color.g, 8)),
                    byte(toUnorm(color.b, 8)), byte(toUnorm(color.a, 8)), std::byte{ 0 },
                    std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 } };
            case TextureFormat::Bgra8:
                return { byte(toUnorm(color.b, 8)), byte(toUnorm(color.g, 8)),
                    byte(toUnorm(color.r, 8)), byte(toUnorm(color.a, 8)), std::byte{ 0 },
                    std::byte{ 0 }, std::byte{ 0 }, std::byte{ 0 } };
            case TextureFormat::B5G6R5:
                return word(toUnorm(color.b, 5) | (toUnorm(color.g, 6) << 5)
                    | (toUnorm(color.r, 5) << 11));
            case TextureFormat::B5G5R5A1:
                return word(toUnorm(color.b, 5) | (toUnorm(color.g, 5) << 5)
                    | (toUnorm(color.r, 5) << 10) | (toUnorm(color.a, 1) << 15));
            case TextureFormat::B4G4R4A4:
                return word(toUnorm(color.b, 4) | (toUnorm(color.g, 4) << 4)
                    | (toUnorm(color.r, 4) << 8) | (toUnorm(color.a, 4) << 12));
            case TextureFormat::R10G10B10A2:
                return dword(toUnorm(color.r, 10) | (toUnorm(color.g, 10) << 10)
                    | (toUnorm(color.b, 10) << 20) | (toUnorm(color.a, 2) << 30));
            case TextureFormat::Rgba16F:
            {
                std::array<std::byte, 8> texel = halfWord(color.r);
                const std::uint16_t g = half(color.g);
                const std::uint16_t b = half(color.b);
                const std::uint16_t a = half(color.a);
                texel[2] = byte(g);
                texel[3] = byte(g >> 8);
                texel[4] = byte(b);
                texel[5] = byte(b >> 8);
                texel[6] = byte(a);
                texel[7] = byte(a >> 8);
                return texel;
            }
            default:
                return {};
        }
    }

    std::size_t rowBytes(const TextureDesc& desc, std::uint32_t mip)
    {
        return std::size_t{ mipDimension(desc.width, mip) } * bytesPerTexel(desc.format);
    }

    void warnExhausted(const char* call)
    {
        log::warning("render: {}: the device has no free slot left", call);
    }

    const char* presentModeName(PresentMode mode)
    {
        switch ( mode )
        {
            case PresentMode::Vsync: return "vsync";
            case PresentMode::Immediate: return "immediate";
            case PresentMode::Mailbox: return "mailbox";
        }
        return "unknown";
    }

}

    struct NullDevice::State
    {
        DeviceInfo info;
        std::vector<TextureFormat> unsupportedFormats;
        HandlePool<TextureTag, NullTexture> textures;
        HandlePool<BufferTag, NullBuffer> buffers;
        HandlePool<SamplerTag, SamplerDesc> samplers;
        HandlePool<PipelineTag, PipelineDesc> pipelines;
        std::uint64_t frame = 0;
        bool record = true;
        PresentMode presentMode = PresentMode::Vsync;
        std::vector<RecordedCommand> recorded;
        std::optional<DriverCall> loseAt;
        std::uint32_t loseAfter = 0;
        std::uint64_t driverCalls = 0;
    };

    NullDevice::NullDevice(const NullDeviceDesc& desc) : m_state(std::make_unique<State>())
    {
        m_state->info.backend = "null";
        m_state->info.shaderFormats = ShaderFormat::SpirV | ShaderFormat::Dxil | ShaderFormat::Msl;
        m_state->info.hasSwapchain = false;
        m_state->info.swapchainFormat = TextureFormat::Bgra8;
        m_state->info.limits = DeviceLimits{ 8192, 256, 256u * 1024u * 1024u };
        m_state->info.adapterName = "none";
        m_state->info.driverName = "null";
        m_state->info.driverVersion = "0";
        m_state->unsupportedFormats = desc.unsupportedFormats;
        m_state->record = desc.record;
    }

    NullDevice::~NullDevice() = default;

    const DeviceInfo& NullDevice::info() const
    {
        return m_state->info;
    }

    bool NullDevice::supportsFormat(TextureFormat format, TextureUsage usage) const
    {
        if ( isLost() )
        {
            return false;
        }
        const auto& unsupported = m_state->unsupportedFormats;
        if ( std::find(unsupported.begin(), unsupported.end(), format) != unsupported.end() )
        {
            return false;
        }
        if ( isDepthFormat(format) )
        {
            return !hasUsage(usage, TextureUsage::ColorTarget);
        }
        return !hasUsage(usage, TextureUsage::DepthTarget);
    }

    PresentModeSupport NullDevice::presentModeSupport() const
    {
        return PresentModeSupport{ true, true, false };
    }

    PresentMode NullDevice::presentMode() const
    {
        return m_state->presentMode;
    }

    bool NullDevice::setPresentMode(PresentMode mode)
    {
        if ( isLost() )
        {
            return false;
        }
        if ( !presentModeSupport().supports(mode) )
        {
            log::warning("render: setPresentMode: {} is not supported, using vsync",
                presentModeName(mode));
            m_state->presentMode = PresentMode::Vsync;
            return false;
        }
        m_state->presentMode = mode;
        return true;
    }

    const std::vector<RecordedCommand>& NullDevice::recorded() const
    {
        return m_state->recorded;
    }

    void NullDevice::clearRecorded()
    {
        m_state->recorded.clear();
    }

    std::optional<SamplerDesc> NullDevice::samplerDesc(SamplerHandle sampler) const
    {
        const SamplerDesc* const found = m_state->samplers.find(sampler);
        if ( found == nullptr )
        {
            return std::nullopt;
        }

        return *found;
    }

    void NullDevice::loseAt(DriverCall call, std::uint32_t after)
    {
        m_state->loseAt = call;
        m_state->loseAfter = after;
    }

    std::uint64_t NullDevice::driverCalls() const
    {
        return m_state->driverCalls;
    }

    bool NullDevice::losesIn(DriverCall call, const char* name)
    {
        ++m_state->driverCalls;
        if ( m_state->loseAt != call || m_state->loseAfter-- > 0 )
        {
            return false;
        }
        markLost(name, "the test asked for it");
        return true;
    }

    const TextureDesc* NullDevice::findTexture(TextureHandle texture) const
    {
        const NullTexture* const found = m_state->textures.find(texture);
        return found != nullptr ? &found->desc : nullptr;
    }

    const BufferDesc* NullDevice::findBuffer(BufferHandle buffer) const
    {
        const NullBuffer* const found = m_state->buffers.find(buffer);
        return found != nullptr ? &found->desc : nullptr;
    }

    bool NullDevice::hasSampler(SamplerHandle sampler) const
    {
        return m_state->samplers.find(sampler) != nullptr;
    }

    const PipelineDesc* NullDevice::findPipeline(PipelineHandle pipeline) const
    {
        return m_state->pipelines.find(pipeline);
    }

    TextureHandle NullDevice::doCreateTexture(const TextureDesc& desc)
    {
        if ( losesIn(DriverCall::CreateTexture, "createTexture") )
        {
            return {};
        }
        NullTexture texture{ desc, {} };
        texture.mips.reserve(std::size_t{ desc.layers } * desc.mipLevels);
        for ( std::uint32_t layer = 0; layer < desc.layers; ++layer )
        {
            for ( std::uint32_t mip = 0; mip < desc.mipLevels; ++mip )
            {
                texture.mips.emplace_back(rowBytes(desc, mip) * mipDimension(desc.height, mip));
            }
        }
        const std::optional<TextureHandle> handle = m_state->textures.insert(std::move(texture));
        if ( !handle.has_value() )
        {
            warnExhausted("createTexture");
            return {};
        }
        return *handle;
    }

    void NullDevice::doDestroyTexture(TextureHandle texture)
    {
        ++m_state->driverCalls;
        m_state->textures.erase(texture);
    }

    bool NullDevice::doUploadTexture(TextureHandle texture, const TextureRegion& region,
        std::span<const std::byte> data)
    {
        if ( losesIn(DriverCall::UploadTexture, "uploadTexture") )
        {
            return false;
        }
        NullTexture& target = *m_state->textures.find(texture);
        const std::size_t stride = rowBytes(target.desc, region.mip);
        const std::size_t texel = bytesPerTexel(target.desc.format);
        const std::size_t length = std::size_t{ region.width } * texel;
        std::vector<std::byte>& bytes = target.mips[mipIndex(target.desc, 0, region.mip)];
        for ( std::uint32_t row = 0; row < region.height; ++row )
        {
            std::memcpy(bytes.data() + (region.y + row) * stride + region.x * texel,
                data.data() + row * length, length);
        }
        return true;
    }

    std::vector<std::byte> NullDevice::doReadTexture(TextureHandle texture, std::uint32_t mip)
    {
        if ( losesIn(DriverCall::ReadTexture, "readTexture") )
        {
            return {};
        }
        const NullTexture* const source = m_state->textures.find(texture);
        return source->mips[mipIndex(source->desc, 0, mip)];
    }

    BufferHandle NullDevice::doCreateBuffer(const BufferDesc& desc)
    {
        if ( losesIn(DriverCall::CreateBuffer, "createBuffer") )
        {
            return {};
        }
        const std::optional<BufferHandle> handle =
            m_state->buffers.insert(NullBuffer{ desc, std::vector<std::byte>(desc.size) });
        if ( !handle.has_value() )
        {
            warnExhausted("createBuffer");
            return {};
        }
        return *handle;
    }

    void NullDevice::doDestroyBuffer(BufferHandle buffer)
    {
        ++m_state->driverCalls;
        m_state->buffers.erase(buffer);
    }

    bool NullDevice::doUploadBuffer(BufferHandle buffer, std::uint32_t offset,
        std::span<const std::byte> data)
    {
        if ( losesIn(DriverCall::UploadBuffer, "uploadBuffer") )
        {
            return false;
        }
        NullBuffer& target = *m_state->buffers.find(buffer);
        std::memcpy(target.bytes.data() + offset, data.data(), data.size());
        return true;
    }

    std::vector<std::byte> NullDevice::doReadBuffer(BufferHandle buffer, std::uint32_t offset,
        std::uint32_t size)
    {
        if ( losesIn(DriverCall::ReadBuffer, "readBuffer") )
        {
            return {};
        }
        const NullBuffer& source = *m_state->buffers.find(buffer);
        const auto first = source.bytes.begin() + offset;
        return std::vector<std::byte>(first, first + size);
    }

    SamplerHandle NullDevice::doCreateSampler(const SamplerDesc& desc)
    {
        if ( losesIn(DriverCall::CreateSampler, "createSampler") )
        {
            return {};
        }
        const std::optional<SamplerHandle> handle = m_state->samplers.insert(desc);
        if ( !handle.has_value() )
        {
            warnExhausted("createSampler");
            return {};
        }
        return *handle;
    }

    void NullDevice::doDestroySampler(SamplerHandle sampler)
    {
        ++m_state->driverCalls;
        m_state->samplers.erase(sampler);
    }

    PipelineHandle NullDevice::doCreatePipeline(const PipelineDesc& desc)
    {
        if ( losesIn(DriverCall::CreatePipeline, "createPipeline") )
        {
            return {};
        }
        const std::optional<PipelineHandle> handle = m_state->pipelines.insert(desc);
        if ( !handle.has_value() )
        {
            warnExhausted("createPipeline");
            return {};
        }
        if ( m_state->record )
        {
            m_state->recorded.emplace_back(PipelineCreated{ *handle, desc });
        }
        return *handle;
    }

    void NullDevice::doDestroyPipeline(PipelineHandle pipeline)
    {
        ++m_state->driverCalls;
        m_state->pipelines.erase(pipeline);
    }

    std::uint64_t NullDevice::doBeginFrame()
    {
        return ++m_state->frame;
    }

    std::uint64_t NullDevice::currentFrame() const
    {
        return m_state->frame;
    }

    bool NullDevice::doSubmit(std::vector<Command> commands, bool drawsToSwapchain)
    {
        if ( losesIn(DriverCall::Submit, "submit") )
        {
            return false;
        }
        for ( Command& command : commands )
        {
            // Clears of texture targets, copies and buffer updates change the
            // contents in memory; the swapchain of a headless device has none,
            // and draws are not rasterized.
            if ( const auto* const begin = std::get_if<BeginPass>(&command) )
            {
                for ( const ColorAttachment& attachment : begin->desc.colorTargets )
                {
                    if ( attachment.target.isNull() || attachment.load != LoadOp::Clear )
                    {
                        continue;
                    }
                    NullTexture& target = *m_state->textures.find(attachment.target);
                    const std::array<std::byte, 8> texel =
                        encodeTexel(target.desc.format, attachment.clear);
                    const std::size_t size = bytesPerTexel(target.desc.format);
                    std::vector<std::byte>& bytes =
                        target.mips[mipIndex(target.desc, attachment.layer, attachment.mip)];
                    for ( std::size_t at = 0; at < bytes.size(); at += size )
                    {
                        std::memcpy(bytes.data() + at, texel.data(), size);
                    }
                }
            }
            else if ( const auto* const copy = std::get_if<CopyTexture>(&command) )
            {
                const NullTexture& source = *m_state->textures.find(copy->source);
                NullTexture& destination = *m_state->textures.find(copy->destination);
                const TextureRegion& region = copy->sourceRegion;
                const std::size_t texel = bytesPerTexel(source.desc.format);
                const std::size_t length = std::size_t{ region.width } * texel;
                const std::size_t sourceStride = rowBytes(source.desc, region.mip);
                const std::size_t destinationStride =
                    rowBytes(destination.desc, copy->destinationMip);
                const std::vector<std::byte>& from =
                    source.mips[mipIndex(source.desc, 0, region.mip)];
                std::vector<std::byte>& to =
                    destination.mips[mipIndex(destination.desc, 0, copy->destinationMip)];
                for ( std::uint32_t row = 0; row < region.height; ++row )
                {
                    std::memcpy(
                        to.data() + (copy->destinationY + row) * destinationStride
                            + copy->destinationX * texel,
                        from.data() + (region.y + row) * sourceStride + region.x * texel,
                        length);
                }
            }
            else if ( const auto* const update = std::get_if<UpdateBuffer>(&command) )
            {
                NullBuffer& target = *m_state->buffers.find(update->buffer);
                std::memcpy(target.bytes.data() + update->offset, update->data.data(),
                    update->data.size());
            }
            if ( m_state->record )
            {
                std::visit([this](auto& recorded) { m_state->recorded.emplace_back(std::move(recorded)); },
                    command);
            }
        }
        if ( m_state->record )
        {
            m_state->recorded.emplace_back(FrameSubmitted{ m_state->frame,
                drawsToSwapchain && m_state->info.hasSwapchain });
        }
        return true;
    }

    std::unique_ptr<NullDevice> createNullDevice(const NullDeviceDesc& desc)
    {
        return std::make_unique<NullDevice>(desc);
    }

}
