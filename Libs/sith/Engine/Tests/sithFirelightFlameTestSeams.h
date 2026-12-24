// Added: test-only seam for sithFirelightFlame.c's calls to the draw-only flame pose and sprite
// scale, so the test build records the final pose and draw scale without a renderer.
#ifndef SITH_ENGINE_TESTS_SITHFIRELIGHTFLAMETESTSEAMS_H
#define SITH_ENGINE_TESTS_SITHFIRELIGHTFLAMETESTSEAMS_H

#include <rdroid/Primitives/rdModel3Flame.h>
#include <rdroid/Primitives/rdSprite.h>

void sithFirelightFlameTest_SetPose(const rdModel3FlamePose* pPose);
void J3DAPI sithFirelightFlameTest_SetDrawScale(float scale);

#define rdModel3Flame_SetPose sithFirelightFlameTest_SetPose
#define rdSprite_SetDrawScale sithFirelightFlameTest_SetDrawScale

#endif
