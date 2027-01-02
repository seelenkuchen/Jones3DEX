// Added: move-status helpers of the Modern movement's classifier (ADR-0029). Private to the Modern
// movement files; the classifier itself, sithModernControls_GetMode, is declared in
// sithModernControls.h.
#ifndef SITH_SITHMODERNMODE_H
#define SITH_SITHMODERNMODE_H
#include <j3dcore/j3d.h>
#include <sith/types.h>
#include <sith/Gameplay/sithModernControls.h>

J3D_EXTERN_C_START

// Added: true on or below the water surface and in aetherium. pPlayer must not be NULL.
bool sithModernMode_IsSwimming(const SithThing* pPlayer);

// Added: true for the statuses that walk, run or crawl along the floor.
bool sithModernMode_IsGroundStatus(SithThingMoveStatus moveStatus);

J3D_EXTERN_C_END
#endif // SITH_SITHMODERNMODE_H
