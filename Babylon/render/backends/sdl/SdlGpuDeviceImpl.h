// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the SDL GPU backend: the device class and its resources, shared
// by the files that implement it. This header is not part of the module's
// public interface; that is babylon/render/SdlGpuDevice.h.

#pragma once

#include "../../src/HandlePool.h"

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <span>
#include <string>
#include <vector>

namespace babylon::render::sdl
{

    struct SdlTexture
    {
        TextureDesc desc;
        SDL_GPUTexture* texture;
    };

    struct SdlBuffer
    {
        BufferDesc desc;
        SDL_GPUBuffer* buffer;
    };

    struct SdlSampler
    {
        SDL_GPUSampler* sampler;
    };

    struct SdlPipeline
    {
        PipelineDesc desc;
        SDL_GPUGraphicsPipeline* pipeline;
    };

    // Owns the device and everything made from it. SDL defers the release
    // of a resource until the command buffers that use it are done, so a
    // handle may be destroyed right after the submit that uses it.
    class SdlGpuDevice final : public Device
    {
    public:
        SdlGpuDevice(SDL_GPUDevice* device, SDL_Window* window, DeviceInfo info);

        ~SdlGpuDevice() override;

        SdlGpuDevice(const SdlGpuDevice&) = delete;
        SdlGpuDevice& operator=(const SdlGpuDevice&) = delete;

        const DeviceInfo& info() const override;

        bool supportsFormat(TextureFormat format, TextureUsage usage) const override;

        PresentModeSupport presentModeSupport() const override;

        PresentMode presentMode() const override;

        bool setPresentMode(PresentMode mode) override;

        // After an SDL call failed, with its text still in SDL_GetError():
        // logs the one warning "call: what: the text", or marks the device
        // lost when that is the reason (SdlGpuDeviceLoss.h). A caller that
        // could go on after its warning checks isLost() first.
        void reportFailure(const char* call, const std::string& what);

    private:
        // For SDL's recording calls, which return nothing: true, with the
        // device marked lost, when one of them left the text of a lost device
        // in SDL_GetError(). Cheap enough for every pass and pipeline.
        bool lostSilently(const char* call);

        // Releases for the paths a loss can take: a lost device isn't called.
        void release(SDL_GPUTransferBuffer* transfer);
        void release(SDL_GPUFence* fence);
        void release(SDL_GPUShader* shader);

        bool applyPresentMode(PresentMode mode);

        const TextureDesc* findTexture(TextureHandle texture) const override;

        const BufferDesc* findBuffer(BufferHandle buffer) const override;

        bool hasSampler(SamplerHandle sampler) const override;

        const PipelineDesc* findPipeline(PipelineHandle pipeline) const override;

        TextureHandle doCreateTexture(const TextureDesc& desc) override;

        void doDestroyTexture(TextureHandle texture) override;

        bool doUploadTexture(TextureHandle texture, const TextureRegion& region,
            std::span<const std::byte> data) override;

        std::vector<std::byte> doReadTexture(TextureHandle texture, std::uint32_t mip) override;

        BufferHandle doCreateBuffer(const BufferDesc& desc) override;

        void doDestroyBuffer(BufferHandle buffer) override;

        bool doUploadBuffer(BufferHandle buffer, std::uint32_t offset,
            std::span<const std::byte> data) override;

        std::vector<std::byte> doReadBuffer(BufferHandle buffer, std::uint32_t offset,
            std::uint32_t size) override;

        SamplerHandle doCreateSampler(const SamplerDesc& desc) override;

        void doDestroySampler(SamplerHandle sampler) override;

        // Compiles one stage from the first blob in a format the device
        // takes; the shared checks made sure there is one. nullptr after one
        // warning when the driver refuses the code.
        SDL_GPUShader* createShader(const ShaderDesc& shader, SDL_GPUShaderStage stage);

        PipelineHandle doCreatePipeline(const PipelineDesc& desc) override;

        void doDestroyPipeline(PipelineHandle pipeline) override;

        std::uint64_t doBeginFrame() override;

        std::uint64_t currentFrame() const override;

        bool doSubmit(std::vector<Command> commands, bool drawsToSwapchain) override;

        using CopyRecorder = std::function<void(SDL_GPUCopyPass*, SDL_GPUTransferBuffer*)>;

        // A transfer buffer of size bytes, or nullptr after one warning.
        SDL_GPUTransferBuffer* createTransferBuffer(const char* call, std::size_t size,
            SDL_GPUTransferBufferUsage usage);

        // Copies data into a transfer buffer and submits one copy pass that
        // record fills from it. Ordered with submits by the GPU queue.
        bool upload(const char* call, std::span<const std::byte> data, const CopyRecorder& record);

        // Submits one copy pass that record fills into a transfer buffer of
        // size bytes, waits for it and returns the bytes; empty after one
        // warning on failure.
        std::vector<std::byte> download(const char* call, std::size_t size,
            const CopyRecorder& record);

        SDL_GPUDevice* m_device;
        SDL_Window* m_window;   // claimed for the swapchain, or nullptr
        DeviceInfo m_info;
        PresentModeSupport m_presentModeSupport;
        PresentMode m_presentMode = PresentMode::Vsync;
        HandlePool<TextureTag, SdlTexture> m_textures;
        HandlePool<BufferTag, SdlBuffer> m_buffers;
        HandlePool<SamplerTag, SdlSampler> m_samplers;
        HandlePool<PipelineTag, SdlPipeline> m_pipelines;
        std::uint64_t m_frame = 0;
        // Bounds the submits that no swapchain acquisition throttles.
        static constexpr std::size_t kMaxFramesInFlight = 2;
        std::deque<SDL_GPUFence*> m_inFlight;
    };

}
