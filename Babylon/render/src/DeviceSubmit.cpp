// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The submit of the render device: every command of a frame is checked against
// the live resources before the backend gets the list.

#include "DeviceChecks.h"

#include <babylon/log/Log.h>
#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Texture.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace babylon::render
{

    using detail::checkRegion;
    using detail::describe;

namespace
{

    std::uint32_t indexSize(IndexType type)
    {
        return type == IndexType::Uint16 ? 2 : 4;
    }

    // The state of the pass being checked in Device::submit().
    struct PassCheck
    {
        bool open = false;
        bool dropped = false;    // beginPass was dropped: drop all until endPass
        bool poisoned = false;   // a command was dropped: drop the pass's later draws
        std::vector<TextureFormat> colorFormats;
        std::optional<TextureFormat> depthFormat;
        const PipelineDesc* pipeline = nullptr;
        std::array<const BufferDesc*, kMaxVertexBuffers> vertexBuffers{};
        std::array<std::uint32_t, kMaxVertexBuffers> vertexOffsets{};
        const BufferDesc* indexBuffer = nullptr;
        std::uint32_t indexOffset = 0;
        IndexType indexType = IndexType::Uint16;
        // Per stage (ShaderStage as index), one bit per slot: the texture
        // slots bound, the uniform slots pushed and the storage buffer slots
        // bound since the pass began.
        std::array<std::uint32_t, 2> boundTextures{};
        std::array<std::uint32_t, 2> pushedUniforms{};
        std::array<std::uint32_t, 2> boundStorageBuffers{};
    };

    std::size_t stageIndex(ShaderStage stage)
    {
        return stage == ShaderStage::Vertex ? 0 : 1;
    }

    const char* stageName(ShaderStage stage)
    {
        return stage == ShaderStage::Vertex ? "vertex" : "fragment";
    }

    // The bits of slots 0 to count - 1; count is at most 32 (kMaxTextureSlots
    // and kMaxUniformSlots are far below).
    std::uint32_t slotMask(std::uint32_t count)
    {
        return count >= 32 ? ~std::uint32_t{ 0 } : (std::uint32_t{ 1 } << count) - 1;
    }

    // Why a draw with the pass's pipeline can't run: a texture slot or
    // uniform slot its shaders declare that nothing filled in this pass.
    std::optional<std::string> checkShaderResources(const PassCheck& pass)
    {
        for ( const ShaderStage stage : { ShaderStage::Vertex, ShaderStage::Fragment } )
        {
            const ShaderDesc& shader = stage == ShaderStage::Vertex
                ? pass.pipeline->vertexShader : pass.pipeline->fragmentShader;
            const std::size_t index = stageIndex(stage);
            const std::uint32_t missingTextures =
                slotMask(shader.textureCount) & ~pass.boundTextures[index];
            if ( missingTextures != 0 )
            {
                return std::format("the {} shader reads {} textures, slot {} is not bound",
                    stageName(stage), shader.textureCount, std::countr_zero(missingTextures));
            }
            const std::uint32_t missingUniforms =
                slotMask(shader.uniformCount) & ~pass.pushedUniforms[index];
            if ( missingUniforms != 0 )
            {
                return std::format("the {} shader reads {} uniform blocks, slot {} was not pushed",
                    stageName(stage), shader.uniformCount, std::countr_zero(missingUniforms));
            }
            const std::uint32_t missingStorageBuffers =
                slotMask(shader.storageBufferCount) & ~pass.boundStorageBuffers[index];
            if ( missingStorageBuffers != 0 )
            {
                return std::format("the {} shader reads {} storage buffers, slot {} is not bound",
                    stageName(stage), shader.storageBufferCount,
                    std::countr_zero(missingStorageBuffers));
            }
        }
        return std::nullopt;
    }

}

    bool Device::submit(CommandList& list)
    {
        if ( m_lost )
        {
            if ( list.m_device == this )
            {
                list.m_commands.clear();
                list.m_submitted = true;
            }
            return false;
        }
        if ( list.m_device != this )
        {
            log::warning("render: submit: the command list belongs to another device");
            return false;
        }
        if ( list.m_submitted )
        {
            log::warning("render: submit: the command list of frame {} was already submitted",
                list.m_frame);
            return false;
        }
        if ( list.m_frame != currentFrame() )
        {
            log::warning("render: submit: the command list is of frame {}, the current frame "
                "is {}", list.m_frame, currentFrame());
            return false;
        }
        if ( list.m_inPass )
        {
            log::warning("render: submit: a pass is still open");
            return false;
        }

        std::vector<Command> accepted;
        accepted.reserve(list.m_commands.size());
        bool drawsToSwapchain = false;
        PassCheck pass;

        // Each visitor returns the reason to drop its command, or nullopt to
        // keep it.
        const auto checkBeginPass = [&](const BeginPass& command) -> std::optional<std::string>
        {
            pass = PassCheck{};
            pass.open = true;
            bool haveSize = false;
            std::uint32_t width = 0;
            std::uint32_t height = 0;
            const auto sameSize = [&](std::uint32_t w, std::uint32_t h)
            {
                if ( !haveSize )
                {
                    haveSize = true;
                    width = w;
                    height = h;
                    return true;
                }
                return w == width && h == height;
            };
            bool swapchain = false;
            for ( const ColorAttachment& attachment : command.desc.colorTargets )
            {
                if ( attachment.target.isNull() )
                {
                    swapchain = true;
                    pass.colorFormats.push_back(info().swapchainFormat);
                    continue;
                }
                const TextureDesc* const desc = findTexture(attachment.target);
                if ( desc == nullptr )
                {
                    return std::format("color attachment: {}", describe(attachment.target));
                }
                if ( !hasUsage(desc->usage, TextureUsage::ColorTarget) )
                {
                    return std::string("color attachment without ColorTarget usage");
                }
                if ( attachment.mip >= desc->mipLevels )
                {
                    return std::format("color attachment mip {} out of range", attachment.mip);
                }
                if ( attachment.layer >= desc->layers )
                {
                    return std::format("color attachment layer {} out of range",
                        attachment.layer);
                }
                if ( !sameSize(mipDimension(desc->width, attachment.mip),
                    mipDimension(desc->height, attachment.mip)) )
                {
                    return std::string("attachments differ in size");
                }
                pass.colorFormats.push_back(desc->format);
            }
            if ( command.desc.depthTarget.has_value() )
            {
                const TextureDesc* const desc = findTexture(command.desc.depthTarget->target);
                if ( desc == nullptr )
                {
                    return std::format("depth attachment: {}",
                        describe(command.desc.depthTarget->target));
                }
                if ( !hasUsage(desc->usage, TextureUsage::DepthTarget) )
                {
                    return std::string("depth attachment without DepthTarget usage");
                }
                if ( command.desc.depthTarget->layer >= desc->layers )
                {
                    return std::format("depth attachment layer {} out of range",
                        command.desc.depthTarget->layer);
                }
                if ( !sameSize(desc->width, desc->height) )
                {
                    return std::string("attachments differ in size");
                }
                pass.depthFormat = desc->format;
            }
            drawsToSwapchain = drawsToSwapchain || swapchain;
            return std::nullopt;
        };

        const auto checkPipeline = [&](const SetPipeline& command) -> std::optional<std::string>
        {
            const PipelineDesc* const desc = findPipeline(command.pipeline);
            if ( desc == nullptr )
            {
                return describe(command.pipeline);
            }
            bool matches = desc->colorTargets.size() == pass.colorFormats.size()
                && desc->depthFormat == pass.depthFormat;
            for ( std::size_t i = 0; matches && i < desc->colorTargets.size(); ++i )
            {
                matches = desc->colorTargets[i].format == pass.colorFormats[i];
            }
            if ( !matches )
            {
                return std::string("the pipeline's target formats differ from the pass's");
            }
            pass.pipeline = desc;
            return std::nullopt;
        };

        const auto checkVertexBuffers = [&](std::optional<std::uint64_t> vertexEnd)
            -> std::optional<std::string>
        {
            const VertexLayout& layout = pass.pipeline->vertexLayout;
            for ( std::uint32_t slot = 0; slot < layout.bufferStrides.size(); ++slot )
            {
                const BufferDesc* const buffer = pass.vertexBuffers[slot];
                if ( buffer == nullptr )
                {
                    return std::format("vertex buffer slot {} is not bound", slot);
                }
                if ( !vertexEnd.has_value() )
                {
                    continue;
                }
                // The bytes the last vertex reads: its start plus the end of
                // the furthest attribute in this slot.
                std::uint64_t extent = 0;
                for ( const VertexAttribute& attribute : layout.attributes )
                {
                    if ( attribute.bufferSlot == slot )
                    {
                        const std::uint64_t end = std::uint64_t{ attribute.offset }
                            + vertexFormatSize(attribute.format);
                        extent = end > extent ? end : extent;
                    }
                }
                const std::uint64_t needed = pass.vertexOffsets[slot]
                    + (*vertexEnd - 1) * layout.bufferStrides[slot] + extent;
                if ( needed > buffer->size )
                {
                    return std::format("the draw reads {} bytes of vertex buffer slot {}, "
                        "which has {}", needed, slot, buffer->size);
                }
            }
            return std::nullopt;
        };

        const auto checkCopy = [&](const CopyTexture& command) -> std::optional<std::string>
        {
            const TextureDesc* const source = findTexture(command.source);
            if ( source == nullptr )
            {
                return std::format("source: {}", describe(command.source));
            }
            const TextureDesc* const destination = findTexture(command.destination);
            if ( destination == nullptr )
            {
                return std::format("destination: {}", describe(command.destination));
            }
            if ( isDepthFormat(source->format) || source->format != destination->format )
            {
                return std::string("both textures need the same color format");
            }
            if ( source->layers > 1 || destination->layers > 1 )
            {
                return std::string("layered textures can't be copied");
            }
            if ( command.source == command.destination
                && command.sourceRegion.mip == command.destinationMip )
            {
                return std::string("source and destination are the same mip");
            }
            if ( const auto reason = checkRegion(*source, command.sourceRegion) )
            {
                return std::format("source {}", *reason);
            }
            const TextureRegion target{ command.destinationMip, command.destinationX,
                command.destinationY, command.sourceRegion.width, command.sourceRegion.height };
            if ( const auto reason = checkRegion(*destination, target) )
            {
                return std::format("destination {}", *reason);
            }
            return std::nullopt;
        };

        for ( Command& command : list.m_commands )
        {
            // Inside a dropped pass everything up to its endPass goes too.
            if ( pass.open && pass.dropped )
            {
                if ( std::holds_alternative<EndPass>(command) )
                {
                    pass = PassCheck{};
                }
                continue;
            }

            std::optional<std::string> reason;
            bool silentDrop = false;
            const char* name = "";
            if ( const auto* const begin = std::get_if<BeginPass>(&command) )
            {
                name = "beginPass";
                reason = checkBeginPass(*begin);
                pass.dropped = reason.has_value();
            }
            else if ( std::holds_alternative<EndPass>(command) )
            {
                pass = PassCheck{};
            }
            else if ( const auto* const set = std::get_if<SetPipeline>(&command) )
            {
                name = "setPipeline";
                pass.pipeline = nullptr;
                reason = checkPipeline(*set);
            }
            else if ( const auto* const bind = std::get_if<BindVertexBuffer>(&command) )
            {
                name = "bindVertexBuffer";
                const BufferDesc* const desc = findBuffer(bind->buffer);
                pass.vertexBuffers[bind->slot] = nullptr;
                if ( desc == nullptr )
                {
                    reason = describe(bind->buffer);
                }
                else if ( !hasUsage(desc->usage, BufferUsage::Vertex) )
                {
                    reason = "the buffer has no Vertex usage";
                }
                else if ( bind->offset >= desc->size )
                {
                    reason = std::format("offset {} past the end of {} bytes", bind->offset,
                        desc->size);
                }
                else
                {
                    pass.vertexBuffers[bind->slot] = desc;
                    pass.vertexOffsets[bind->slot] = bind->offset;
                }
            }
            else if ( const auto* const bindIndex = std::get_if<BindIndexBuffer>(&command) )
            {
                name = "bindIndexBuffer";
                const BufferDesc* const desc = findBuffer(bindIndex->buffer);
                pass.indexBuffer = nullptr;
                if ( desc == nullptr )
                {
                    reason = describe(bindIndex->buffer);
                }
                else if ( !hasUsage(desc->usage, BufferUsage::Index) )
                {
                    reason = "the buffer has no Index usage";
                }
                else if ( bindIndex->offset >= desc->size
                    || bindIndex->offset % indexSize(bindIndex->type) != 0 )
                {
                    reason = std::format("offset {} is past the end or not a multiple of the "
                        "index size", bindIndex->offset);
                }
                else
                {
                    pass.indexBuffer = desc;
                    pass.indexOffset = bindIndex->offset;
                    pass.indexType = bindIndex->type;
                }
            }
            else if ( const auto* const bindTexture = std::get_if<BindTexture>(&command) )
            {
                name = "bindTexture";
                const TextureDesc* const desc = findTexture(bindTexture->texture);
                if ( desc == nullptr )
                {
                    reason = describe(bindTexture->texture);
                }
                else if ( !hasUsage(desc->usage, TextureUsage::Sampled) )
                {
                    reason = "the texture has no Sampled usage";
                }
                else if ( !hasSampler(bindTexture->sampler) )
                {
                    reason = std::format("sampler: {}", describe(bindTexture->sampler));
                }
                else
                {
                    pass.boundTextures[stageIndex(bindTexture->stage)] |=
                        std::uint32_t{ 1 } << bindTexture->slot;
                }
            }
            else if ( const auto* const bindStorage = std::get_if<BindStorageBuffer>(&command) )
            {
                name = "bindStorageBuffer";
                const BufferDesc* const desc = findBuffer(bindStorage->buffer);
                if ( desc == nullptr )
                {
                    reason = describe(bindStorage->buffer);
                }
                else if ( !hasUsage(desc->usage, BufferUsage::Storage) )
                {
                    reason = "the buffer has no Storage usage";
                }
                else
                {
                    pass.boundStorageBuffers[stageIndex(bindStorage->stage)] |=
                        std::uint32_t{ 1 } << bindStorage->slot;
                }
            }
            else if ( const auto* const push = std::get_if<PushUniforms>(&command) )
            {
                pass.pushedUniforms[stageIndex(push->stage)] |= std::uint32_t{ 1 } << push->slot;
            }
            else if ( const auto* const drawCommand = std::get_if<Draw>(&command) )
            {
                name = "draw";
                silentDrop = pass.poisoned;
                if ( !silentDrop )
                {
                    reason = checkShaderResources(pass);
                }
                if ( !silentDrop && !reason.has_value() )
                {
                    reason = checkVertexBuffers(std::uint64_t{ drawCommand->firstVertex }
                        + drawCommand->vertexCount);
                }
            }
            else if ( const auto* const drawIndexed = std::get_if<DrawIndexed>(&command) )
            {
                name = "drawIndexed";
                silentDrop = pass.poisoned;
                if ( !silentDrop )
                {
                    reason = checkShaderResources(pass);
                }
                if ( !silentDrop && !reason.has_value() )
                {
                    reason = checkVertexBuffers(std::nullopt);
                }
                if ( !silentDrop && !reason.has_value() )
                {
                    const std::uint64_t needed = pass.indexOffset
                        + (std::uint64_t{ drawIndexed->firstIndex } + drawIndexed->indexCount)
                        * indexSize(pass.indexType);
                    if ( needed > pass.indexBuffer->size )
                    {
                        reason = std::format("the draw reads {} bytes of an index buffer of {}",
                            needed, pass.indexBuffer->size);
                    }
                }
            }
            else if ( const auto* const copy = std::get_if<CopyTexture>(&command) )
            {
                name = "copyTexture";
                reason = checkCopy(*copy);
            }
            else if ( const auto* const update = std::get_if<UpdateBuffer>(&command) )
            {
                name = "updateBuffer";
                const BufferDesc* const desc = findBuffer(update->buffer);
                if ( desc == nullptr )
                {
                    reason = describe(update->buffer);
                }
                else if ( std::uint64_t{ update->offset } + update->data.size() > desc->size )
                {
                    reason = std::format("{} bytes at {} in a buffer of {}: past the end",
                        update->data.size(), update->offset, desc->size);
                }
            }
            // SetViewport and SetScissor need no resources: the command list
            // checked them completely.

            if ( silentDrop )
            {
                continue;
            }
            if ( reason.has_value() )
            {
                log::warning("render: submit: dropped {}: {}", name, *reason);
                pass.poisoned = pass.open;
                continue;
            }
            accepted.push_back(std::move(command));
        }

        list.m_commands.clear();
        list.m_submitted = true;
        return doSubmit(std::move(accepted), drawsToSwapchain);
    }

}
