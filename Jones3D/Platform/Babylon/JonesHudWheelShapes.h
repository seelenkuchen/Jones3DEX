// Added: antialiased white ring-segment images for the weapon wheel. Angles are in degrees, 0 at
// the top and positive clockwise; centerX and centerY are the wheel's centre in the image's pixel
// space and radii and stroke width are in pixels. The images are width x height RGBA8 straight
// alpha and are tinted through RenderPainter::drawImage(image, rect, tint).
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_WHEEL_SHAPES_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_WHEEL_SHAPES_H
#ifndef __cplusplus
#error "JonesHudWheelShapes.h is C++ only: it names babylon::image::Image."
#endif

#include <babylon/image/Image.h>

#include <cstdint>

// A white antialiased filled ring segment. A zero width or height returns an empty image; other
// invalid geometry returns a transparent image of that size.
babylon::image::Image JonesHudWheelShapes_MakeSegmentFill(
    std::uint32_t width, std::uint32_t height,
    float centerX, float centerY,
    float innerRadius, float outerRadius,
    float centerAngleDegrees, float halfAngleDegrees);

// A white antialiased ring-segment outline: the band of strokeWidthPixels inside the segment's
// boundary. A non-positive stroke width or zero size returns an empty/transparent image as above.
babylon::image::Image JonesHudWheelShapes_MakeSegmentOutline(
    std::uint32_t width, std::uint32_t height,
    float centerX, float centerY,
    float innerRadius, float outerRadius,
    float centerAngleDegrees, float halfAngleDegrees,
    float strokeWidthPixels);

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_WHEEL_SHAPES_H
