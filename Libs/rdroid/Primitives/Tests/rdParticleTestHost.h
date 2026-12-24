#ifndef RDROID_TESTS_RDPARTICLETESTHOST_H
#define RDROID_TESTS_RDPARTICLETESTHOST_H

#include <rdroid/Main/rdroid.h>
#include <rdroid/Engine/rdCamera.h>

extern tHostServices* rdParticleTest_pHS;
extern rdCamera* rdParticleTest_pCamera;
extern rdMatrix34 rdParticleTest_cameraMatrix;
extern rdRoidFlags rdParticleTest_renderOptions;

#undef rdroid_g_pHS_ADDR
#define rdroid_g_pHS_ADDR ((uintptr_t)&rdParticleTest_pHS)
#define rdroid_g_pHS rdParticleTest_pHS
#define rdCamera_g_pCurCamera rdParticleTest_pCamera
#define rdCamera_g_camMatrix rdParticleTest_cameraMatrix
#define rdroid_g_curRenderOptions rdParticleTest_renderOptions

// Keep the real particle drawing code while recording faces instead of submitting them.
#define rdCache_GetProcEntry rdParticleTest_GetProcEntry
#define rdCache_GetAlphaProcEntry rdParticleTest_GetAlphaProcEntry
#define rdCache_AddProcFace rdParticleTest_AddProcFace
#define rdCache_AddAlphaProcFace rdParticleTest_AddAlphaProcFace
#define rdClip_VerticesToPlane rdParticleTest_VerticesToPlane
#define rdQClip_VerticesInFrustrum rdParticleTest_VerticesInFrustrum

#endif // RDROID_TESTS_RDPARTICLETESTHOST_H
