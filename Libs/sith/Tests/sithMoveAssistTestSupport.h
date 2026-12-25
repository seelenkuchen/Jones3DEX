#ifndef SITH_TESTS_SITHMOVEASSISTTESTSUPPORT_H
#define SITH_TESTS_SITHMOVEASSISTTESTSUPPORT_H

#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithIntersect.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithMoveAssist.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdControl.h>
#include <std/General/stdMath.h>
#include <std/Null/stdControlNull.h>

extern SithSector sithMoveAssistTest_aSectors[2];
#define sithMoveAssistTest_sector (sithMoveAssistTest_aSectors[0])
extern SithSurface sithMoveAssistTest_aSurfaces[8];
extern SithThing sithMoveAssistTest_aThings[4];
extern SithPlayer sithMoveAssistTest_player;

extern rdModel3 sithMoveAssistTest_model;
extern rdFace sithMoveAssistTest_meshFace;

#define PLAYER (&sithMoveAssistTest_aThings[0])
#define BLOCK (&sithMoveAssistTest_aThings[1])
#define LEDGE (&sithMoveAssistTest_aThings[2])
#define BLOCKER (&sithMoveAssistTest_aThings[3])

#if defined J3D_QOL_IMPROVEMENTS && !defined J3D_SPEEDRUN_BUILD
#define SITHMOVEASSIST_TEST_SUPPORTED 1
#else
#define SITHMOVEASSIST_TEST_SUPPORTED 0
#endif

typedef enum eSithMoveAssistLedgeScene
{
    LEDGESCENE_ANGLES = 0,
    LEDGESCENE_LEFT,
    LEDGESCENE_RIGHT,
    LEDGESCENE_MISS,
    LEDGESCENE_BLOCKED,
    LEDGESCENE_END,
    LEDGESCENE_SQUARE_SIDE_PASS,
    LEDGESCENE_GROUND,
    LEDGESCENE_WEAPON,
} SithMoveAssistLedgeScene;

typedef struct sSithMoveAssistLedgeOutcome
{
    float distance;
    SithSurface* pSurf;
    rdFace* pFace;
    rdModel3Mesh* pMesh;
    SithThing* pThing;
    rdVector3 pos;
    rdVector3 velocity;
    SithSurface* pMemSurf;
    rdFace* pMemFace;
    rdModel3* pMemModel;
} SithMoveAssistLedgeOutcome;

void TEST_sithMoveAssist_SETUP(void);
void TEST_sithMoveAssist_TEAR_DOWN(void);

void sithMoveAssistTest_PrepareLedge(bool bModel, SithMoveAssistLedgeScene scene,
    float angleDeg);
SithSurface* sithMoveAssistTest_PrepareLeftBlockedRightHits(void);
void sithMoveAssistTest_PrepareAdjoinCross(bool bModel);
SithMoveAssistLedgeOutcome sithMoveAssistTest_RunFindLedge(int bUseOriginal);
void sithMoveAssistTest_AssertOutcomesEqual(const SithMoveAssistLedgeOutcome* pA,
    const SithMoveAssistLedgeOutcome* pB);
void sithMoveAssistTest_AssertOptionOffMatchesOriginal(bool bModel,
    SithMoveAssistLedgeScene scene, float angleDeg);

void sithMoveAssistTest_PreparePushScene(float angleDeg, float blockX, float blockY);
int sithMoveAssistTest_QueryPushPull(void);
int sithMoveAssistTest_PressPushPull(void);

// Added: shared synthetic scene helpers used by the climb alignment test support.
void sithMoveAssistTest_ResetScene(void);
void sithMoveAssistTest_FinalizeScene(void);
void sithMoveAssistTest_SetCurSector(int sectorIdx);
SithSurface* sithMoveAssistTest_AddWall(float y, float xMin, float xMax,
    float zBottom, float zTop, SithSurfaceFlag flags);
void sithMoveAssistTest_SetUpModelLedge(const rdVector3* pThingPos, float y,
    float xMin, float xMax, float zBottom, float zTop);

#endif // SITH_TESTS_SITHMOVEASSISTTESTSUPPORT_H
