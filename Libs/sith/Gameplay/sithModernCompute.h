// Added: the quick-step direction of the Modern movement's pure part (ADR-0029). Private to the Modern
// movement files; the computation itself, sithModernControls_Compute, is declared in
// sithModernControls.h.
#ifndef SITH_SITHMODERNCOMPUTE_H
#define SITH_SITHMODERNCOMPUTE_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <sith/Gameplay/sithModernControls.h>

J3D_EXTERN_C_START

// Added: the quick-step direction the move input points at, or NONE below the step threshold.
SithModernStep sithModernCompute_ResolveQuickStep(const SithModernInput* pIn);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNCOMPUTE_H
