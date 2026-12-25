#ifndef SITH_SITHSKYPICTURE_H
#define SITH_SITHSKYPICTURE_H

#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Added: the picture of a night sky (ADR-0049): checked access to its pixels, and a copy without the
// stars that are painted in it. The game's material and texture are only read.

#define SITHSKYPICTURE_MINSIZE      64u   // texels, each way
#define SITHSKYPICTURE_MAXSIZE      4096u
#define SITHSKYPICTURE_MAXCLEANSIZE 2048u // larger pictures get no clean copy

// The top level of the material's first cel, or NULL when it has no pixels in memory, isn't a 16, 24 or
// 32-bit RGB(A) picture, is outside MINSIZE..MAXSIZE or has rows shorter than its width. The buffer
// belongs to the material. pMaterial can be null.
tVBuffer* J3DAPI sithSkyPicture_GetBuffer(const rdMaterial* pMaterial);

// Reads row (below the buffer's height) of a buffer from sithSkyPicture_GetBuffer, which must be locked,
// as ARGB8888 into the width texels of aOut. The alpha of a picture without one is 0.
void J3DAPI sithSkyPicture_ReadRow(const tVBuffer* pBuffer, size_t row, uint32_t* aOut);

// Takes the painted stars out of an ARGB8888 picture and smooths the rest: a texel that is much brighter
// than the median of the 7 x 7 texels around it gets the mean of those that aren't, then a binomial
// filter of 9 x 9 texels evens out the dither of a 16-bit source. Clouds stay, they are larger. Works
// across the borders, because the picture tiles; alpha becomes 255. False, with the picture untouched,
// when aPixels is null, a side is outside MINSIZE..MAXCLEANSIZE or memory runs out.
bool J3DAPI sithSkyPicture_CleanPixels(uint32_t* aPixels, size_t width, size_t height);

// A new 32-bit buffer (RGB8888) with the clean copy of the material's picture, for the caller to free
// with stdDisplay_VBufferFree. NULL when the picture can't be read or cleaned, has alpha, or the material
// has more than one cel.
tVBuffer* J3DAPI sithSkyPicture_NewCleanBuffer(const rdMaterial* pMaterial);

J3D_EXTERN_C_END
#endif // SITH_SITHSKYPICTURE_H
