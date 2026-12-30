// Added: the new inventory row's square cell frame image; see JonesItemRowShapes.h.
#include <Jones3D/Platform/Babylon/JonesItemRowShapes.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
    std::uint8_t FrameAlpha(float signedDistance)
    {
        const float coverage = std::clamp(0.5f - signedDistance, 0.0f, 1.0f);
        return static_cast<std::uint8_t>(std::lround(coverage * 255.0f));
    }
}

babylon::image::Image JonesItemRowShapes_MakeFrame(std::uint32_t pixelSize,
    float strokePixels)
{
    babylon::image::Image image;
    if ( pixelSize == 0u )
    {
        return image;
    }

    image.width  = pixelSize;
    image.height = pixelSize;
    image.pixels.assign(static_cast<std::size_t>(pixelSize) * pixelSize * 4u, 0u);
    if ( !std::isfinite(strokePixels) || !(strokePixels > 0.0f) )
    {
        return image;
    }

    const float size = static_cast<float>(pixelSize);
    for ( std::uint32_t y = 0u; y < pixelSize; ++y )
    {
        const float py = static_cast<float>(y) + 0.5f;
        for ( std::uint32_t x = 0u; x < pixelSize; ++x )
        {
            const float px = static_cast<float>(x) + 0.5f;
            // Distance from the outer edge inwards; the band covers 0..stroke.
            const float edge = std::min(std::min(px, py), std::min(size - px, size - py));
            const float distance = std::max(-edge, edge - strokePixels);
            const std::uint8_t alpha = FrameAlpha(distance);
            const std::size_t index = (static_cast<std::size_t>(y) * pixelSize + x) * 4u;
            image.pixels[index + 0u] = 255u;
            image.pixels[index + 1u] = 255u;
            image.pixels[index + 2u] = 255u;
            image.pixels[index + 3u] = alpha;
        }
    }
    return image;
}
