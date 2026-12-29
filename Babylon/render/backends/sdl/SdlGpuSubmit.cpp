// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The frame submit of the SDL GPU device.

#include "SdlGpuConvert.h"
#include "SdlGpuDeviceImpl.h"

#include <babylon/log/Log.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Texture.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_rect.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <variant>
#include <vector>

namespace babylon::render::sdl
{

    // Sends the uploads made before this frame, then translates the checked
    // frame into one SDL command buffer. Copies and buffer updates between
    // passes share a copy pass, which ends before the next render pass begins.
    // A pass to the swapchain of a headless device, or of a window that has no
    // image (minimized), is skipped whole. Without a swapchain acquisition to
    // throttle submits, at most kMaxFramesInFlight submits run ahead of the CPU.
    // Returns false, having logged one warning, when the command buffer could not
    // be acquired or submitted; a minimized window is not a failure. When the
    // device turns out to be lost, it stops right there: the command buffer is
    // left as it is, neither submitted nor cancelled, because SDL's Direct3D 12
    // backend crashes on the next uniforms it can't get a buffer for.
    bool SdlGpuDevice::doSubmit(std::vector<Command> commands, bool drawsToSwapchain)
    {
        (void)drawsToSwapchain;   // presenting is part of submitting the acquired image
        // Before anything that can end this early. Without its uploads the
        // frame still runs, with old contents; the one warning said why.
        if ( !m_uploads.send("submit") && isLost() )
        {
            return false;
        }
        SDL_ClearError();         // an old text must not explain a new failure
        SDL_GPUCommandBuffer* const buffer = SDL_AcquireGPUCommandBuffer(m_device);
        if ( buffer == nullptr )
        {
            reportFailure("submit", "SDL_AcquireGPUCommandBuffer failed");
            return false;
        }

        // Every updateBuffer's bytes go into one transfer buffer, at offsets
        // in list order, before anything is recorded.
        std::size_t staged = 0;
        std::vector<std::size_t> stagedOffsets;
        for ( const Command& command : commands )
        {
            if ( const auto* const update = std::get_if<UpdateBuffer>(&command) )
            {
                stagedOffsets.push_back(staged);
                staged += update->data.size();
            }
        }
        SDL_GPUTransferBuffer* transfer = nullptr;
        if ( staged > 0 )
        {
            transfer = createTransferBuffer("submit", staged, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
            auto* const mapped = transfer != nullptr
                ? static_cast<std::byte*>(SDL_MapGPUTransferBuffer(m_device, transfer, false))
                : nullptr;
            if ( transfer != nullptr && mapped == nullptr )
            {
                reportFailure("submit", "SDL_MapGPUTransferBuffer failed");
                release(transfer);
                transfer = nullptr;
            }
            if ( isLost() )
            {
                return false;
            }
            if ( mapped != nullptr )
            {
                std::size_t next = 0;
                for ( const Command& command : commands )
                {
                    if ( const auto* const update = std::get_if<UpdateBuffer>(&command) )
                    {
                        std::memcpy(mapped + stagedOffsets[next++], update->data.data(),
                            update->data.size());
                    }
                }
                SDL_UnmapGPUTransferBuffer(m_device, transfer);
            }
            // Without a transfer buffer the frame runs without its updates;
            // the one warning above said why.
        }

        SDL_GPUCopyPass* copyPass = nullptr;
        SDL_GPURenderPass* renderPass = nullptr;
        bool skipping = false;   // inside a pass that draws nothing
        bool acquired = false;
        SDL_GPUTexture* swapchain = nullptr;
        std::size_t nextUpdate = 0;

        const auto openCopyPass = [&]
        {
            if ( copyPass == nullptr )
            {
                copyPass = SDL_BeginGPUCopyPass(buffer);
            }
            return copyPass;
        };
        const auto closeCopyPass = [&]
        {
            if ( copyPass != nullptr )
            {
                SDL_EndGPUCopyPass(copyPass);
                copyPass = nullptr;
            }
        };

        for ( const Command& command : commands )
        {
            if ( const auto* const begin = std::get_if<BeginPass>(&command) )
            {
                closeCopyPass();
                const bool toSwapchain = !begin->desc.colorTargets.empty()
                    && begin->desc.colorTargets[0].target.isNull();
                if ( toSwapchain && m_window != nullptr && !acquired )
                {
                    acquired = true;
                    if ( !SDL_WaitAndAcquireGPUSwapchainTexture(buffer, m_window, &swapchain,
                        nullptr, nullptr) )
                    {
                        reportFailure("submit", "acquiring the swapchain image failed");
                        if ( isLost() )
                        {
                            return false;
                        }
                        swapchain = nullptr;
                    }
                }
                if ( toSwapchain && swapchain == nullptr )
                {
                    skipping = true;
                    continue;
                }
                std::vector<SDL_GPUColorTargetInfo> colors;
                for ( const ColorAttachment& attachment : begin->desc.colorTargets )
                {
                    SDL_GPUColorTargetInfo color{};
                    color.texture = attachment.target.isNull() ? swapchain
                        : m_textures.find(attachment.target)->texture;
                    color.mip_level = attachment.mip;
                    color.layer_or_depth_plane = attachment.layer;
                    color.clear_color = SDL_FColor{ attachment.clear.r, attachment.clear.g,
                        attachment.clear.b, attachment.clear.a };
                    color.load_op = toSdl(attachment.load);
                    color.store_op = toSdl(attachment.store);
                    colors.push_back(color);
                }
                SDL_GPUDepthStencilTargetInfo depth{};
                if ( begin->desc.depthTarget.has_value() )
                {
                    const DepthAttachment& attachment = *begin->desc.depthTarget;
                    const SdlTexture& texture = *m_textures.find(attachment.target);
                    depth.texture = texture.texture;
                    depth.layer = static_cast<Uint8>(attachment.layer);
                    depth.clear_depth = attachment.clearDepth;
                    depth.load_op = toSdl(attachment.load);
                    depth.store_op = toSdl(attachment.store);
                    // D32F has no stencil, D24S8's follows the depth.
                    const bool stencil = texture.desc.format == TextureFormat::D24S8;
                    depth.stencil_load_op = stencil ? depth.load_op : SDL_GPU_LOADOP_DONT_CARE;
                    depth.stencil_store_op = stencil ? depth.store_op : SDL_GPU_STOREOP_DONT_CARE;
                    depth.clear_stencil = attachment.clearStencil;
                }
                renderPass = SDL_BeginGPURenderPass(buffer, colors.data(),
                    static_cast<Uint32>(colors.size()),
                    begin->desc.depthTarget.has_value() ? &depth : nullptr);
                if ( renderPass == nullptr )
                {
                    reportFailure("submit", "SDL_BeginGPURenderPass failed");
                    skipping = true;
                }
                if ( isLost() || lostSilently("submit") )
                {
                    return false;
                }
                continue;
            }
            if ( std::holds_alternative<EndPass>(command) )
            {
                if ( renderPass != nullptr )
                {
                    SDL_EndGPURenderPass(renderPass);
                    renderPass = nullptr;
                }
                skipping = false;
                continue;
            }
            if ( const auto* const copy = std::get_if<CopyTexture>(&command) )
            {
                const TextureRegion& region = copy->sourceRegion;
                const SDL_GPUTextureLocation source{ m_textures.find(copy->source)->texture,
                    region.mip, 0, region.x, region.y, 0 };
                const SDL_GPUTextureLocation destination{
                    m_textures.find(copy->destination)->texture, copy->destinationMip, 0,
                    copy->destinationX, copy->destinationY, 0 };
                SDL_CopyGPUTextureToTexture(openCopyPass(), &source, &destination, region.width,
                    region.height, 1, false);
                continue;
            }
            if ( const auto* const update = std::get_if<UpdateBuffer>(&command) )
            {
                const std::size_t at = stagedOffsets[nextUpdate++];
                if ( transfer == nullptr )
                {
                    continue;
                }
                const SDL_GPUTransferBufferLocation source{ transfer, static_cast<Uint32>(at) };
                const SDL_GPUBufferRegion destination{ m_buffers.find(update->buffer)->buffer,
                    update->offset, static_cast<Uint32>(update->data.size()) };
                SDL_UploadToGPUBuffer(openCopyPass(), &source, &destination, false);
                continue;
            }

            // Everything else is a render command inside a pass.
            if ( skipping || renderPass == nullptr )
            {
                continue;
            }
            if ( const auto* const set = std::get_if<SetPipeline>(&command) )
            {
                SDL_BindGPUGraphicsPipeline(renderPass, m_pipelines.find(set->pipeline)->pipeline);
                // Direct3D 12 gets the uniform buffers here.
                if ( lostSilently("submit") )
                {
                    return false;
                }
            }
            else if ( const auto* const viewport = std::get_if<SetViewport>(&command) )
            {
                const Viewport& v = viewport->viewport;
                const SDL_GPUViewport sdlViewport{ v.x, v.y, v.width, v.height, v.minDepth,
                    v.maxDepth };
                SDL_SetGPUViewport(renderPass, &sdlViewport);
            }
            else if ( const auto* const scissor = std::get_if<SetScissor>(&command) )
            {
                // SDL_Rect is signed, and x + width must not overflow.
                constexpr std::uint32_t maxInt = std::numeric_limits<int>::max();
                const ScissorRect& r = scissor->rect;
                const std::uint32_t x = std::min(r.x, maxInt);
                const std::uint32_t y = std::min(r.y, maxInt);
                const SDL_Rect rect{ static_cast<int>(x), static_cast<int>(y),
                    static_cast<int>(std::min(r.width, maxInt - x)),
                    static_cast<int>(std::min(r.height, maxInt - y)) };
                SDL_SetGPUScissor(renderPass, &rect);
            }
            else if ( const auto* const bind = std::get_if<BindVertexBuffer>(&command) )
            {
                const SDL_GPUBufferBinding binding{ m_buffers.find(bind->buffer)->buffer,
                    bind->offset };
                SDL_BindGPUVertexBuffers(renderPass, bind->slot, &binding, 1);
            }
            else if ( const auto* const bindIndex = std::get_if<BindIndexBuffer>(&command) )
            {
                const SDL_GPUBufferBinding binding{ m_buffers.find(bindIndex->buffer)->buffer,
                    bindIndex->offset };
                SDL_BindGPUIndexBuffer(renderPass, &binding,
                    bindIndex->type == IndexType::Uint16 ? SDL_GPU_INDEXELEMENTSIZE_16BIT
                        : SDL_GPU_INDEXELEMENTSIZE_32BIT);
            }
            else if ( const auto* const bindTexture = std::get_if<BindTexture>(&command) )
            {
                const SDL_GPUTextureSamplerBinding binding{
                    m_textures.find(bindTexture->texture)->texture,
                    m_samplers.find(bindTexture->sampler)->sampler };
                if ( bindTexture->stage == ShaderStage::Vertex )
                {
                    SDL_BindGPUVertexSamplers(renderPass, bindTexture->slot, &binding, 1);
                }
                else
                {
                    SDL_BindGPUFragmentSamplers(renderPass, bindTexture->slot, &binding, 1);
                }
            }
            else if ( const auto* const bindStorage = std::get_if<BindStorageBuffer>(&command) )
            {
                // SDL keeps bindings beyond what the pipeline's shaders
                // declare and passes on only the declared ones.
                SDL_GPUBuffer* const storage = m_buffers.find(bindStorage->buffer)->buffer;
                if ( bindStorage->stage == ShaderStage::Vertex )
                {
                    SDL_BindGPUVertexStorageBuffers(renderPass, bindStorage->slot, &storage, 1);
                }
                else
                {
                    SDL_BindGPUFragmentStorageBuffers(renderPass, bindStorage->slot, &storage, 1);
                }
            }
            else if ( const auto* const push = std::get_if<PushUniforms>(&command) )
            {
                const auto size = static_cast<Uint32>(push->data.size());
                if ( push->stage == ShaderStage::Vertex )
                {
                    SDL_PushGPUVertexUniformData(buffer, push->slot, push->data.data(), size);
                }
                else
                {
                    SDL_PushGPUFragmentUniformData(buffer, push->slot, push->data.data(), size);
                }
            }
            else if ( const auto* const draw = std::get_if<Draw>(&command) )
            {
                SDL_DrawGPUPrimitives(renderPass, draw->vertexCount, 1, draw->firstVertex, 0);
            }
            else if ( const auto* const drawIndexed = std::get_if<DrawIndexed>(&command) )
            {
                SDL_DrawGPUIndexedPrimitives(renderPass, drawIndexed->indexCount, 1,
                    drawIndexed->firstIndex, drawIndexed->vertexOffset, 0);
            }
        }
        closeCopyPass();
        if ( lostSilently("submit") )
        {
            return false;
        }

        bool submitted = true;
        // Submitting the buffer that acquired the swapchain image presents it. A window with no
        // image (minimized) acquired none, so it takes the fenced path to bound submits in flight.
        if ( swapchain != nullptr )
        {
            if ( !SDL_SubmitGPUCommandBuffer(buffer) )
            {
                reportFailure("submit", "SDL_SubmitGPUCommandBuffer failed");
                submitted = false;
            }
        }
        else
        {
            SDL_GPUFence* const fence = SDL_SubmitGPUCommandBufferAndAcquireFence(buffer);
            if ( fence == nullptr )
            {
                reportFailure("submit", "SDL_SubmitGPUCommandBufferAndAcquireFence failed");
                submitted = false;
            }
            else
            {
                m_inFlight.push_back(fence);
                while ( m_inFlight.size() > kMaxFramesInFlight )
                {
                    SDL_GPUFence* const oldest = m_inFlight.front();
                    if ( !SDL_WaitForGPUFences(m_device, true, &oldest, 1) )
                    {
                        reportFailure("submit", "SDL_WaitForGPUFences failed");
                        if ( isLost() )
                        {
                            return false;
                        }
                    }
                    SDL_ReleaseGPUFence(m_device, oldest);
                    m_inFlight.pop_front();
                }
            }
        }
        if ( transfer != nullptr )
        {
            release(transfer);
        }
        return submitted;
    }

}
