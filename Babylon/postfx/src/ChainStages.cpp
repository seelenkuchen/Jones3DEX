// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The stages of Chain: which effects run, from what and into what.

#include <babylon/postfx/Chain.h>

#include <babylon/postfx/Effect.h>

#include <babylon/log/Log.h>

#include <algorithm>
#include <cstddef>

namespace babylon::postfx
{
    namespace
    {
        // Whether effect has something to do and frame has what it needs.
        bool canRun(const Effect& effect, const FrameInputs& frame)
        {
            if ( !effect.active() )
            {
                return false;
            }
            const Needs needs = effect.needs();
            return (!needs.depth || !frame.depth.isNull())
                && (!needs.normals || !frame.normals.isNull());
        }
    }

    // Two targets of one size and format that a stage ping-pongs between, acquired on first use.
    class Chain::ScratchPair
    {
    public:
        // Describes the targets; its texture is ignored.
        ScratchPair(TargetPool& targets, const Image& like)
            : m_targets(targets)
            , m_images{ like, like }
        {
            m_images[0].texture = {};
            m_images[1].texture = {};
        }

        // The target that isn't input. Its texture is null when the pool can't make one.
        const Image& other(const Image& input)
        {
            Image& image = (input.texture == m_images[0].texture) ? m_images[1] : m_images[0];
            if ( image.texture.isNull() )
            {
                image.texture = m_targets.acquire(image.width, image.height, image.format);
            }
            return image;
        }

    private:
        TargetPool& m_targets;
        Image m_images[2];
    };

    Chain::Image Chain::runHdr(render::CommandList& list, const FrameInputs& frame)
    {
        Image image{ frame.color, frame.colorFormat, frame.width, frame.height };
        ScratchPair scratch(m_targets, image);
        for ( Effect* pEffect : m_hdr )
        {
            if ( !canRun(*pEffect, frame) )
            {
                continue;
            }
            const Image& target = scratch.other(image);
            if ( !target.texture.isNull() )
            {
                runEffect(list, frame, *pEffect, image, target);
            }
        }
        return image;
    }

    void Chain::runOutput(render::CommandList& list, const Scene& scene, const Image& output)
    {
        const FrameInputs& frame = scene.frame;
        Image image              = scene.result;

        // The Ldr effects that can run decide where the resolve writes: into a scratch target for
        // them, or straight into the output.
        std::vector<Effect*> ldr;
        for ( Effect* pEffect : m_ldr )
        {
            if ( canRun(*pEffect, frame) )
            {
                ldr.push_back(pEffect);
            }
        }

        ScratchPair scratch(m_targets,
            Image{ {}, render::TextureFormat::Rgba8, output.width, output.height });
        Image resolved = output;
        bool hasLdr    = !ldr.empty();
        if ( hasLdr )
        {
            const Image& target = scratch.other(image);
            if ( target.texture.isNull() )
            {
                hasLdr = false;  // no scratch target: the output gets the image without them
            }
            else
            {
                resolved = target;
            }
        }

        // A custom resolve that can't run is replaced by the built-in copy, which always can.
        Effect& resolve = (m_resolve != nullptr && canRun(*m_resolve, frame)) ? *m_resolve : m_copy;
        bool written    = runEffect(list, frame, resolve, image, resolved);
        if ( written && hasLdr )
        {
            written = runLdr(list, frame, ldr, scratch, image, output);
        }

        // A failed resolve or a failed last effect must still leave an image in the output.
        if ( !written )
        {
            runEffect(list, frame, m_copy, image, output);
        }
    }

    bool Chain::runLdr(render::CommandList& list, const FrameInputs& frame,
        const std::vector<Effect*>& effects, ScratchPair& scratch, Image& image,
        const Image& output)
    {
        for ( std::size_t index = 0; index + 1 < effects.size(); ++index )
        {
            const Image& target = scratch.other(image);
            if ( !target.texture.isNull() )
            {
                runEffect(list, frame, *effects[index], image, target);
            }
        }
        return runEffect(list, frame, *effects.back(), image, output);
    }

    bool Chain::runEffect(render::CommandList& list, const FrameInputs& frame, Effect& effect,
        Image& image, const Image& output)
    {
        PassContext ctx{ list, m_resources, m_targets, frame, image.texture, image.format,
            image.width, image.height, output.texture, output.format, output.width,
            output.height };
        const auto failing = std::find(m_failing.begin(), m_failing.end(), &effect);
        if ( !effect.record(ctx) )
        {
            if ( failing == m_failing.end() )
            {
                m_failing.push_back(&effect);
                log::warning("postfx: chain: the effect '{}' failed and is skipped",
                    effect.name());
            }
            return false;
        }

        if ( failing != m_failing.end() )
        {
            m_failing.erase(failing);
        }
        m_lastRun.push_back(effect.name());
        image = output;
        return true;
    }

}
