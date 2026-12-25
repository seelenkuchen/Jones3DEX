// Added: antialiased white shape images for the D-pad display. The images are made on the CPU at
// the pixel size they are drawn at and tinted through RenderPainter::drawImage(image, rect, tint).
#ifndef JONES3D_PLATFORM_BABYLON_JONESHUD_SHAPES_H
#define JONES3D_PLATFORM_BABYLON_JONESHUD_SHAPES_H
#ifndef __cplusplus
#error "JonesHudShapes.h is C++ only: it names babylon::image::Image."
#endif

#include <babylon/image/Image.h>

#include <cstdint>

// A white disc with a one-pixel antialiased edge, pixelSize x pixelSize RGBA8 straight-alpha.
// A zero size returns an empty image.
babylon::image::Image JonesHudShapes_MakeDisc(std::uint32_t pixelSize);

// A white ring with antialiased inner and outer edges, outer diameter pixelSize and stroke width
// widthPixels. A width at or above the radius fills the centre; a non-positive width returns an
// empty transparent image. A zero size returns an empty image.
babylon::image::Image JonesHudShapes_MakeRing(std::uint32_t pixelSize, float widthPixels);

#endif // JONES3D_PLATFORM_BABYLON_JONESHUD_SHAPES_H
