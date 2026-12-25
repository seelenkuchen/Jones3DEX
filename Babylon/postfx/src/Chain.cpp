// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/postfx/Chain.h>

#include <babylon/postfx/Effect.h>

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>

#include <babylon/log/Log.h>

#include <algorithm>

namespace babylon::postfx
{

    Chain::Chain(render::Device& device)
        : m_device(device)
        , m_resources(device)
        , m_targets(device)
    {
    }

    Chain::~Chain()
    {
        close();
    }

    bool Chain::open()
    {
        if ( m_open )
        {
            return true;
        }
        if ( !m_resources.open() )
        {
            return false;
        }
        m_open = true;
        m_failing.clear();
        return true;
    }

    void Chain::close()
    {
        if ( !m_open )
        {
            return;
        }

        dropScene();
        for ( Effect* pEffect : m_hdr )
        {
            pEffect->releaseResources();
        }
        for ( Effect* pEffect : m_ldr )
        {
            pEffect->releaseResources();
        }
        if ( m_resolve != nullptr )
        {
            m_resolve->releaseResources();
        }
        m_copy.releaseResources();

        m_targets.releaseAll();
        m_resources.close();
        m_failing.clear();
        m_lastRun.clear();
        m_open = false;
    }

    bool Chain::add(Effect& effect)
    {
        const auto contains = [&effect](const std::vector<Effect*>& effects)
        {
            return std::find(effects.begin(), effects.end(), &effect) != effects.end();
        };
        if ( contains(m_hdr) || contains(m_ldr) || m_resolve == &effect )
        {
            log::warning("postfx: chain: the effect '{}' was already added", effect.name());
            return false;
        }

        switch ( effect.stage() )
        {
            case Stage::Hdr:
                m_hdr.push_back(&effect);
                break;
            case Stage::Resolve:
                if ( m_resolve != nullptr )
                {
                    m_resolve->releaseResources();
                }
                m_resolve = &effect;
                break;
            case Stage::Ldr:
                m_ldr.push_back(&effect);
                break;
        }
        return true;
    }

    bool Chain::remove(Effect& effect)
    {
        const auto erase = [&effect](std::vector<Effect*>& effects)
        {
            const auto it = std::find(effects.begin(), effects.end(), &effect);
            if ( it == effects.end() )
            {
                return false;
            }
            effects.erase(it);
            return true;
        };

        bool removed = erase(m_hdr);
        if ( !removed )
        {
            removed = erase(m_ldr);
        }
        if ( !removed && m_resolve == &effect )
        {
            m_resolve = nullptr;
            removed   = true;
        }
        if ( !removed )
        {
            return false;
        }

        effect.releaseResources();
        m_failing.erase(std::remove(m_failing.begin(), m_failing.end(), &effect),
            m_failing.end());
        return true;
    }

    bool Chain::recordScene(render::CommandList& list, const FrameInputs& frame)
    {
        dropScene();
        if ( !checkFrame("recordScene", frame) || !checkList("recordScene", list) )
        {
            return false;
        }

        // A second scene in the same frame reuses the targets of the first.
        m_targets.releaseAfter(0);
        m_lastRun.clear();

        const Image result = runHdr(list, frame);
        m_scene            = Scene{ frame, result, m_lastRun.size() };
        if ( ownsResult() )
        {
            m_targets.keep(result.texture);
        }
        return true;
    }

    bool Chain::recordOutput(render::CommandList& list, const OutputTarget& output)
    {
        if ( !m_open )
        {
            log::warning("postfx: chain: recordOutput needs an open chain");
            return false;
        }
        if ( !m_scene )
        {
            log::warning("postfx: chain: recordOutput needs a kept scene");
            return false;
        }
        if ( !checkOutput(output, m_scene->result.texture) || !checkList("recordOutput", list) )
        {
            return false;
        }

        // The list reads the result, so it must outlive the submit even if the scene is dropped.
        m_targets.touch(m_scene->result.texture);
        m_lastRun.resize(m_scene->effectsRun);

        const render::TextureFormat format = output.texture.isNull()
            ? m_device.info().swapchainFormat : output.format;
        const TargetPool::Checkpoint start = m_targets.checkpoint();
        runOutput(list, *m_scene, Image{ output.texture, format, output.width, output.height });

        // The next output of this frame reuses these targets; the scene's own stay held.
        m_targets.releaseAfter(start);
        return true;
    }

    void Chain::endFrame()
    {
        m_targets.endFrame();
    }

    void Chain::dropScene()
    {
        if ( m_scene && ownsResult() )
        {
            m_targets.unkeep(m_scene->result.texture);
        }
        m_scene.reset();
    }

    render::TextureHandle Chain::sceneResult() const
    {
        return m_scene ? m_scene->result.texture : render::TextureHandle{};
    }

    bool Chain::record(render::CommandList& list, const FrameInputs& frame,
        const OutputTarget& output)
    {
        // Everything is checked first, so a bad output leaves no half-recorded frame. Whether an
        // Hdr effect will make a result of its own isn't known yet, so frame.color counts as it.
        if ( !checkFrame("record", frame) || !checkOutput(output, frame.color)
            || !checkList("record", list) )
        {
            dropScene();
            return false;
        }
        if ( !recordScene(list, frame) || !recordOutput(list, output) )
        {
            return false;
        }
        endFrame();
        return true;
    }

    bool Chain::checkFrame(std::string_view call, const FrameInputs& frame) const
    {
        if ( !m_open )
        {
            log::warning("postfx: chain: {} needs an open chain", call);
            return false;
        }
        if ( frame.color.isNull() )
        {
            log::warning("postfx: chain: the frame has no color texture");
            return false;
        }
        if ( frame.width == 0 || frame.height == 0 )
        {
            log::warning("postfx: chain: the frame has a zero size");
            return false;
        }
        return true;
    }

    bool Chain::checkOutput(const OutputTarget& output, render::TextureHandle source) const
    {
        if ( output.width == 0 || output.height == 0 )
        {
            log::warning("postfx: chain: the output has a zero size");
            return false;
        }
        if ( m_scene && ownsResult() && output.texture == m_scene->result.texture )
        {
            log::warning("postfx: chain: the output is the chain's own kept scene");
            return false;
        }
        // A pass can't sample the texture it draws into. The swapchain has a null handle, which a
        // source never has.
        if ( output.texture == source )
        {
            log::warning("postfx: chain: the output is the frame's color, which it is made from");
            return false;
        }
        return true;
    }

    bool Chain::checkList(std::string_view call, const render::CommandList& list)
    {
        if ( list.inPass() )
        {
            log::warning("postfx: chain: {} needs a command list outside a pass", call);
            return false;
        }
        return true;
    }

    bool Chain::ownsResult() const
    {
        return m_scene->result.texture != m_scene->frame.color;
    }

    const std::vector<std::string_view>& Chain::lastRun() const
    {
        return m_lastRun;
    }

}
