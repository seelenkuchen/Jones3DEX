// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the render module: the checks Device makes of its arguments
// before a backend sees them, shared by the files that implement Device. Each
// check returns the reason to refuse, or nullopt. This header is not part of
// the module's public interface.

#pragma once

#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Texture.h>

#include <format>
#include <optional>
#include <string>

namespace babylon::render::detail
{

    template <class Tag>
    std::string describe(Handle<Tag> handle)
    {
        if ( handle.isNull() )
        {
            return "the null handle";
        }
        return std::format("stale handle {}:{}", handle.index, handle.generation);
    }

    // The reason a texture desc is refused, or nullopt when it is valid.
    std::optional<std::string> checkTextureDesc(const Device& device, const TextureDesc& desc);

    // The reason a region of a texture is refused, or nullopt.
    std::optional<std::string> checkRegion(const TextureDesc& desc, const TextureRegion& region);

    std::optional<std::string> checkPipelineDesc(const Device& device, const PipelineDesc& desc);

}
