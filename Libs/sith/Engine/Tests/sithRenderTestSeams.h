// Added: test-only seam for the sithRender static shadow caster upload (M11.3). The test build forces
// this file in before sithRender.c and renames std3D_SetStaticShadowCasters and
// std3D_SetStaticPointShadowCasters to the recorders below, so the production upload helper is exercised
// as it is without inventing a recording seam in std3D.
#ifndef SITH_ENGINE_TESTS_SITHRENDERTESTSEAMS_H
#define SITH_ENGINE_TESTS_SITHRENDERTESTSEAMS_H

#include <stddef.h>

#include <std/General/std3D.h>

void sithRenderTest_SetStaticShadowCasters(const float* aPositions, size_t numVertices);
void sithRenderTest_SetStaticPointShadowCasters(const float* aPositions, size_t numVertices);
// Added: M11.4b. The renamed std3D_SetShadowEmitters recorder.
void sithRenderTest_SetShadowEmitters(const StdShadowEmitter* aEmitters, size_t numEmitters);

#endif
