// Added: the antialiased white disc and ring images of the D-pad display; see JonesHudShapes.h.
#include <Jones3D/Platform/Babylon/JonesHudShapes.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
    std::uint8_t ShapeAlpha(float signedDistance)
    {
        const float coverage = std::clamp(0.5f - signedDistance, 0.0f, 1.0f);
        return static_cast<std::uint8_t>(std::lround(coverage * 255.0f));
    }

    babylon::image::Image MakeImage(std::uint32_t pixelSize)
    {
        babylon::image::Image image;
        if ( pixelSize == 0 )
        {
            return image;
        }

        image.width  = pixelSize;
        image.height = pixelSize;
        image.pixels.assign(static_cast<std::size_t>(pixelSize) * pixelSize * 4u, 0u);
        return image;
    }
}

babylon::image::Image JonesHudShapes_MakeDisc(std::uint32_t pixelSize)
{
    babylon::image::Image image = MakeImage(pixelSize);
    if ( pixelSize == 0 )
    {
        return image;
    }

    const float radius = static_cast<float>(pixelSize) * 0.5f;
    for ( std::uint32_t y = 0; y < pixelSize; ++y )
    {
        for ( std::uint32_t x = 0; x < pixelSize; ++x )
        {
            const float dx = (static_cast<float>(x) + 0.5f) - radius;
            const float dy = (static_cast<float>(y) + 0.5f) - radius;
            const float distance = std::sqrt(dx * dx + dy * dy);
            const std::uint8_t alpha = ShapeAlpha(distance - radius);

            const std::size_t index = (static_cast<std::size_t>(y) * pixelSize + x) * 4u;
            image.pixels[index + 0u] = 255u;
            image.pixels[index + 1u] = 255u;
            image.pixels[index + 2u] = 255u;
            image.pixels[index + 3u] = alpha;
        }
    }
    return image;
}

babylon::image::Image JonesHudShapes_MakeRing(std::uint32_t pixelSize, float widthPixels)
{
    babylon::image::Image image = MakeImage(pixelSize);
    if ( pixelSize == 0 || !(widthPixels > 0.0f) )
    {
        return image;
    }

    const float outerRadius = static_cast<float>(pixelSize) * 0.5f;
    const float innerRadius = std::max(0.0f, outerRadius - widthPixels);
    for ( std::uint32_t y = 0; y < pixelSize; ++y )
    {
        for ( std::uint32_t x = 0; x < pixelSize; ++x )
        {
            const float dx = (static_cast<float>(x) + 0.5f) - outerRadius;
            const float dy = (static_cast<float>(y) + 0.5f) - outerRadius;
            const float distance = std::sqrt(dx * dx + dy * dy);
            const float signedDistance = innerRadius > 0.0f
                ? std::max(distance - outerRadius, innerRadius - distance)
                : distance - outerRadius;
            const std::uint8_t alpha = ShapeAlpha(signedDistance);

            const std::size_t index = (static_cast<std::size_t>(y) * pixelSize + x) * 4u;
            image.pixels[index + 0u] = 255u;
            image.pixels[index + 1u] = 255u;
            image.pixels[index + 2u] = 255u;
            image.pixels[index + 3u] = alpha;
        }
    }
    return image;
}
