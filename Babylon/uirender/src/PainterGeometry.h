// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the uirender module: the painter's rectangle, scissor and color
// helpers. This header is not part of the module's public interface.

#pragma once

#include <babylon/render/CommandList.h>
#include <babylon/ui/Types.h>

#include <cstdint>
#include <optional>

namespace babylon::uirender::detail
{

    bool isEmpty(const ui::Rect& rect);

    ui::Rect intersect(const ui::Rect& a, const ui::Rect& b);

    bool intersects(const ui::Rect& a, const ui::Rect& b);

    std::uint8_t toByte(float value);

    // The pixel rectangle a canvas clip covers, rounded outwards, or
    // nullopt when it covers no pixel of a targetWidth x targetHeight
    // target.
    std::optional<render::ScissorRect> scissorFor(const ui::Rect& clip, float scale,
        std::uint32_t targetWidth, std::uint32_t targetHeight);

}
