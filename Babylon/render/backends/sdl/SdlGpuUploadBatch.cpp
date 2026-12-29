// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "SdlGpuUploadBatch.h"

#include "SdlGpuDeviceImpl.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

namespace babylon::render::sdl
{
namespace
{

    // Direct3D 12 copies textures only from offsets that are a multiple of 512
    // and rows that are a multiple of 256 bytes apart. For anything else SDL
    // makes one more buffer per upload, and when it gets none it drops the copy
    // without a word, so everything is laid out that way from the start. It
    // also covers Vulkan, which wants a multiple of the texel size and of 4,
    // and it bounds the number of copies in a batch, however small they are.
    constexpr std::size_t kOffsetAlignment = 512;
    constexpr std::size_t kRowAlignment = 256;

    // The first block is as small as a buffer gets on Direct3D 12, for frames
    // with one small upload. Each further one doubles the batch, up to half of
    // the limit.
    constexpr std::size_t kFirstBlockSize = 64u * 1024u;
    constexpr std::size_t kLargestBlockSize = SdlGpuUploadBatch::kMaxBytes / 2;

    constexpr std::size_t alignUp(std::size_t value, std::size_t alignment)
    {
        return (value + alignment - 1) / alignment * alignment;
    }

}

    // SDL doesn't return a command buffer whose submit failed to its pool, and
    // the command buffer keeps the transfer buffers and targets it uses alive.
    // Its Vulkan backend lets it be cancelled then, because a failed submit
    // without a swapchain image never reached the queue. Its Direct3D 12
    // backend can fail after the queue took the commands, or after the command
    // buffer went back to the pool, where a cancel would do harm.
    SdlGpuUploadBatch::SdlGpuUploadBatch(SdlGpuDevice& device, SDL_GPUDevice* sdlDevice)
        : m_device(device), m_sdlDevice(sdlDevice),
          m_cancelsFailedSubmits(std::string_view(SDL_GetGPUDeviceDriver(sdlDevice)) == "vulkan")
    {
    }

    SdlGpuUploadBatch::Room SdlGpuUploadBatch::makeRoom(const char* call, std::size_t size)
    {
        const std::size_t needed = alignUp(size, kOffsetAlignment);
        if ( m_blocks.empty() || m_blocks.back().size - m_blocks.back().used < needed )
        {
            const std::size_t blockSize = std::max(needed,
                std::clamp(m_capacity, kFirstBlockSize, kLargestBlockSize));
            SDL_GPUTransferBuffer* const transfer = m_device.createTransferBuffer(call, blockSize,
                SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
            if ( transfer == nullptr )
            {
                return {};
            }
            void* const mapped = SDL_MapGPUTransferBuffer(m_sdlDevice, transfer, false);
            if ( mapped == nullptr )
            {
                m_device.reportFailure(call, "SDL_MapGPUTransferBuffer failed");
                m_device.release(transfer);
                return {};
            }
            m_blocks.push_back(Block{ transfer, static_cast<std::byte*>(mapped), blockSize, 0 });
            m_capacity += blockSize;
        }
        Block& block = m_blocks.back();
        const Room room{ block.transfer, static_cast<Uint32>(block.used), block.mapped + block.used };
        block.used += needed;
        return room;
    }

    bool SdlGpuUploadBatch::addTexture(const char* call, const SDL_GPUTextureRegion& destination,
        std::uint32_t texelSize, std::span<const std::byte> data)
    {
        const std::size_t rowSize = std::size_t{ destination.w } * texelSize;
        const std::size_t rowPitch = alignUp(rowSize, kRowAlignment);
        const Room room = makeRoom(call, rowPitch * destination.h);
        if ( room.mapped == nullptr )
        {
            return false;
        }
        for ( std::size_t row = 0; row < destination.h; ++row )
        {
            std::memcpy(room.mapped + row * rowPitch, data.data() + row * rowSize, rowSize);
        }
        SDL_GPUTextureTransferInfo source{};
        source.transfer_buffer = room.transfer;
        source.offset = room.offset;
        source.pixels_per_row = static_cast<Uint32>(rowPitch / texelSize);
        source.rows_per_layer = destination.h;
        m_copies.push_back(TextureCopy{ source, destination });
        return sendWhenFull(call);
    }

    bool SdlGpuUploadBatch::addBuffer(const char* call, SDL_GPUBuffer* buffer, std::uint32_t offset,
        std::span<const std::byte> data)
    {
        const Room room = makeRoom(call, data.size());
        if ( room.mapped == nullptr )
        {
            return false;
        }
        std::memcpy(room.mapped, data.data(), data.size());
        m_copies.push_back(BufferCopy{ SDL_GPUTransferBufferLocation{ room.transfer, room.offset },
            SDL_GPUBufferRegion{ buffer, offset, static_cast<Uint32>(data.size()) } });
        return sendWhenFull(call);
    }

    bool SdlGpuUploadBatch::sendWhenFull(const char* call)
    {
        // The end of a block that was too short for the next upload counts too.
        const std::size_t staged = m_capacity - (m_blocks.back().size - m_blocks.back().used);
        return staged < kMaxBytes || send(call);
    }

    void SdlGpuUploadBatch::forget(const SDL_GPUTexture* texture)
    {
        std::erase_if(m_copies, [texture](const auto& copy)
        {
            const auto* const toTexture = std::get_if<TextureCopy>(&copy);
            return toTexture != nullptr && toTexture->destination.texture == texture;
        });
    }

    void SdlGpuUploadBatch::forget(const SDL_GPUBuffer* buffer)
    {
        std::erase_if(m_copies, [buffer](const auto& copy)
        {
            const auto* const toBuffer = std::get_if<BufferCopy>(&copy);
            return toBuffer != nullptr && toBuffer->destination.buffer == buffer;
        });
    }

    bool SdlGpuUploadBatch::send(const char* call)
    {
        if ( m_copies.empty() )
        {
            discard();   // the blocks of forgotten uploads
            return true;
        }
        for ( const Block& block : m_blocks )
        {
            SDL_UnmapGPUTransferBuffer(m_sdlDevice, block.transfer);
        }
        SDL_ClearError();   // an old text must not explain a new failure
        SDL_GPUCommandBuffer* const commands = SDL_AcquireGPUCommandBuffer(m_sdlDevice);
        if ( commands == nullptr )
        {
            m_device.reportFailure(call, "SDL_AcquireGPUCommandBuffer failed for the uploads");
            discard();
            return false;
        }
        // One pass is enough, also for several uploads to the same place: SDL
        // puts a barrier in front of and behind every copy.
        SDL_GPUCopyPass* const pass = SDL_BeginGPUCopyPass(commands);
        for ( const auto& copy : m_copies )
        {
            if ( const auto* const toTexture = std::get_if<TextureCopy>(&copy) )
            {
                SDL_UploadToGPUTexture(pass, &toTexture->source, &toTexture->destination, false);
            }
            else if ( const auto* const toBuffer = std::get_if<BufferCopy>(&copy) )
            {
                SDL_UploadToGPUBuffer(pass, &toBuffer->source, &toBuffer->destination, false);
            }
        }
        SDL_EndGPUCopyPass(pass);
        const bool submitted = SDL_SubmitGPUCommandBuffer(commands);
        if ( !submitted )
        {
            m_device.reportFailure(call, "SDL_SubmitGPUCommandBuffer failed for the uploads");
            if ( m_cancelsFailedSubmits && !m_device.isLost() )
            {
                SDL_CancelGPUCommandBuffer(commands);
            }
        }
        discard();
        return submitted;
    }

    // SDL releases a transfer buffer once the GPU is done with it.
    void SdlGpuUploadBatch::discard()
    {
        for ( const Block& block : m_blocks )
        {
            m_device.release(block.transfer);
        }
        m_blocks.clear();
        m_copies.clear();
        m_capacity = 0;
    }

}
