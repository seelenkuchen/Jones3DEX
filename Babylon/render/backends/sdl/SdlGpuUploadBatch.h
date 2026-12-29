// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the SDL GPU backend: collects uploads and sends them to the GPU
// together. Every submit takes a fence, and on Vulkan every transfer buffer
// takes a memory allocation of its own, which SDL gives back only at the next
// presented frame when there is a window. A game that sends each mip level of
// its textures alone can run into a limit of the system that way before its
// first frame, such as the 1024 open files of a Linux process.

#pragma once

#include <SDL3/SDL_gpu.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>
#include <vector>

namespace babylon::render::sdl
{

    class SdlGpuDevice;

    // The bytes are copied into transfer buffers right away; the copies that
    // the GPU has to do are only noted down, and recorded by send(). So no
    // command buffer is open between two calls, and forgetting a copy is
    // enough to make the release of its target safe.
    //
    // Nothing here waits for the GPU. The device must call send() before any
    // submit of its own and discard() before it releases the SDL device.
    class SdlGpuUploadBatch
    {
    public:
        // A batch of this many staged bytes is sent without waiting for the
        // next submit. High enough that hundreds of megabytes of textures
        // take tens of submits, low enough to be no burden while it waits.
        static constexpr std::size_t kMaxBytes = 16u * 1024u * 1024u;

        SdlGpuUploadBatch(SdlGpuDevice& device, SDL_GPUDevice* sdlDevice);

        SdlGpuUploadBatch(const SdlGpuUploadBatch&) = delete;
        SdlGpuUploadBatch& operator=(const SdlGpuUploadBatch&) = delete;

        // Adds an upload of data, tightly packed rows of texels with
        // texelSize bytes each, or of plain bytes. False after one warning
        // when it could not be staged; the earlier uploads are then still
        // pending. Also false when it filled the batch and sending failed.
        bool addTexture(const char* call, const SDL_GPUTextureRegion& destination,
            std::uint32_t texelSize, std::span<const std::byte> data);
        bool addBuffer(const char* call, SDL_GPUBuffer* buffer, std::uint32_t offset,
            std::span<const std::byte> data);

        // Drops the pending uploads to a resource that is about to be
        // released: SDL frees its handle at once and may give the same
        // address to the next one.
        void forget(const SDL_GPUTexture* texture);
        void forget(const SDL_GPUBuffer* buffer);

        // Submits everything pending in the order it was added; true when
        // there was nothing to do. After a failure, with its one warning or
        // the loss of the device, the uploads are gone.
        bool send(const char* call);

        // Drops everything pending without submitting it.
        void discard();

    private:
        // A mapped transfer buffer, filled from the start.
        struct Block
        {
            SDL_GPUTransferBuffer* transfer;
            std::byte* mapped;
            std::size_t size;
            std::size_t used;
        };

        struct TextureCopy
        {
            SDL_GPUTextureTransferInfo source;
            SDL_GPUTextureRegion destination;
        };

        struct BufferCopy
        {
            SDL_GPUTransferBufferLocation source;
            SDL_GPUBufferRegion destination;
        };

        // Room for size bytes in a transfer buffer; mapped is nullptr after
        // one warning.
        struct Room
        {
            SDL_GPUTransferBuffer* transfer = nullptr;
            Uint32 offset = 0;
            std::byte* mapped = nullptr;
        };
        Room makeRoom(const char* call, std::size_t size);

        // Sends the batch when it has reached kMaxBytes.
        bool sendWhenFull(const char* call);

        SdlGpuDevice& m_device;
        SDL_GPUDevice* m_sdlDevice;
        bool m_cancelsFailedSubmits;
        std::vector<Block> m_blocks;
        std::size_t m_capacity = 0;   // of all blocks together
        std::vector<std::variant<TextureCopy, BufferCopy>> m_copies;
    };

}
