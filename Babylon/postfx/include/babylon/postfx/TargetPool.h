// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/render/Handle.h>
#include <babylon/render/Texture.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace babylon::render
{
    class Device;
}

namespace babylon::postfx
{

    // Scratch color targets for effects, sampled and renderable. acquire() hands out a texture of
    // the given size and format that no one else holds this frame; endFrame() returns every target
    // to the pool. A target not acquired during a whole frame is destroyed at the next endFrame(),
    // so a size change frees the old targets one frame later. releaseHeld() is for an extra present
    // recorded after the frame's own endFrame(): it returns the targets that present acquired to
    // the pool and destroys nothing, so the targets kept by that endFrame() survive to the next
    // frame. Calling releaseHeld() before endFrame() makes the frame's own acquired targets count
    // as unused, and that endFrame() destroys them. Textures persist across frames, so an effect
    // may NOT assume a target's contents (another effect may have drawn into it).
    //
    // A caller that records several outputs from one result needs two more things. keep() takes one
    // target out of circulation, over any number of endFrame() calls, until unkeep(). checkpoint()
    // and releaseAfter() return the targets of one part of a frame early, so that the next part can
    // reuse them; unlike releaseHeld(), that still counts them as used in this frame, so the next
    // endFrame() leaves them alive and only a frame that doesn't use them again frees them.
    class TargetPool
    {
    public:
        explicit TargetPool(render::Device& device);
        ~TargetPool();                    // calls releaseAll()
        TargetPool(const TargetPool&) = delete;
        TargetPool& operator=(const TargetPool&) = delete;

        // A null handle, with one warning, for a zero size, a depth format, a format the device
        // can't sample and render, or a failed createTexture(). A lost device gets no
        // warning.
        [[nodiscard]] render::TextureHandle acquire(std::uint32_t width, std::uint32_t height,
            render::TextureFormat format);
        void endFrame();
        // Returns the held targets to the pool, destroying nothing. Call after endFrame() for an
        // extra present recorded then: it leaves the targets that endFrame() kept alive.
        void releaseHeld();
        void releaseAll();                // destroys every texture, kept ones too; stays usable

        // Keeps a target of this pool: acquire() doesn't hand it out and neither endFrame() nor
        // releaseHeld() frees it until unkeep(). False, with one warning, for a texture that isn't
        // the pool's. Keeping a kept target again changes nothing.
        bool keep(render::TextureHandle texture);
        // Ends keep(). The target is then like any other: still held if it was acquired in this
        // frame, and destroyed by the next endFrame() if this frame didn't use it. Safe no-op for a
        // texture that isn't kept or isn't the pool's.
        void unkeep(render::TextureHandle texture);
        // Counts a target as used in this frame without acquiring it, for commands that read a kept
        // target: if it is unkept before the next endFrame(), that call still leaves it alive, so
        // the commands can be submitted. Safe no-op for a texture that isn't the pool's.
        void touch(render::TextureHandle texture);

        // The point in the order of acquire() calls reached now, for releaseAfter(). 0 is the point
        // before the first one.
        using Checkpoint = std::uint64_t;
        Checkpoint checkpoint() const;
        // Returns the held targets acquired after point to the pool, for reuse in this frame. They
        // stay counted as used in it. Destroys nothing.
        void releaseAfter(Checkpoint point);

        std::size_t textureCount() const; // textures alive, held or not (for tests)

    private:
        struct Entry
        {
            render::TextureDesc desc;
            render::TextureHandle texture;
            Checkpoint acquired = 0;  // the acquire() call that handed it out last
            bool held = false;        // handed out and not returned
            bool used = false;        // acquired or touched since the last endFrame()
            bool kept = false;
        };

        Entry* find(render::TextureHandle texture);

        render::Device& m_device;
        std::vector<Entry> m_entries;
        Checkpoint m_acquires = 0;
    };

}
