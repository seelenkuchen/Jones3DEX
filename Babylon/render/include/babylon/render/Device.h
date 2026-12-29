// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace babylon::render
{

    // Limits that differ between devices.
    struct DeviceLimits
    {
        std::uint32_t maxTextureDimension = 0;   // width and height, in texels
        std::uint32_t maxTextureLayers = 0;      // layers of a 2D array texture
        std::uint32_t maxBufferSize = 0;         // in bytes

        bool operator==(const DeviceLimits&) const = default;
    };

    // How a finished frame reaches the display. Vsync waits for the vertical
    // blank, so the refresh rate caps the frame rate and nothing tears.
    // Immediate presents at once and may tear; it has no refresh-rate cap.
    // Mailbox waits for the vertical blank but replaces a pending image instead
    // of queueing another, for less latency than Vsync without tearing.
    enum class PresentMode
    {
        Vsync,
        Immediate,
        Mailbox,
    };

    // The present modes a device offers. Vsync is offered by every device and
    // window; the others depend on the driver and the window's surface.
    struct PresentModeSupport
    {
        bool vsync = true;
        bool immediate = false;
        bool mailbox = false;

        // True when mode is one of the flags above.
        bool supports(PresentMode mode) const
        {
            switch ( mode )
            {
                case PresentMode::Vsync: return vsync;
                case PresentMode::Immediate: return immediate;
                case PresentMode::Mailbox: return mailbox;
            }
            return false;
        }

        bool operator==(const PresentModeSupport&) const = default;
    };

    // What a device is and accepts. Constant for the device's lifetime.
    struct DeviceInfo
    {
        // A short lowercase name of the backend, such as "null"; for logs and
        // test output, never for branching.
        std::string backend;

        // The shader formats createPipeline() accepts blobs in.
        ShaderFormat shaderFormats = ShaderFormat::None;

        // False for a headless device: passes to the swapchain are then
        // checked and recorded like any other but draw nothing, and nothing
        // is presented.
        bool hasSwapchain = false;

        // The format of the swapchain, which pipelines drawing to it name as
        // their color target format. A headless device reports Bgra8.
        TextureFormat swapchainFormat = TextureFormat::Bgra8;

        DeviceLimits limits;

        // The graphics card and its driver as the system names them, such as
        // "GeForce RTX 3060", "NVIDIA" and "560.94"; for logs, never for
        // branching. Empty where the backend can't tell.
        std::string adapterName;
        std::string driverName;
        std::string driverVersion;
    };

    // The GPU: owns every texture, buffer, sampler and pipeline, records
    // frames into CommandLists and executes them. Backends are chosen at
    // startup (ADR-0016) by their factories; callers only see this
    // interface and typed handles, never a backend object.
    //
    // Contract shared by every backend, checked here once:
    // - Every failure logs exactly one babylon::log::warning line and
    //   changes nothing; nothing throws, success paths log nothing.
    // - A create that fails returns the null handle.
    // - A stale handle (its resource was destroyed) is detected: the call
    //   logs one warning and does nothing. Destroying the null handle is a
    //   silent no-op.
    // - Uploads take effect in call order: a later upload to the same place
    //   wins, a list submitted after an upload sees the new contents, one
    //   submitted before it the old ones, and a read sees every upload made
    //   before it. CommandList::updateBuffer() takes effect at its place in
    //   its list.
    // - An upload copies its data at once, but the device may collect uploads
    //   and send them to the GPU together, at the latest with the next submit
    //   or read. True means that the upload was accepted. When sending fails
    //   later, the call that sends them logs the one warning and all uploads
    //   collected so far are lost: those places keep their old or undefined
    //   contents. submit() then still executes its list, a read returns
    //   nothing, and an upload returns false. The device stays usable.
    // - A resource may be destroyed right after an upload to it or the submit
    //   of a list that uses it; the backend keeps what the GPU still needs.
    //
    // A device can be lost while it is in use: the graphics card stopped
    // responding, was reset or was taken away, and nothing more can be drawn
    // or read back. Any call that needs the driver can be the one to find
    // out. It then logs one babylon::log::error line with the reason instead
    // of its warning and fails, and from there on isLost() is true for good.
    // A lost device never reaches the driver again and never waits for it:
    // every call that would need it fails at once and logs nothing, destroys
    // do nothing, and beginFrame() still returns a list, which submit()
    // refuses. A failure that leaves the device usable, such as too little
    // memory or a minimised window, is not a loss. There is no way back: let
    // the device go. Its destructor is safe, but may leave what it owns to the
    // end of the process where the driver can't be trusted to free it.
    //
    // Destroy every handle's resource or let the device go: destroying the
    // device frees all of them. Not thread-safe: call from one thread.
    class Device
    {
    public:
        virtual ~Device() = default;

        // True once the device was lost, as described above.
        bool isLost() const
        {
            return m_lost;
        }

        // Which call found the device lost and what the driver said about it,
        // as in the logged line; for logs and reports, never for branching.
        // Empty while the device isn't lost.
        const std::string& lossReason() const
        {
            return m_lossReason;
        }

        virtual const DeviceInfo& info() const = 0;

        // True when textures of format can be created with every flag in
        // usage. False for a depth format with ColorTarget usage, a color
        // format with DepthTarget usage, and anything the device lacks. A lost
        // device supports nothing.
        virtual bool supportsFormat(TextureFormat format, TextureUsage usage) const = 0;

        // The present modes this device offers. A device without a swapchain
        // reports Vsync and Immediate; there is nothing to present either way.
        virtual PresentModeSupport presentModeSupport() const = 0;

        // The mode frames are presented with. Vsync until setPresentMode()
        // accepts another.
        virtual PresentMode presentMode() const = 0;

        // Chooses how a presented frame reaches the display. Returns true and
        // records mode when presentModeSupport() offers it. A mode it does not
        // offer logs one warning, stores Vsync and returns false; a device
        // without a swapchain accepts Vsync and Immediate and presents nothing
        // either way. A lost device returns false and keeps its mode.
        virtual bool setPresentMode(PresentMode mode) = 0;

        // Creates a texture; its contents are undefined until uploaded,
        // cleared or copied to. Refused as described at TextureDesc.
        [[nodiscard]] TextureHandle createTexture(const TextureDesc& desc);
        void destroyTexture(TextureHandle texture);

        // Replaces region of the texture with data: rows of region.width
        // texels in bytesPerTexel() bytes each, top row first, no padding,
        // so exactly width * height * bytesPerTexel() bytes. Refused for a
        // layered texture, a depth format, a mip out of range, a region of
        // size 0 or outside the mip, and a data size that doesn't match.
        [[nodiscard]] bool uploadTexture(TextureHandle texture, const TextureRegion& region,
            std::span<const std::byte> data);

        // Uploads one whole mip level of a single-layer texture.
        [[nodiscard]] bool uploadTexture(TextureHandle texture, std::uint32_t mip,
            std::span<const std::byte> data);

        // The contents of one mip level of a single-layer texture as
        // uploadTexture() takes them, after every upload and submitted list
        // has finished (it waits for the GPU; for tests and screenshots, not
        // per frame). Empty and one warning for a stale handle, a layered
        // texture, a depth format or a mip out of range.
        [[nodiscard]] std::vector<std::byte> readTexture(TextureHandle texture, std::uint32_t mip);

        // Creates a buffer; its contents are undefined until uploaded.
        [[nodiscard]] BufferHandle createBuffer(const BufferDesc& desc);
        void destroyBuffer(BufferHandle buffer);

        // Replaces data.size() bytes at offset. Refused for empty data or a
        // range past the end.
        [[nodiscard]] bool uploadBuffer(BufferHandle buffer, std::uint32_t offset,
            std::span<const std::byte> data);

        // size bytes at offset, after every upload and submitted list has
        // finished. Empty and one warning for size 0 or a range past the end.
        [[nodiscard]] std::vector<std::byte> readBuffer(BufferHandle buffer, std::uint32_t offset,
            std::uint32_t size);

        [[nodiscard]] SamplerHandle createSampler(const SamplerDesc& desc);
        void destroySampler(SamplerHandle sampler);

        // Creates a pipeline. Refused as described at PipelineDesc.
        [[nodiscard]] PipelineHandle createPipeline(const PipelineDesc& desc);
        void destroyPipeline(PipelineHandle pipeline);

        // Starts the next frame and returns its empty command list. A list
        // of an earlier frame that wasn't submitted is abandoned: submitting
        // it later is refused.
        [[nodiscard]] CommandList beginFrame();

        // Executes the list of the current frame and, when a pass drew to
        // the swapchain of a device that has one, presents the frame. Refused
        // (false, one warning, nothing executed) for a list of another
        // device or frame, one already submitted, or one with a pass still
        // open; the list is then unchanged. Otherwise each command is checked
        // against the live resources: a command naming a stale handle, a
        // texture or buffer without the usage it needs, a pipeline whose
        // target formats differ from the pass's, a copy or draw out of
        // bounds, or a draw whose pipeline reads a texture, uniform or
        // storage buffer slot that wasn't filled is dropped with one warning.
        // A draw needs, for each stage, texture slots 0 to
        // ShaderDesc::textureCount - 1 bound by an accepted bindTexture,
        // uniform slots 0 to uniformCount - 1 filled by a pushUniforms and
        // storage buffer slots 0 to storageBufferCount - 1 bound by an
        // accepted bindStorageBuffer (a buffer with Storage usage), each
        // earlier in the same pass; the
        // pipeline may be set before or after them, and they stay valid
        // across setPipeline until the pass ends. A dropped beginPass drops its
        // whole pass; after any other command of a pass was dropped, the
        // pass's later draws are dropped too, without further warnings. An
        // updateBuffer of a stale buffer or past its end is dropped the same
        // way. The rest executes in order, and true is returned. The list is
        // consumed either way: false is returned, with one warning from the
        // backend, when the backend could not submit it (for example no
        // command buffer), and without one by a device that was lost before.
        // When the device is lost during the submit, the rest of the list is
        // not executed.
        [[nodiscard]] bool submit(CommandList& list);

    protected:
        // For the backend: call found the device lost, and reason is what the
        // driver said. Logs the one error line. Only the first call counts.
        void markLost(const char* call, const std::string& reason);

    private:
        // Lookups of live resources: nullptr (false) for null and stale
        // handles.
        virtual const TextureDesc* findTexture(TextureHandle texture) const = 0;
        virtual const BufferDesc* findBuffer(BufferHandle buffer) const = 0;
        virtual bool hasSampler(SamplerHandle sampler) const = 0;
        virtual const PipelineDesc* findPipeline(PipelineHandle pipeline) const = 0;

        // Called only with arguments that passed the shared checks, with live
        // handles and while the device isn't lost. A create or upload the
        // backend refuses logs its own one warning, or calls markLost(), and
        // returns the null handle or false.
        virtual TextureHandle doCreateTexture(const TextureDesc& desc) = 0;
        virtual void doDestroyTexture(TextureHandle texture) = 0;
        virtual bool doUploadTexture(TextureHandle texture, const TextureRegion& region,
            std::span<const std::byte> data) = 0;
        virtual std::vector<std::byte> doReadTexture(TextureHandle texture, std::uint32_t mip) = 0;
        virtual BufferHandle doCreateBuffer(const BufferDesc& desc) = 0;
        virtual void doDestroyBuffer(BufferHandle buffer) = 0;
        virtual bool doUploadBuffer(BufferHandle buffer, std::uint32_t offset,
            std::span<const std::byte> data) = 0;
        virtual std::vector<std::byte> doReadBuffer(BufferHandle buffer, std::uint32_t offset,
            std::uint32_t size) = 0;
        virtual SamplerHandle doCreateSampler(const SamplerDesc& desc) = 0;
        virtual void doDestroySampler(SamplerHandle sampler) = 0;
        virtual PipelineHandle doCreatePipeline(const PipelineDesc& desc) = 0;
        virtual void doDestroyPipeline(PipelineHandle pipeline) = 0;

        // Advances to the next frame and returns its number, never 0 and
        // greater than every earlier one; currentFrame() returns it until
        // the next call.
        virtual std::uint64_t doBeginFrame() = 0;
        virtual std::uint64_t currentFrame() const = 0;

        // Executes commands that passed every check: balanced passes, live
        // handles, matching formats, in-bounds ranges. drawsToSwapchain is
        // true when a pass targets the swapchain. Returns false after logging
        // one warning when the backend could not submit the commands (they
        // are consumed either way); true otherwise, including when there is
        // nothing to present (a headless device or a minimised window) and
        // when only earlier uploads could not be sent.
        virtual bool doSubmit(std::vector<Command> commands, bool drawsToSwapchain) = 0;

        bool m_lost = false;
        std::string m_lossReason;
    };

}
