// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/postfx/CopyEffect.h>
#include <babylon/postfx/FrameInputs.h>
#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace babylon::render
{
    class CommandList;
    class Device;
}

namespace babylon::postfx
{

    class Effect;

    // Runs effects in order over a frame. Effects are borrowed and must outlive the chain or be
    // removed. Hdr effects run in the order added, ping-ponging between scene-sized targets of the
    // frame's color format from the pool; then the Resolve effect (the built-in CopyEffect when none
    // is set) writes LDR; then the Ldr effects in the order added, at output size in Rgba8 targets.
    // The last effect that runs writes the OutputTarget directly. An inactive effect, or one whose
    // needs the frame can't meet, is skipped. A failed effect is skipped too: its input carries on
    // to the next effect, and one warning is logged when an effect starts failing (not every frame).
    //
    // A frame is recorded in two parts. recordScene() runs the Hdr effects, once per frame, and
    // keeps their result; recordOutput() runs the Resolve and Ldr effects from it into an output, as
    // often as wanted: into the window, and again into a texture for a screenshot or a recording,
    // also in a later frame. Hdr effects may carry state from frame to frame, so an extra output
    // must not run them again. record() is both parts and endFrame() in one call, for one output.
    //
    //     recordScene(list, frame);
    //     recordOutput(list, window);       // none, one or several
    //     endFrame();
    //     submit(list);
    //     recordOutput(nextList, capture);  // optional, until the next recordScene()
    //
    // Command lists must be submitted in the order they were recorded, and one that reads a
    // borrowed or scratch texture before that texture is destroyed.
    class Chain
    {
    public:
        explicit Chain(render::Device& device);
        ~Chain();                         // calls close()
        Chain(const Chain&) = delete;
        Chain& operator=(const Chain&) = delete;

        [[nodiscard]] bool open();        // opens its Resources; false with one warning
        // Drops the kept scene, calls releaseResources() on every effect added and on the built-in
        // copy, releases the pool's targets and closes the Resources. Safe no-op when not open.
        void close();

        // Adds effect at the end of its stage. A Resolve effect replaces the current resolve. False,
        // with one warning, for an effect already added.
        bool add(Effect& effect);
        // Removes effect (calling its releaseResources()); false when it wasn't added.
        bool remove(Effect& effect);

        // Records the first part of a frame into list (the device's current frame, outside a pass):
        // runs the Hdr effects that are active and whose needs the frame meets, then keeps the
        // result and a copy of frame until the next recordScene() or record(), dropScene() or
        // close(). When no Hdr effect ran, the result is frame.color itself. The caller keeps
        // frame.color, frame.depth and frame.normals alive and unchanged as long as the scene is
        // kept: later outputs read them (recordOutput() names the one exception). Never writes
        // frame.color, which must not be a target of this chain (an earlier sceneResult()).
        // False, with one warning and nothing recorded, when not open, frame.color is null, the
        // frame size is 0, or list is inside a pass. True otherwise, even when effects were skipped.
        // Every call ends the scene kept before, so after a refused one there is none.
        [[nodiscard]] bool recordScene(render::CommandList& list, const FrameInputs& frame);

        // Records the second part into list: runs the Resolve effect and the Ldr effects from the
        // kept scene into output. Callable any number of times for one scene, with any output size
        // and format, in the scene's list or in one of a later frame, before or after endFrame().
        // The effects see the kept FrameInputs, so time and frame index are the scene's in every
        // output. Which effects are active is asked again in each call. Runs no Hdr effect and
        // never writes the kept result, so every output of a scene starts from the same image.
        // An output into sceneResult() is refused, because a pass can't sample the texture it
        // draws into. That includes frame.color when no Hdr effect ran. When one did, the result is
        // a target of the chain and an output into frame.color is taken: it overwrites the caller's
        // image, and later outputs still start from the result. A Resolve or Ldr effect that
        // samples ctx.frame.color itself rules such an output out; the chain can't check that.
        // False, with one warning and nothing recorded, when not open, without a kept scene, for an
        // output size of 0 or an output texture that is sceneResult(), or when list is inside a
        // pass; the scene stays kept. True otherwise, even when effects were skipped: the output
        // always receives an image (at worst the plain copy).
        [[nodiscard]] bool recordOutput(render::CommandList& list, const OutputTarget& output);

        // Ends the pool's frame; call it once per presented frame, whether or not that frame had an
        // output. Frees the scratch targets that nothing recorded since the previous endFrame()
        // used. So an extra output of a size of its own keeps its targets while it is recorded in
        // every frame, they are freed at most two calls after the last one, and one recorded less
        // often gets them made anew each time. The kept scene survives any number of calls. Safe
        // no-op when not open.
        void endFrame();

        // Forgets the kept scene, for a caller about to destroy the textures it lent. recordOutput()
        // then refuses until the next recordScene(). Destroys nothing: the result's own target goes
        // back to the pool. Submit lists that read the scene before destroying its textures. Safe
        // no-op without a kept scene.
        void dropScene();

        // The kept scene after the Hdr effects, in the size and color format of its FrameInputs: a
        // scratch target of the chain, or frame.color when no Hdr effect ran. For sampling only;
        // valid as long as the scene is kept. Null without a kept scene.
        render::TextureHandle sceneResult() const;

        // Records the whole chain into list (the device's current frame, outside a pass) and ends
        // the pool's frame: the same as recordScene(), recordOutput() and endFrame(). The scene
        // stays kept, so recordOutput() may follow. Never writes frame.color: an output into it is
        // refused whether or not an Hdr effect would run, since an effect can still fail while it
        // is recorded. The color of an earlier frame is an output like any other.
        // False, with one warning and nothing recorded, for an output into frame.color or into the
        // sceneResult() that Hdr effects made before this call, and for anything else that
        // recordScene() or recordOutput() refuses; then no scene is kept and the pool's frame isn't
        // ended. True otherwise, even when effects were skipped: the output always receives an
        // image (at worst the plain copy).
        [[nodiscard]] bool record(render::CommandList& list, const FrameInputs& frame,
            const OutputTarget& output);

        // For tests and logs: the names of the effects behind the last recorded image, in order.
        // After recordScene(): the Hdr effects it ran. After recordOutput(): the Hdr effects of the
        // kept scene, though they didn't run again, then the effects this output ran; an earlier
        // output's effects are gone. After record(): every effect it ran. A refused call,
        // endFrame() and dropScene() leave it as it was; close() empties it.
        const std::vector<std::string_view>& lastRun() const;

    private:
        // What one effect reads or writes: a texture between two effects, or the output.
        struct Image
        {
            render::TextureHandle texture;
            render::TextureFormat format = render::TextureFormat::Rgba16F;
            std::uint32_t width = 0;
            std::uint32_t height = 0;
        };

        struct Scene
        {
            FrameInputs frame;
            Image result;                // frame.color, or a kept target of m_targets
            std::size_t effectsRun = 0;  // how many entries of m_lastRun are its Hdr effects
        };

        class ScratchPair;

        // Each logs the one warning of a refusal; call names the refused function in it, and source
        // is the texture the output would be made from.
        bool checkFrame(std::string_view call, const FrameInputs& frame) const;
        bool checkOutput(const OutputTarget& output, render::TextureHandle source) const;
        static bool checkList(std::string_view call, const render::CommandList& list);
        // With a kept scene: whether its result is a target of m_targets, not frame.color.
        bool ownsResult() const;

        // The stages, in ChainStages.cpp. runHdr() returns the image the Hdr effects made.
        // runLdr() advances image past every effect that ran and returns whether output was written.
        Image runHdr(render::CommandList& list, const FrameInputs& frame);
        void runOutput(render::CommandList& list, const Scene& scene, const Image& output);
        bool runLdr(render::CommandList& list, const FrameInputs& frame,
            const std::vector<Effect*>& effects, ScratchPair& scratch, Image& image,
            const Image& output);
        // Records one effect from image into output, and notes its name or its failure. On success
        // image becomes output.
        bool runEffect(render::CommandList& list, const FrameInputs& frame, Effect& effect,
            Image& image, const Image& output);

        render::Device& m_device;
        Resources m_resources;
        TargetPool m_targets;
        CopyEffect m_copy;
        std::vector<Effect*> m_hdr;
        std::vector<Effect*> m_ldr;
        Effect* m_resolve = nullptr;
        std::vector<Effect*> m_failing;
        std::vector<std::string_view> m_lastRun;
        std::optional<Scene> m_scene;
        bool m_open = false;
    };

}
