// Added: the new inventory row's square cell frame image. A white antialiased square outline
// with straight alpha, tinted through RenderPainter::drawImage(image, rect, tint).
#ifndef JONES3D_PLATFORM_BABYLON_JONESITEMROWSHAPES_H
#define JONES3D_PLATFORM_BABYLON_JONESITEMROWSHAPES_H
#ifndef __cplusplus
#error "JonesItemRowShapes.h is C++ only: it names babylon::image::Image."
#endif

#include <babylon/image/Image.h>

#include <cstdint>

// A white square outline pixelSize x pixelSize with a stroke of strokePixels inside its edge.
// A zero size returns an empty image; a non-positive stroke returns a transparent image.
babylon::image::Image JonesItemRowShapes_MakeFrame(std::uint32_t pixelSize,
    float strokePixels);

#endif // JONES3D_PLATFORM_BABYLON_JONESITEMROWSHAPES_H
