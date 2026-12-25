// Added: the antialiased white ring-segment fill and outline images of the weapon wheel; see
// JonesHudWheelShapes.h. Each pixel is tested against the segment's signed distance.
#include <Jones3D/Platform/Babylon/JonesHudWheelShapes.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
    constexpr float kDegreesToRadians = 3.14159265358979323846f / 180.0f;

    std::uint8_t ShapeAlpha(float signedDistance)
    {
        const float coverage = std::clamp(0.5f - signedDistance, 0.0f, 1.0f);
        return static_cast<std::uint8_t>(std::lround(coverage * 255.0f));
    }

    babylon::image::Image MakeImage(std::uint32_t width, std::uint32_t height)
    {
        babylon::image::Image image;
        if ( width == 0 || height == 0 )
        {
            return image;
        }

        image.width  = width;
        image.height = height;
        image.pixels.assign(static_cast<std::size_t>(width) * height * 4u, 0u);
        return image;
    }

    bool IsFinite(float value)
    {
        return std::isfinite(value);
    }

    babylon::image::Image MakeSegment(std::uint32_t width, std::uint32_t height,
        float centerX, float centerY, float innerRadius, float outerRadius,
        float centerAngleDegrees, float halfAngleDegrees, bool bOutline, float strokeWidth)
    {
        babylon::image::Image image = MakeImage(width, height);
        if ( width == 0 || height == 0 )
        {
            return image;
        }

        if ( !IsFinite(centerX) || !IsFinite(centerY) || !IsFinite(innerRadius)
            || !IsFinite(outerRadius) || !IsFinite(centerAngleDegrees)
            || !IsFinite(halfAngleDegrees) || !IsFinite(strokeWidth)
            || !(innerRadius >= 0.0f) || !(outerRadius > innerRadius)
            || !(halfAngleDegrees > 0.0f) || (bOutline && !(strokeWidth > 0.0f)) )
        {
            return image;
        }

        const float centerAngle = centerAngleDegrees * kDegreesToRadians;
        const float halfAngle   = halfAngleDegrees * kDegreesToRadians;
        const float leftAngle   = centerAngle - halfAngle;
        const float rightAngle  = centerAngle + halfAngle;
        const float leftCos     = std::cos(leftAngle);
        const float leftSin     = std::sin(leftAngle);
        const float rightCos    = std::cos(rightAngle);
        const float rightSin    = std::sin(rightAngle);

        for ( std::uint32_t y = 0; y < height; ++y )
        {
            const float dy = (static_cast<float>(y) + 0.5f) - centerY;
            for ( std::uint32_t x = 0; x < width; ++x )
            {
                const float dx = (static_cast<float>(x) + 0.5f) - centerX;
                const float radius = std::sqrt(dx * dx + dy * dy);
                const float radial = std::max(radius - outerRadius, innerRadius - radius);

                // Perpendicular signed distances to the two straight sides of the wedge; negative
                // inside it.
                const float toLeft  = dx * leftCos + dy * leftSin;
                const float toRight = -(dx * rightCos + dy * rightSin);
                const float angular = std::max(-toLeft, -toRight);

                float distance = std::max(radial, angular);
                if ( bOutline )
                {
                    distance = std::max(distance, -distance - strokeWidth);
                }

                const std::uint8_t alpha = ShapeAlpha(distance);
                const std::size_t index  = (static_cast<std::size_t>(y) * width + x) * 4u;
                image.pixels[index + 0u] = 255u;
                image.pixels[index + 1u] = 255u;
                image.pixels[index + 2u] = 255u;
                image.pixels[index + 3u] = alpha;
            }
        }
        return image;
    }
}

babylon::image::Image JonesHudWheelShapes_MakeSegmentFill(
    std::uint32_t width, std::uint32_t height,
    float centerX, float centerY,
    float innerRadius, float outerRadius,
    float centerAngleDegrees, float halfAngleDegrees)
{
    return MakeSegment(width, height, centerX, centerY, innerRadius, outerRadius,
        centerAngleDegrees, halfAngleDegrees, false, 0.0f);
}

babylon::image::Image JonesHudWheelShapes_MakeSegmentOutline(
    std::uint32_t width, std::uint32_t height,
    float centerX, float centerY,
    float innerRadius, float outerRadius,
    float centerAngleDegrees, float halfAngleDegrees,
    float strokeWidthPixels)
{
    return MakeSegment(width, height, centerX, centerY, innerRadius, outerRadius,
        centerAngleDegrees, halfAngleDegrees, true, strokeWidthPixels);
}
