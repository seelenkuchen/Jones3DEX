// M11.4b: the torch shadow emitters as synthetic lights for the point-shadow slot selection.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <std/General/std3D.h>

#include <cstddef>

namespace stdRenderBabylonInternal
{
    // Appends one StdLight per emitter to aOut[numIn..capacity): position = worldToRdroid * emitter
    // position (affine, row-major m[row*4+col]), minRadius = maxRadius = reach, color.r = strength
    // (g, b = 0), flags = STD_LIGHT_ENABLED. Returns the new count. Emitters beyond capacity are
    // dropped. aEmitters and worldToRdroid may be NULL; aOut must have room for capacity StdLights.
    std::size_t stdRenderBabylon_AppendEmitterLights(const StdShadowEmitter* aEmitters,
        std::size_t numEmitters, const float worldToRdroid[16], StdLight* aOut, std::size_t numIn,
        std::size_t capacity);
}
