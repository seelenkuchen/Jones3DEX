// Added: test-only seams for sithStarrySky.c: its test copy talks to a recording rdCache and texture
// interface instead of the renderer.
#ifndef SITH_ENGINE_TESTS_SITHSTARRYSKYTESTSEAMS_H
#define SITH_ENGINE_TESTS_SITHSTARRYSKYTESTSEAMS_H

#include <rdroid/Raster/rdCache.h>
#include <std/General/std3D.h>

rdCacheProcEntry* sithStarrySkyTest_GetProcEntry(void);
void J3DAPI sithStarrySkyTest_AddProcFace(size_t numVerts);
void sithStarrySkyTest_Flush(void);
size_t sithStarrySkyTest_GetNumTextureFormats(void);
void J3DAPI sithStarrySkyTest_GetTextureFormat(StdColorFormatType type, ColorInfo* pDest, int* pbColorKeySet, LPDDCOLORKEY* ppColorKey);
void J3DAPI sithStarrySkyTest_AllocSystemTexture(tSystemTexture* pTexture, tVBuffer** apVBuffers, size_t numMipLevels, StdColorFormatType formatType);
void J3DAPI sithStarrySkyTest_ClearSystemTexture(tSystemTexture* pTex);

#define rdCache_GetProcEntry       sithStarrySkyTest_GetProcEntry
#define rdCache_AddProcFace        sithStarrySkyTest_AddProcFace
#define rdCache_Flush              sithStarrySkyTest_Flush
#define std3D_GetNumTextureFormats sithStarrySkyTest_GetNumTextureFormats
#define std3D_GetTextureFormat     sithStarrySkyTest_GetTextureFormat
#define std3D_AllocSystemTexture   sithStarrySkyTest_AllocSystemTexture
#define std3D_ClearSystemTexture   sithStarrySkyTest_ClearSystemTexture

#endif
