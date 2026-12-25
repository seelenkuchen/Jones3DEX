#ifndef SITH_TESTS_SITHCLIMBALIGNTESTSUPPORT_H
#define SITH_TESTS_SITHCLIMBALIGNTESTSUPPORT_H

#include "sithMoveAssistTestSupport.h"

// Added: the ground climb-on scenes used by the climb alignment tests.
typedef enum eSithMoveAssistClimbScene
{
    CLIMBSCENE_1M_WORLD = 0,
    CLIMBSCENE_1M_MODEL,
    CLIMBSCENE_2M_LEDGE,
    CLIMBSCENE_2M_CRATE_NOFACE,
    CLIMBSCENE_1M_NULLFACE,
} SithMoveAssistClimbScene;

typedef struct sSithMoveAssistClimbGeometry
{
    rdVector3 wallPoint;
    rdVector3 normal;
    rdVector3 squareDir;
    rdVector3 right;
} SithMoveAssistClimbGeometry;

SithMoveAssistClimbGeometry sithMoveAssistTest_PrepareClimb(SithMoveAssistClimbScene scene,
    float angleDeg, float wallDistance, float xMin, float xMax, float modelYawDeg);
SithMoveAssistClimbGeometry sithMoveAssistTest_PrepareClimbWalls(float angleDeg,
    float wallDistance, float y1, float xMin1, float xMax1, float y2, float xMin2,
    float xMax2);
void sithMoveAssistTest_AddClimbBlocker(float alongRight, float size);
int sithMoveAssistTest_QueryJumpClimb(void);
int sithMoveAssistTest_PressJumpClimb(void);

#endif // SITH_TESTS_SITHCLIMBALIGNTESTSUPPORT_H
