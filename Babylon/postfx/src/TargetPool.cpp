// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/postfx/TargetPool.h>

#include <babylon/render/Device.h>

#include <babylon/log/Log.h>

namespace babylon::postfx
{

    TargetPool::TargetPool(render::Device& device)
        : m_device(device)
    {
    }

    TargetPool::~TargetPool()
    {
        releaseAll();
    }

    render::TextureHandle TargetPool::acquire(std::uint32_t width, std::uint32_t height,
        render::TextureFormat format)
    {
        if ( m_device.isLost() )
        {
            return {};   // the device has logged why
        }
        if ( width == 0 || height == 0 )
        {
            log::warning("postfx: target pool: bad target size {}x{}", width, height);
            return {};
        }
        if ( render::isDepthFormat(format) )
        {
            log::warning("postfx: target pool: a depth format is not a scratch color target");
            return {};
        }
        if ( !m_device.supportsFormat(format,
            render::TextureUsage::Sampled | render::TextureUsage::ColorTarget) )
        {
            log::warning("postfx: target pool: the device cannot sample and render this format");
            return {};
        }

        const render::TextureDesc desc{ width, height, 1, format,
            render::TextureUsage::Sampled | render::TextureUsage::ColorTarget };
        for ( Entry& entry : m_entries )
        {
            if ( !entry.held && !entry.kept && entry.desc == desc )
            {
                entry.acquired = ++m_acquires;
                entry.held     = true;
                entry.used     = true;
                return entry.texture;
            }
        }

        const render::TextureHandle texture = m_device.createTexture(desc);
        if ( texture.isNull() )
        {
            log::warning("postfx: target pool: the scratch texture could not be created");
            return {};
        }

        Entry entry;
        entry.desc     = desc;
        entry.texture  = texture;
        entry.acquired = ++m_acquires;
        entry.held     = true;
        entry.used     = true;
        m_entries.push_back(entry);
        return texture;
    }

    void TargetPool::endFrame()
    {
        for ( auto it = m_entries.begin(); it != m_entries.end(); )
        {
            if ( !it->used && !it->kept )
            {
                m_device.destroyTexture(it->texture);
                it = m_entries.erase(it);
            }
            else
            {
                it->held = false;
                it->used = false;
                ++it;
            }
        }
    }

    void TargetPool::releaseHeld()
    {
        for ( Entry& entry : m_entries )
        {
            entry.held = false;
            entry.used = false;
        }
    }

    void TargetPool::releaseAll()
    {
        for ( Entry& entry : m_entries )
        {
            m_device.destroyTexture(entry.texture);
        }
        m_entries.clear();
    }

    bool TargetPool::keep(render::TextureHandle texture)
    {
        Entry* pEntry = find(texture);
        if ( pEntry == nullptr )
        {
            log::warning("postfx: target pool: only a target of the pool can be kept");
            return false;
        }
        pEntry->kept = true;
        return true;
    }

    void TargetPool::unkeep(render::TextureHandle texture)
    {
        if ( Entry* pEntry = find(texture) )
        {
            pEntry->kept = false;
        }
    }

    void TargetPool::touch(render::TextureHandle texture)
    {
        if ( Entry* pEntry = find(texture) )
        {
            pEntry->used = true;
        }
    }

    TargetPool::Checkpoint TargetPool::checkpoint() const
    {
        return m_acquires;
    }

    void TargetPool::releaseAfter(Checkpoint point)
    {
        for ( Entry& entry : m_entries )
        {
            if ( entry.acquired > point )
            {
                entry.held = false;
            }
        }
    }

    std::size_t TargetPool::textureCount() const
    {
        return m_entries.size();
    }

    TargetPool::Entry* TargetPool::find(render::TextureHandle texture)
    {
        for ( Entry& entry : m_entries )
        {
            if ( entry.texture == texture )
            {
                return &entry;
            }
        }
        return nullptr;
    }

}
