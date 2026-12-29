// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/render/SdlGpuDevice.h>

#include "SdlGpuConvert.h"
#include "SdlGpuDeviceImpl.h"
#include "SdlGpuDeviceLoss.h"

#include <babylon/log/Log.h>
#include <babylon/platform/SdlPlatform.h>
#include <babylon/platform/Window.h>
#include <babylon/render/Buffer.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace babylon::render
{
namespace
{

    // The fixed limits this backend reports on every driver: 8192 texels is
    // within what every Direct3D 12, Metal and desktop Vulkan device gives,
    // and 128 MiB is the smallest storage buffer range Vulkan allows.
    constexpr std::uint32_t kMaxTextureDimension = 8192;
    constexpr std::uint32_t kMaxTextureLayers = 256;
    constexpr std::uint32_t kMaxBufferSize = 128u * 1024u * 1024u;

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

    void warnExhausted(const char* call)
    {
        log::warning("render: {}: the device has no free slot left", call);
    }

}
}

namespace babylon::render::sdl
{

    SdlGpuDevice::SdlGpuDevice(SDL_GPUDevice* device, SDL_Window* window, DeviceInfo info)
        : m_device(device), m_window(window), m_info(std::move(info))
    {
        // The window is already claimed here. Vsync is always supported; the
        // others are what the driver offers for this window's surface.
        if ( m_window != nullptr )
        {
            m_presentModeSupport.immediate = SDL_WindowSupportsGPUPresentMode(m_device,
                m_window, SDL_GPU_PRESENTMODE_IMMEDIATE);
            m_presentModeSupport.mailbox = SDL_WindowSupportsGPUPresentMode(m_device,
                m_window, SDL_GPU_PRESENTMODE_MAILBOX);
        }
        else
        {
            // No swapchain: the two modes mean nothing but are accepted, like
            // the Null device's.
            m_presentModeSupport.immediate = true;
        }
    }

    SdlGpuDevice::~SdlGpuDevice()
    {
        // Wait for the frames still in flight before their resources go.
        while ( !isLost() && !m_inFlight.empty() )
        {
            SDL_GPUFence* const fence = m_inFlight.front();
            if ( !SDL_WaitForGPUFences(m_device, true, &fence, 1) )
            {
                reportFailure("~Device", "SDL_WaitForGPUFences failed");
            }
            release(fence);
            m_inFlight.pop_front();
        }
        // SDL's video subsystem stays up with a lost device: it holds the
        // driver library, whose threads may still run.
        if ( isLost() )
        {
            abandonDevice(m_device);
            return;
        }
        m_textures.forEach([this](SdlTexture& t) { SDL_ReleaseGPUTexture(m_device, t.texture); });
        m_buffers.forEach([this](SdlBuffer& b) { SDL_ReleaseGPUBuffer(m_device, b.buffer); });
        m_samplers.forEach([this](SdlSampler& s) { SDL_ReleaseGPUSampler(m_device, s.sampler); });
        m_pipelines.forEach([this](SdlPipeline& p)
        {
            SDL_ReleaseGPUGraphicsPipeline(m_device, p.pipeline);
        });
        if ( m_window != nullptr )
        {
            SDL_ReleaseWindowFromGPUDevice(m_device, m_window);
        }
        SDL_DestroyGPUDevice(m_device);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    const DeviceInfo& SdlGpuDevice::info() const
    {
        return m_info;
    }

    bool SdlGpuDevice::supportsFormat(TextureFormat format, TextureUsage usage) const
    {
        if ( isLost() )
        {
            return false;
        }
        if ( isDepthFormat(format) ? hasUsage(usage, TextureUsage::ColorTarget)
            : hasUsage(usage, TextureUsage::DepthTarget) )
        {
            return false;
        }
        // Vulkan has B4G4R4A4 only with blue in the top bits; SDL takes
        // VK_FORMAT_B4G4R4A4_UNORM_PACK16 and swizzles when sampling, so
        // uploads, copies and readback keep the bytes of Texture.h, but
        // clears and draws would write the components to the wrong bits.
        if ( format == TextureFormat::B4G4R4A4 && hasUsage(usage, TextureUsage::ColorTarget) )
        {
            return false;
        }
        return SDL_GPUTextureSupportsFormat(m_device, toSdl(format), SDL_GPU_TEXTURETYPE_2D,
            toSdl(usage));
    }

    PresentModeSupport SdlGpuDevice::presentModeSupport() const
    {
        return m_presentModeSupport;
    }

    PresentMode SdlGpuDevice::presentMode() const
    {
        return m_presentMode;
    }

    bool SdlGpuDevice::setPresentMode(PresentMode mode)
    {
        if ( isLost() )
        {
            return false;
        }
        if ( !m_presentModeSupport.supports(mode) )
        {
            log::warning("render: setPresentMode: {} is not supported, using vsync",
                presentModeName(mode));
            static_cast<void>(applyPresentMode(PresentMode::Vsync));
            m_presentMode = PresentMode::Vsync;
            return false;
        }
        if ( !applyPresentMode(mode) )
        {
            reportFailure("setPresentMode", std::string(presentModeName(mode)) + " failed");
            if ( isLost() )
            {
                return false;
            }
            static_cast<void>(applyPresentMode(PresentMode::Vsync));
            m_presentMode = PresentMode::Vsync;
            return false;
        }
        m_presentMode = mode;
        return true;
    }

    bool SdlGpuDevice::applyPresentMode(PresentMode mode)
    {
        if ( m_window == nullptr )
        {
            return true;
        }
        return SDL_SetGPUSwapchainParameters(m_device, m_window,
            SDL_GPU_SWAPCHAINCOMPOSITION_SDR, toSdl(mode));
    }

    const TextureDesc* SdlGpuDevice::findTexture(TextureHandle texture) const
    {
        const SdlTexture* const found = m_textures.find(texture);
        return found != nullptr ? &found->desc : nullptr;
    }

    const BufferDesc* SdlGpuDevice::findBuffer(BufferHandle buffer) const
    {
        const SdlBuffer* const found = m_buffers.find(buffer);
        return found != nullptr ? &found->desc : nullptr;
    }

    bool SdlGpuDevice::hasSampler(SamplerHandle sampler) const
    {
        return m_samplers.find(sampler) != nullptr;
    }

    const PipelineDesc* SdlGpuDevice::findPipeline(PipelineHandle pipeline) const
    {
        const SdlPipeline* const found = m_pipelines.find(pipeline);
        return found != nullptr ? &found->desc : nullptr;
    }

    TextureHandle SdlGpuDevice::doCreateTexture(const TextureDesc& desc)
    {
        const SDL_GPUTextureType type = desc.layers > 1 ? SDL_GPU_TEXTURETYPE_2D_ARRAY
            : SDL_GPU_TEXTURETYPE_2D;
        if ( desc.layers > 1 && !SDL_GPUTextureSupportsFormat(m_device, toSdl(desc.format),
            type, toSdl(desc.usage)) )
        {
            log::warning("render: createTexture: format {} is not supported for a 2D "
                "array on this device", static_cast<int>(desc.format));
            return {};
        }
        SDL_GPUTextureCreateInfo create{};
        create.type = type;
        create.format = toSdl(desc.format);
        create.usage = toSdl(desc.usage);
        create.width = desc.width;
        create.height = desc.height;
        create.layer_count_or_depth = desc.layers;
        create.num_levels = desc.mipLevels;
        create.sample_count = SDL_GPU_SAMPLECOUNT_1;
        SDL_GPUTexture* const texture = SDL_CreateGPUTexture(m_device, &create);
        if ( texture == nullptr )
        {
            reportFailure("createTexture", "SDL_CreateGPUTexture failed");
            return {};
        }
        const std::optional<TextureHandle> handle = m_textures.insert(SdlTexture{ desc, texture });
        if ( !handle.has_value() )
        {
            SDL_ReleaseGPUTexture(m_device, texture);
            warnExhausted("createTexture");
            return {};
        }
        return *handle;
    }

    void SdlGpuDevice::doDestroyTexture(TextureHandle texture)
    {
        SDL_ReleaseGPUTexture(m_device, m_textures.find(texture)->texture);
        m_textures.erase(texture);
    }

    bool SdlGpuDevice::doUploadTexture(TextureHandle texture, const TextureRegion& region,
        std::span<const std::byte> data)
    {
        SDL_GPUTexture* const target = m_textures.find(texture)->texture;
        return upload("uploadTexture", data, [&](SDL_GPUCopyPass* pass,
            SDL_GPUTransferBuffer* transfer)
        {
            SDL_GPUTextureTransferInfo source{};
            source.transfer_buffer = transfer;
            source.pixels_per_row = region.width;
            source.rows_per_layer = region.height;
            SDL_GPUTextureRegion destination{};
            destination.texture = target;
            destination.mip_level = region.mip;
            destination.x = region.x;
            destination.y = region.y;
            destination.w = region.width;
            destination.h = region.height;
            destination.d = 1;
            SDL_UploadToGPUTexture(pass, &source, &destination, false);
        });
    }

    std::vector<std::byte> SdlGpuDevice::doReadTexture(TextureHandle texture, std::uint32_t mip)
    {
        const SdlTexture& source = *m_textures.find(texture);
        const std::uint32_t width = mipDimension(source.desc.width, mip);
        const std::uint32_t height = mipDimension(source.desc.height, mip);
        const std::size_t size = std::size_t{ width } * height * bytesPerTexel(source.desc.format);
        return download("readTexture", size, [&](SDL_GPUCopyPass* pass,
            SDL_GPUTransferBuffer* transfer)
        {
            SDL_GPUTextureRegion region{};
            region.texture = source.texture;
            region.mip_level = mip;
            region.w = width;
            region.h = height;
            region.d = 1;
            SDL_GPUTextureTransferInfo destination{};
            destination.transfer_buffer = transfer;
            destination.pixels_per_row = width;
            destination.rows_per_layer = height;
            SDL_DownloadFromGPUTexture(pass, &region, &destination);
        });
    }

    BufferHandle SdlGpuDevice::doCreateBuffer(const BufferDesc& desc)
    {
        SDL_GPUBufferCreateInfo create{};
        create.usage = toSdl(desc.usage);
        create.size = desc.size;
        SDL_GPUBuffer* const buffer = SDL_CreateGPUBuffer(m_device, &create);
        if ( buffer == nullptr )
        {
            reportFailure("createBuffer", "SDL_CreateGPUBuffer failed");
            return {};
        }
        const std::optional<BufferHandle> handle = m_buffers.insert(SdlBuffer{ desc, buffer });
        if ( !handle.has_value() )
        {
            SDL_ReleaseGPUBuffer(m_device, buffer);
            warnExhausted("createBuffer");
            return {};
        }
        return *handle;
    }

    void SdlGpuDevice::doDestroyBuffer(BufferHandle buffer)
    {
        SDL_ReleaseGPUBuffer(m_device, m_buffers.find(buffer)->buffer);
        m_buffers.erase(buffer);
    }

    bool SdlGpuDevice::doUploadBuffer(BufferHandle buffer, std::uint32_t offset,
        std::span<const std::byte> data)
    {
        SDL_GPUBuffer* const target = m_buffers.find(buffer)->buffer;
        return upload("uploadBuffer", data, [&](SDL_GPUCopyPass* pass,
            SDL_GPUTransferBuffer* transfer)
        {
            const SDL_GPUTransferBufferLocation source{ transfer, 0 };
            const SDL_GPUBufferRegion destination{ target, offset,
                static_cast<Uint32>(data.size()) };
            SDL_UploadToGPUBuffer(pass, &source, &destination, false);
        });
    }

    std::vector<std::byte> SdlGpuDevice::doReadBuffer(BufferHandle buffer, std::uint32_t offset,
        std::uint32_t size)
    {
        SDL_GPUBuffer* const source = m_buffers.find(buffer)->buffer;
        return download("readBuffer", size, [&](SDL_GPUCopyPass* pass,
            SDL_GPUTransferBuffer* transfer)
        {
            const SDL_GPUBufferRegion region{ source, offset, size };
            const SDL_GPUTransferBufferLocation destination{ transfer, 0 };
            SDL_DownloadFromGPUBuffer(pass, &region, &destination);
        });
    }

    SamplerHandle SdlGpuDevice::doCreateSampler(const SamplerDesc& desc)
    {
        // SDL GPU names no per-device anisotropy limit, so the highest the
        // render interface offers is used as the clamp. A NaN or a value
        // below 1 turns the feature off.
        float anisotropy = desc.maxAnisotropy;
        if ( !(anisotropy >= 1.0f) )
        {
            anisotropy = 1.0f;
        }
        else if ( anisotropy > 16.0f )
        {
            anisotropy = 16.0f;
        }

        SDL_GPUSamplerCreateInfo create{};
        create.min_filter = toSdl(desc.minFilter);
        create.mag_filter = toSdl(desc.magFilter);
        create.mipmap_mode = desc.mipFilter == Filter::Linear
            ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
        create.address_mode_u = toSdl(desc.addressU);
        create.address_mode_v = toSdl(desc.addressV);
        create.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        create.max_anisotropy = anisotropy;
        create.enable_anisotropy = anisotropy > 1.0f;
        create.compare_op = desc.compare.has_value() ? toSdl(*desc.compare)
            : SDL_GPU_COMPAREOP_ALWAYS;
        create.enable_compare = desc.compare.has_value();
        create.min_lod = 0.0f;
        create.max_lod = 1000.0f;   // every mip the texture has
        SDL_GPUSampler* const sampler = SDL_CreateGPUSampler(m_device, &create);
        if ( sampler == nullptr )
        {
            reportFailure("createSampler", "SDL_CreateGPUSampler failed");
            return {};
        }
        const std::optional<SamplerHandle> handle = m_samplers.insert(SdlSampler{ sampler });
        if ( !handle.has_value() )
        {
            SDL_ReleaseGPUSampler(m_device, sampler);
            warnExhausted("createSampler");
            return {};
        }
        return *handle;
    }

    void SdlGpuDevice::doDestroySampler(SamplerHandle sampler)
    {
        SDL_ReleaseGPUSampler(m_device, m_samplers.find(sampler)->sampler);
        m_samplers.erase(sampler);
    }

    SDL_GPUShader* SdlGpuDevice::createShader(const ShaderDesc& shader, SDL_GPUShaderStage stage)
    {
        const auto blob = std::find_if(shader.blobs.begin(), shader.blobs.end(),
            [this](const ShaderBlob& b) { return hasFormat(m_info.shaderFormats, b.format); });
        SDL_GPUShaderCreateInfo create{};
        create.code_size = blob->code.size();
        create.code = reinterpret_cast<const Uint8*>(blob->code.data());
        create.entrypoint = blob->entryPoint.c_str();
        create.format = toSdl(blob->format);
        create.stage = stage;
        create.num_samplers = shader.textureCount;
        create.num_uniform_buffers = shader.uniformCount;
        create.num_storage_buffers = shader.storageBufferCount;
        SDL_GPUShader* const result = SDL_CreateGPUShader(m_device, &create);
        if ( result == nullptr )
        {
            reportFailure("createPipeline", stage == SDL_GPU_SHADERSTAGE_VERTEX
                ? "the vertex shader was refused" : "the fragment shader was refused");
        }
        return result;
    }

    PipelineHandle SdlGpuDevice::doCreatePipeline(const PipelineDesc& desc)
    {
        SDL_GPUShader* const vertex = createShader(desc.vertexShader, SDL_GPU_SHADERSTAGE_VERTEX);
        if ( vertex == nullptr )
        {
            return {};
        }
        SDL_GPUShader* const fragment =
            createShader(desc.fragmentShader, SDL_GPU_SHADERSTAGE_FRAGMENT);
        if ( fragment == nullptr )
        {
            release(vertex);
            return {};
        }

        std::vector<SDL_GPUVertexBufferDescription> buffers;
        for ( std::uint32_t slot = 0; slot < desc.vertexLayout.bufferStrides.size(); ++slot )
        {
            SDL_GPUVertexBufferDescription buffer{};
            buffer.slot = slot;
            buffer.pitch = desc.vertexLayout.bufferStrides[slot];
            buffer.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
            buffers.push_back(buffer);
        }
        std::vector<SDL_GPUVertexAttribute> attributes;
        for ( const VertexAttribute& attribute : desc.vertexLayout.attributes )
        {
            attributes.push_back(SDL_GPUVertexAttribute{ attribute.location,
                attribute.bufferSlot, toSdl(attribute.format), attribute.offset });
        }
        std::vector<SDL_GPUColorTargetDescription> targets;
        for ( const ColorTargetDesc& target : desc.colorTargets )
        {
            SDL_GPUColorTargetDescription color{};
            color.format = toSdl(target.format);
            color.blend_state.enable_blend = target.blend.enabled;
            color.blend_state.src_color_blendfactor = toSdl(target.blend.srcColor);
            color.blend_state.dst_color_blendfactor = toSdl(target.blend.dstColor);
            color.blend_state.color_blend_op = toSdl(target.blend.colorOp);
            color.blend_state.src_alpha_blendfactor = toSdl(target.blend.srcAlpha);
            color.blend_state.dst_alpha_blendfactor = toSdl(target.blend.dstAlpha);
            color.blend_state.alpha_blend_op = toSdl(target.blend.alphaOp);
            targets.push_back(color);
        }

        SDL_GPUGraphicsPipelineCreateInfo create{};
        create.vertex_shader = vertex;
        create.fragment_shader = fragment;
        create.vertex_input_state.vertex_buffer_descriptions = buffers.data();
        create.vertex_input_state.num_vertex_buffers = static_cast<Uint32>(buffers.size());
        create.vertex_input_state.vertex_attributes = attributes.data();
        create.vertex_input_state.num_vertex_attributes = static_cast<Uint32>(attributes.size());
        create.primitive_type = toSdl(desc.primitive);
        create.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        create.rasterizer_state.cull_mode = toSdl(desc.cull);
        create.rasterizer_state.front_face = toSdl(desc.frontFace);
        create.rasterizer_state.depth_bias_constant_factor = desc.depth.depthBiasConstant;
        create.rasterizer_state.depth_bias_clamp = desc.depth.depthBiasClamp;
        create.rasterizer_state.depth_bias_slope_factor = desc.depth.depthBiasSlope;
        create.rasterizer_state.enable_depth_bias = desc.depth.depthBiasConstant != 0.0f
            || desc.depth.depthBiasSlope != 0.0f || desc.depth.depthBiasClamp != 0.0f;
        // SDL3 GPU has no query for depth-clamp support. The device is
        // created with SDL's default feature set, which enables depth
        // clamping, so false is honored on the backends that implement it;
        // one without it keeps clipping (SDL's D3D12 backend clamps even
        // with clip on). See PipelineDesc::depthClip.
        create.rasterizer_state.enable_depth_clip = desc.depthClip;
        create.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
        // Stencil is not part of the interface: always pass, keep.
        const SDL_GPUStencilOpState keep{ SDL_GPU_STENCILOP_KEEP, SDL_GPU_STENCILOP_KEEP,
            SDL_GPU_STENCILOP_KEEP, SDL_GPU_COMPAREOP_ALWAYS };
        create.depth_stencil_state.compare_op = toSdl(desc.depth.compare);
        create.depth_stencil_state.back_stencil_state = keep;
        create.depth_stencil_state.front_stencil_state = keep;
        create.depth_stencil_state.enable_depth_test = desc.depth.testEnabled;
        create.depth_stencil_state.enable_depth_write = desc.depth.writeEnabled;
        create.target_info.color_target_descriptions = targets.data();
        create.target_info.num_color_targets = static_cast<Uint32>(targets.size());
        create.target_info.has_depth_stencil_target = desc.depthFormat.has_value();
        create.target_info.depth_stencil_format = desc.depthFormat.has_value()
            ? toSdl(*desc.depthFormat) : SDL_GPU_TEXTUREFORMAT_INVALID;

        SDL_GPUGraphicsPipeline* const pipeline = SDL_CreateGPUGraphicsPipeline(m_device, &create);
        // The pipeline keeps what it needs of the shaders.
        release(vertex);
        release(fragment);
        if ( pipeline == nullptr )
        {
            reportFailure("createPipeline", "SDL_CreateGPUGraphicsPipeline failed");
            return {};
        }
        const std::optional<PipelineHandle> handle =
            m_pipelines.insert(SdlPipeline{ desc, pipeline });
        if ( !handle.has_value() )
        {
            SDL_ReleaseGPUGraphicsPipeline(m_device, pipeline);
            warnExhausted("createPipeline");
            return {};
        }
        return *handle;
    }

    void SdlGpuDevice::doDestroyPipeline(PipelineHandle pipeline)
    {
        SDL_ReleaseGPUGraphicsPipeline(m_device, m_pipelines.find(pipeline)->pipeline);
        m_pipelines.erase(pipeline);
    }

    std::uint64_t SdlGpuDevice::doBeginFrame()
    {
        return ++m_frame;
    }

    std::uint64_t SdlGpuDevice::currentFrame() const
    {
        return m_frame;
    }

    SDL_GPUTransferBuffer* SdlGpuDevice::createTransferBuffer(const char* call, std::size_t size,
        SDL_GPUTransferBufferUsage usage)
    {
        if ( size > std::numeric_limits<Uint32>::max() )
        {
            log::warning("render: {}: {} bytes are more than one transfer can carry",
                call, size);
            return nullptr;
        }
        SDL_GPUTransferBufferCreateInfo create{};
        create.usage = usage;
        create.size = static_cast<Uint32>(size);
        SDL_GPUTransferBuffer* const transfer = SDL_CreateGPUTransferBuffer(m_device, &create);
        if ( transfer == nullptr )
        {
            reportFailure(call, "SDL_CreateGPUTransferBuffer failed");
        }
        return transfer;
    }

    bool SdlGpuDevice::upload(const char* call, std::span<const std::byte> data, const CopyRecorder& record)
    {
        SDL_GPUTransferBuffer* const transfer =
            createTransferBuffer(call, data.size(), SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
        if ( transfer == nullptr )
        {
            return false;
        }
        void* const mapped = SDL_MapGPUTransferBuffer(m_device, transfer, false);
        if ( mapped == nullptr )
        {
            reportFailure(call, "SDL_MapGPUTransferBuffer failed");
            release(transfer);
            return false;
        }
        std::memcpy(mapped, data.data(), data.size());
        SDL_UnmapGPUTransferBuffer(m_device, transfer);

        SDL_GPUCommandBuffer* const commands = SDL_AcquireGPUCommandBuffer(m_device);
        if ( commands == nullptr )
        {
            reportFailure(call, "SDL_AcquireGPUCommandBuffer failed");
            release(transfer);
            return false;
        }
        SDL_GPUCopyPass* const pass = SDL_BeginGPUCopyPass(commands);
        record(pass, transfer);
        SDL_EndGPUCopyPass(pass);
        const bool submitted = SDL_SubmitGPUCommandBuffer(commands);
        if ( !submitted )
        {
            reportFailure(call, "SDL_SubmitGPUCommandBuffer failed");
        }
        // Released once the GPU is done with it.
        release(transfer);
        return submitted;
    }

    std::vector<std::byte> SdlGpuDevice::download(const char* call, std::size_t size,
        const CopyRecorder& record)
    {
        SDL_GPUTransferBuffer* const transfer =
            createTransferBuffer(call, size, SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD);
        if ( transfer == nullptr )
        {
            return {};
        }
        SDL_GPUCommandBuffer* const commands = SDL_AcquireGPUCommandBuffer(m_device);
        if ( commands == nullptr )
        {
            reportFailure(call, "SDL_AcquireGPUCommandBuffer failed");
            release(transfer);
            return {};
        }
        SDL_GPUCopyPass* const pass = SDL_BeginGPUCopyPass(commands);
        record(pass, transfer);
        SDL_EndGPUCopyPass(pass);
        SDL_GPUFence* const fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
        if ( fence == nullptr )
        {
            reportFailure(call, "submitting the download failed");
            release(transfer);
            return {};
        }
        if ( !SDL_WaitForGPUFences(m_device, true, &fence, 1) )
        {
            reportFailure(call, "waiting for the download failed");
            release(fence);
            release(transfer);
            return {};
        }
        release(fence);
        // Losing the device ends that wait too, on Direct3D 12 without an
        // error. SDL would then map the buffer to a pointer it never set.
        if ( const std::optional<std::string> answer = askForDeviceLoss(m_device) )
        {
            markLost(call, "waiting for the download ended: " + *answer);
            return {};
        }
        const void* const mapped = SDL_MapGPUTransferBuffer(m_device, transfer, false);
        if ( mapped == nullptr )
        {
            reportFailure(call, "SDL_MapGPUTransferBuffer failed");
            release(transfer);
            return {};
        }
        const auto* const first = static_cast<const std::byte*>(mapped);
        std::vector<std::byte> bytes(first, first + size);
        SDL_UnmapGPUTransferBuffer(m_device, transfer);
        release(transfer);
        return bytes;
    }

}

namespace babylon::render
{
namespace
{

    using sdl::fromSdl;
    using sdl::fromSdlSwapchain;
    using sdl::SdlGpuDevice;

    std::string lowercase(const char* text)
    {
        std::string result = text != nullptr ? text : "unknown";
        for ( char& c : result )
        {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return result;
    }

    // Fills in the names of the card and its driver. Vulkan reports the
    // driver's own version text separately from the encoded number, which
    // only some vendors make readable; both are kept when they differ.
    void describeAdapter(SDL_GPUDevice* device, DeviceInfo& info)
    {
        const SDL_PropertiesID properties = SDL_GetGPUDeviceProperties(device);
        const auto text = [properties](const char* name)
        {
            return std::string(SDL_GetStringProperty(properties, name, ""));
        };
        info.adapterName = text(SDL_PROP_GPU_DEVICE_NAME_STRING);
        info.driverName = text(SDL_PROP_GPU_DEVICE_DRIVER_NAME_STRING);
        info.driverVersion = text(SDL_PROP_GPU_DEVICE_DRIVER_INFO_STRING);
        const std::string number = text(SDL_PROP_GPU_DEVICE_DRIVER_VERSION_STRING);
        if ( info.driverVersion.empty() )
        {
            info.driverVersion = number;
        }
        else if ( !number.empty() && info.driverVersion.find(number) == std::string::npos )
        {
            info.driverVersion += " (" + number + ")";
        }
    }

}

    std::unique_ptr<Device> createSdlGpuDevice(platform::Window* window)
    {
        SDL_Window* sdlWindow = nullptr;
        if ( window != nullptr )
        {
            sdlWindow = platform::sdlWindowOf(*window);
            if ( sdlWindow == nullptr )
            {
                log::warning("render: createSdlGpuDevice: the window is not one of the SDL "
                    "platform's");
                return nullptr;
            }
        }
        // SDL GPU picks its driver through the video subsystem, even
        // without a window; the count keeps it up while the device lives.
        if ( !SDL_InitSubSystem(SDL_INIT_VIDEO) )
        {
            log::warning("render: createSdlGpuDevice: initializing SDL video failed: {}",
                SDL_GetError());
            return nullptr;
        }
        SDL_GPUDevice* const device = SDL_CreateGPUDevice(
            SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL,
            false, nullptr);
        if ( device == nullptr )
        {
            log::warning("render: createSdlGpuDevice: no GPU device: {}", SDL_GetError());
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            return nullptr;
        }

        DeviceInfo info;
        info.backend = "sdl-gpu " + lowercase(SDL_GetGPUDeviceDriver(device));
        info.shaderFormats = fromSdl(SDL_GetGPUShaderFormats(device));
        info.hasSwapchain = sdlWindow != nullptr;
        info.swapchainFormat = TextureFormat::Bgra8;
        info.limits = DeviceLimits{ kMaxTextureDimension, kMaxTextureLayers, kMaxBufferSize };
        describeAdapter(device, info);
        if ( sdlWindow != nullptr )
        {
            if ( !SDL_ClaimWindowForGPUDevice(device, sdlWindow) )
            {
                // Without the window, which isn't this device's. Its
                // destructor cleans up, or leaves a lost device alone.
                auto unclaimed = std::make_unique<SdlGpuDevice>(device, nullptr, std::move(info));
                unclaimed->reportFailure("createSdlGpuDevice", "claiming the window failed");
                return unclaimed->isLost() ? std::move(unclaimed) : nullptr;
            }
            const SDL_GPUTextureFormat sdlFormat = SDL_GetGPUSwapchainTextureFormat(device, sdlWindow);
            const std::optional<TextureFormat> format = fromSdlSwapchain(sdlFormat);
            if ( !format.has_value() )
            {
                log::warning("render: createSdlGpuDevice: the swapchain has SDL format {}, "
                    "neither BGRA8 nor RGBA8", static_cast<int>(sdlFormat));
                SDL_ReleaseWindowFromGPUDevice(device, sdlWindow);
                SDL_DestroyGPUDevice(device);
                SDL_QuitSubSystem(SDL_INIT_VIDEO);
                return nullptr;
            }
            info.swapchainFormat = *format;
        }
        return std::make_unique<SdlGpuDevice>(device, sdlWindow, std::move(info));
    }

}
