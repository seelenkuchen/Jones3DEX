#ifndef SITH_SITHSKYCLOUDMASK_H
#define SITH_SITHSKYCLOUDMASK_H

#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>

J3D_EXTERN_C_START

// Added: where the clouds are in a night sky picture (ADR-0049), so stars can hide behind them.

#define SITHSKYCLOUDMASK_SIZE 64u

typedef struct sSithSkyCloudMask
{
    float aCover[SITHSKYCLOUDMASK_SIZE][SITHSKYCLOUDMASK_SIZE]; // row, column; 0 clear sky, 1 cloud
} SithSkyCloudMask;

// Reads the top level of the material's first cel into *pOut: a part of the picture counts as cloud the
// brighter and the greyer it is on average, so single painted stars don't. The material's pixels are
// only read. False, with *pOut untouched, when an argument is null or the pixels can't be read.
bool J3DAPI sithSkyCloudMask_Build(SithSkyCloudMask* pOut, const rdMaterial* pMaterial);

// The cover in 0..1 at a texture coordinate of the picture, blended between the mask's cells and
// repeating like the texture does. pMask must not be null.
float J3DAPI sithSkyCloudMask_Sample(const SithSkyCloudMask* pMask, float tu, float tv);

J3D_EXTERN_C_END
#endif // SITH_SITHSKYCLOUDMASK_H
