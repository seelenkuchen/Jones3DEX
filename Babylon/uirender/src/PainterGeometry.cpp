// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The painter's rectangle, scissor and color helpers.

#include "PainterGeometry.h"

#include <algorithm>
#include <cmath>

namespace babylon::uirender::detail
{
    namespace
    {
        std::uint32_t clampIndex(float value, std::uint32_t maximum)
        {
            if ( !(value > 0.0f) )
            {
                return 0;
            }
            const float limit = static_cast<float>(maximum);
            if ( value >= limit )
            {
                return maximum;
            }
            return static_cast<std::uint32_t>(value);
        }
    }

    bool isEmpty(const ui::Rect& rect)
    {
        return !(rect.width > 0.0f) || !(rect.height > 0.0f);
    }

    ui::Rect intersect(const ui::Rect& a, const ui::Rect& b)
    {
        const float x0 = std::max(a.x, b.x);
        const float y0 = std::max(a.y, b.y);
        const float x1 = std::min(a.x + a.width, b.x + b.width);
        const float y1 = std::min(a.y + a.height, b.y + b.height);

        ui::Rect result;
        if ( x1 <= x0 || y1 <= y0 )
        {
            return result;
        }

        result.x      = x0;
        result.y      = y0;
        result.width  = x1 - x0;
        result.height = y1 - y0;
        return result;
    }

    bool intersects(const ui::Rect& a, const ui::Rect& b)
    {
        return !isEmpty(intersect(a, b));
    }

    std::uint8_t toByte(float value)
    {
        value = std::clamp(value, 0.0f, 1.0f);
        return static_cast<std::uint8_t>(value * 255.0f + 0.5f);
    }

    std::optional<render::ScissorRect> scissorFor(const ui::Rect& clip, float scale,
        std::uint32_t targetWidth, std::uint32_t targetHeight)
    {
        if ( isEmpty(clip) )
        {
            return std::nullopt;
        }

        const float left   = std::floor(clip.x * scale);
        const float top    = std::floor(clip.y * scale);
        const float right  = std::ceil((clip.x + clip.width) * scale);
        const float bottom = std::ceil((clip.y + clip.height) * scale);

        render::ScissorRect scissor;
        scissor.x      = clampIndex(left, targetWidth);
        scissor.y      = clampIndex(top, targetHeight);
        scissor.width  = clampIndex(right, targetWidth);
        scissor.height = clampIndex(bottom, targetHeight);
        if ( scissor.width > scissor.x )
        {
            scissor.width -= scissor.x;
        }
        else
        {
            scissor.width = 0;
        }
        if ( scissor.height > scissor.y )
        {
            scissor.height -= scissor.y;
        }
        else
        {
            scissor.height = 0;
        }
        if ( scissor.width == 0 || scissor.height == 0 )
        {
            return std::nullopt;
        }
        return scissor;
    }

}
