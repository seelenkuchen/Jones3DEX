#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Primitives/rdParticleEffect.h>
#include <rdroid/Primitives/rdParticleEffectDraw.h>
#include <rdroid/types.h>

#include <sith/Engine/sithParticleClouds.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWorld.h>

#include <std/General/stdUtil.h>

#define SITHPARTICLECLOUDSTEST_MAXCALLS 8u

TEST_GROUP(sithParticleClouds);

typedef struct sSithParticleCloudsTestCall
{
    SithThing* pThing;
    rdVector3 dvec;
    rdVector3 pos;
    RdFrustumCull frustumCull;
    rdVector4 ambientLight;
} SithParticleCloudsTestCall;

static SithThing sithParticleCloudsTest_aThings[8];
static SithWorld sithParticleCloudsTest_world;
static SithSector sithParticleCloudsTest_cloudSector;
static SithSector sithParticleCloudsTest_otherSector;
static SithSector sithParticleCloudsTest_visibleSector;
static rdCamera sithParticleCloudsTest_camera;
static SithWorld* sithParticleCloudsTest_pSavedWorld;
static rdCamera* sithParticleCloudsTest_pSavedCamera;
static bool sithParticleCloudsTest_bSavedEffectEnabled;
static SithSector* sithParticleCloudsTest_pVisibleSector;
static SithParticleCloudsTestCall sithParticleCloudsTest_aCalls[SITHPARTICLECLOUDSTEST_MAXCALLS];
static size_t sithParticleCloudsTest_numCalls;

bool J3DAPI sithParticleCloudsTest_IsThingSectorVisible(const SithSector* pSector)
{
    return pSector && pSector == sithParticleCloudsTest_pVisibleSector;
}

int J3DAPI sithParticleCloudsTest_DrawThing(SithThing* pThing)
{
    if ( sithParticleCloudsTest_numCalls < SITHPARTICLECLOUDSTEST_MAXCALLS )
    {
        SithParticleCloudsTestCall* pCall = &sithParticleCloudsTest_aCalls[sithParticleCloudsTest_numCalls];
        pCall->pThing       = pThing;
        pCall->dvec         = pThing->orient.dvec;
        pCall->pos          = pThing->pos;
        pCall->frustumCull  = pThing->renderData.frustumCull;
        pCall->ambientLight = rdCamera_g_pCurCamera->ambientLight;
    }
    ++sithParticleCloudsTest_numCalls;
    return 1;
}

static void sithParticleCloudsTest_ResetCalls(void)
{
    sithParticleCloudsTest_numCalls = 0;
    memset(sithParticleCloudsTest_aCalls, 0, sizeof(sithParticleCloudsTest_aCalls));
}

static void sithParticleCloudsTest_InitSector(SithSector* pSector,
    rdVector4 ambientLight, rdVector4 extraLight)
{
    memset(pSector, 0, sizeof(*pSector));
    pSector->ambientLight = ambientLight;
    pSector->extraLight   = extraLight;
}

static void sithParticleCloudsTest_InitParticle(rdParticle* pParticle)
{
    memset(pParticle, 0, sizeof(*pParticle));
    pParticle->bEffect       = true;
    pParticle->secEffectAge  = 0.5f;
    pParticle->secEffectLife = 1.0f;
    pParticle->radius        = 5.0f;
    pParticle->size          = 1.0f;
    pParticle->effectStyle.motion     = RDPARTICLE_MOTION_DRIFT;
    pParticle->effectStyle.minRadius  = 0.0f;
    pParticle->effectStyle.maxRadius  = 10.0f;
    pParticle->effectStyle.minLife    = 1.0f;
    pParticle->effectStyle.maxLife    = 1.0f;
    pParticle->effectStyle.minSize    = 1.0f;
    pParticle->effectStyle.maxSize    = 1.0f;
    pParticle->effectStyle.nearBox    = 2.0f;
    for ( size_t i = 0; i < 4u; ++i )
    {
        pParticle->effectStyle.aSizeCurve[i] = 1.0f;
        pParticle->effectStyle.aColorCurve[i] = (rdVector4){ 1.0f, 1.0f, 1.0f, 1.0f };
    }
}

static void sithParticleCloudsTest_InitThing(SithThing* pThing, SithSector* pSector,
    rdParticle* pParticle, rdVector3 pos)
{
    memset(pThing, 0, sizeof(*pThing));
    pThing->type                         = SITH_THING_PARTICLE;
    pThing->pInSector                    = pSector;
    pThing->pos                          = pos;
    pThing->orient.rvec                  = (rdVector3){ 0.0f, 1.0f, 0.0f };
    pThing->orient.lvec                  = (rdVector3){ -1.0f, 0.0f, 0.0f };
    pThing->orient.uvec                  = (rdVector3){ 0.0f, 0.0f, 1.0f };
    pThing->orient.dvec                  = (rdVector3){ 99.0f, 98.0f, 97.0f };
    pThing->renderData.type              = RD_THING_PARTICLE;
    pThing->renderData.data.pParticle    = pParticle;
    pThing->renderData.frustumCull       = RDFRUSTUMCULL_OUTSIDE;
}

static void sithParticleCloudsTest_SetCameraPos(rdVector3 pos)
{
    sithParticleCloudsTest_camera.viewMatrix = (rdMatrix34){
        { 1.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f },
        { -pos.x, -pos.y, -pos.z }
    };
}

TEST_SETUP(sithParticleClouds)
{
    sithParticleCloudsTest_pSavedWorld         = sithWorld_g_pCurrentWorld;
    sithParticleCloudsTest_pSavedCamera        = rdCamera_g_pCurCamera;
    sithParticleCloudsTest_bSavedEffectEnabled = rdParticle_IsEffectEnabled();

    memset(&sithParticleCloudsTest_world, 0, sizeof(sithParticleCloudsTest_world));
    memset(&sithParticleCloudsTest_camera, 0, sizeof(sithParticleCloudsTest_camera));
    memset(sithParticleCloudsTest_aThings, 0, sizeof(sithParticleCloudsTest_aThings));
    sithParticleCloudsTest_InitSector(&sithParticleCloudsTest_cloudSector,
        (rdVector4){ 0.4f, 0.3f, 0.2f, 1.0f }, (rdVector4){ 0.2f, 0.1f, 0.05f, 0.5f });
    sithParticleCloudsTest_InitSector(&sithParticleCloudsTest_otherSector,
        (rdVector4){ 0.5f, 0.1f, 0.2f, 1.0f }, (rdVector4){ 0.0f, 0.2f, 0.0f, 0.0f });
    sithParticleCloudsTest_InitSector(&sithParticleCloudsTest_visibleSector,
        (rdVector4){ 0.4f, 0.3f, 0.2f, 1.0f }, (rdVector4){ 0.2f, 0.1f, 0.05f, 0.5f });

    sithParticleCloudsTest_world.aThings = sithParticleCloudsTest_aThings;
    sithParticleCloudsTest_world.numThings = 0;
    sithWorld_g_pCurrentWorld = &sithParticleCloudsTest_world;

    sithParticleCloudsTest_SetCameraPos((rdVector3){ 5.0f, 0.0f, 0.0f });
    sithParticleCloudsTest_camera.ambientLight = (rdVector4){ 0.11f, 0.22f, 0.33f, 0.44f };
    rdCamera_g_pCurCamera = &sithParticleCloudsTest_camera;

    sithParticleCloudsTest_pVisibleSector = &sithParticleCloudsTest_otherSector;
    rdParticle_SetEffectEnabled(true);
    sithParticleCloudsTest_ResetCalls();
}

TEST_TEAR_DOWN(sithParticleClouds)
{
    rdParticle_SetEffectEnabled(sithParticleCloudsTest_bSavedEffectEnabled);
    sithWorld_g_pCurrentWorld = sithParticleCloudsTest_pSavedWorld;
    rdCamera_g_pCurCamera = sithParticleCloudsTest_pSavedCamera;
}

TEST(sithParticleClouds, DrawsUnseenCloudAndRestoresThingAndCamera)
{
    rdParticle particle;
    sithParticleCloudsTest_InitParticle(&particle);
    SithThing thing;
    sithParticleCloudsTest_InitThing(&thing, &sithParticleCloudsTest_cloudSector,
        &particle, (rdVector3){ 7.0f, 0.0f, 0.0f });
    sithParticleCloudsTest_world.aThings[0] = thing;
    sithParticleCloudsTest_world.numThings = 1;

    const SithThing beforeThing = thing;
    const rdCamera beforeCamera = sithParticleCloudsTest_camera;
    const rdVector4 beforeAmbient = sithParticleCloudsTest_camera.ambientLight;

    sithParticleClouds_DrawUnseen();

    TEST_ASSERT_EQUAL_size_t(1u, sithParticleCloudsTest_numCalls);
    const SithParticleCloudsTestCall* pCall = &sithParticleCloudsTest_aCalls[0];
    TEST_ASSERT_EQUAL_PTR(&sithParticleCloudsTest_world.aThings[0], pCall->pThing);
    TEST_ASSERT_EQUAL_MEMORY(&thing.pos, &pCall->dvec, sizeof(rdVector3));
    TEST_ASSERT_EQUAL_MEMORY(&thing.pos, &pCall->pos, sizeof(rdVector3));
    TEST_ASSERT_EQUAL_INT(RDFRUSTUMCULL_INSIDE, pCall->frustumCull);

    // Sector ambient + extra, clamped and with alpha cleared.
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.6f, pCall->ambientLight.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.4f, pCall->ambientLight.green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.25f, pCall->ambientLight.blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pCall->ambientLight.alpha);

    TEST_ASSERT_EQUAL_MEMORY(&beforeThing, &sithParticleCloudsTest_world.aThings[0], sizeof(SithThing));
    TEST_ASSERT_EQUAL_MEMORY(&beforeAmbient, &sithParticleCloudsTest_camera.ambientLight, sizeof(rdVector4));
    TEST_ASSERT_EQUAL_MEMORY(&beforeCamera, &sithParticleCloudsTest_camera, sizeof(rdCamera));
}

TEST(sithParticleClouds, FlatThingLightIsAddedToSectorAmbient)
{
    rdParticle particle;
    sithParticleCloudsTest_InitParticle(&particle);
    SithThing thing;
    sithParticleCloudsTest_InitThing(&thing, &sithParticleCloudsTest_cloudSector,
        &particle, (rdVector3){ 7.0f, 0.0f, 0.0f });
    thing.flags = SITH_TF_EMITLIGHT;
    thing.light.color = (rdVector4){ 0.8f, 0.2f, 0.4f, 0.005f };
    sithParticleCloudsTest_world.aThings[0] = thing;
    sithParticleCloudsTest_world.numThings = 1;
    const rdVector4 beforeAmbient = sithParticleCloudsTest_camera.ambientLight;

    sithParticleClouds_DrawUnseen();

    TEST_ASSERT_EQUAL_size_t(1u, sithParticleCloudsTest_numCalls);
    const rdVector4* pAmbient = &sithParticleCloudsTest_aCalls[0].ambientLight;
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pAmbient->red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.6f, pAmbient->green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.65f, pAmbient->blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pAmbient->alpha);
    TEST_ASSERT_EQUAL_MEMORY(&beforeAmbient, &sithParticleCloudsTest_camera.ambientLight, sizeof(rdVector4));
}

TEST(sithParticleClouds, SkipsSeenFarInactiveAndNonCloudThings)
{
    rdParticle particle;
    sithParticleCloudsTest_InitParticle(&particle);
    const float drawRadius = rdParticleEffect_GetDrawRadius(&particle);
    TEST_ASSERT_TRUE(drawRadius > 10.0f && drawRadius < 12.0f);
    SithThing thing;
    sithParticleCloudsTest_InitThing(&thing, &sithParticleCloudsTest_cloudSector,
        &particle, (rdVector3){ 5.0f + drawRadius - 0.25f, 0.0f, 0.0f });
    sithParticleCloudsTest_world.aThings[0] = thing;
    sithParticleCloudsTest_world.numThings = 1;

    // Just inside the draw radius is drawn.
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(1u, sithParticleCloudsTest_numCalls);

    // Seen sector: skipped.
    sithParticleCloudsTest_ResetCalls();
    sithParticleCloudsTest_pVisibleSector = &sithParticleCloudsTest_cloudSector;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    sithParticleCloudsTest_pVisibleSector = &sithParticleCloudsTest_otherSector;

    // Just outside the draw radius: skipped.
    sithParticleCloudsTest_ResetCalls();
    sithParticleCloudsTest_world.aThings[0].pos = (rdVector3){ 5.0f + drawRadius + 0.25f, 0.0f, 0.0f };
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    sithParticleCloudsTest_world.aThings[0].pos = thing.pos;

    const SithThingFlag aSkipFlags[] = { SITH_TF_DISABLED, SITH_TF_INVISIBLE, SITH_TF_DESTROYED };
    for ( size_t i = 0; i < STD_ARRAYLEN(aSkipFlags); ++i )
    {
        sithParticleCloudsTest_ResetCalls();
        sithParticleCloudsTest_world.aThings[0].flags = aSkipFlags[i];
        sithParticleClouds_DrawUnseen();
        TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    }
    sithParticleCloudsTest_world.aThings[0].flags = 0;

    // Not an active enhanced cloud.
    sithParticleCloudsTest_ResetCalls();
    rdParticle_SetEffectEnabled(false);
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    rdParticle_SetEffectEnabled(true);

    sithParticleCloudsTest_ResetCalls();
    particle.bEffect = false;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    particle.bEffect = true;

    sithParticleCloudsTest_ResetCalls();
    particle.secEffectLife = 0.0f;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    particle.secEffectLife = 1.0f;

    sithParticleCloudsTest_ResetCalls();
    particle.effectStyle.nearBox = 0.0f;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    particle.effectStyle.nearBox = 2.0f;

    // Not a particle cloud thing or missing sector/cloud data.
    sithParticleCloudsTest_ResetCalls();
    sithParticleCloudsTest_world.aThings[0].renderData.type = RD_THING_MODEL3;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    sithParticleCloudsTest_world.aThings[0].renderData.type = RD_THING_PARTICLE;

    sithParticleCloudsTest_ResetCalls();
    sithParticleCloudsTest_world.aThings[0].renderData.data.pParticle = NULL;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    sithParticleCloudsTest_world.aThings[0].renderData.data.pParticle = &particle;

    sithParticleCloudsTest_ResetCalls();
    sithParticleCloudsTest_world.aThings[0].pInSector = NULL;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    sithParticleCloudsTest_world.aThings[0].pInSector = &sithParticleCloudsTest_cloudSector;

    sithParticleCloudsTest_ResetCalls();
    sithParticleCloudsTest_world.aThings[0].type = SITH_THING_EXPLOSION;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
}

TEST(sithParticleClouds, DrawsEachUnseenCloudOnceInThingOrderWithItsOwnSectorLight)
{
    rdParticle aParticles[3];
    for ( size_t i = 0; i < STD_ARRAYLEN(aParticles); ++i )
    {
        sithParticleCloudsTest_InitParticle(&aParticles[i]);
    }

    SithThing* pThings = sithParticleCloudsTest_world.aThings;
    sithParticleCloudsTest_InitThing(&pThings[0], &sithParticleCloudsTest_cloudSector,
        &aParticles[0], (rdVector3){ 6.0f, 0.0f, 0.0f });
    sithParticleCloudsTest_InitThing(&pThings[1], &sithParticleCloudsTest_visibleSector,
        &aParticles[1], (rdVector3){ 6.0f, 0.0f, 0.0f });
    sithParticleCloudsTest_InitThing(&pThings[2], &sithParticleCloudsTest_otherSector,
        &aParticles[2], (rdVector3){ 7.0f, 0.0f, 0.0f });
    sithParticleCloudsTest_world.numThings = 3;
    sithParticleCloudsTest_pVisibleSector = &sithParticleCloudsTest_visibleSector;

    sithParticleClouds_DrawUnseen();

    TEST_ASSERT_EQUAL_size_t(2u, sithParticleCloudsTest_numCalls);
    TEST_ASSERT_EQUAL_PTR(&pThings[0], sithParticleCloudsTest_aCalls[0].pThing);
    TEST_ASSERT_EQUAL_PTR(&pThings[2], sithParticleCloudsTest_aCalls[1].pThing);

    // Each call gets its own sector's ambient + extra light.
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.6f, sithParticleCloudsTest_aCalls[0].ambientLight.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.4f, sithParticleCloudsTest_aCalls[0].ambientLight.green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.25f, sithParticleCloudsTest_aCalls[0].ambientLight.blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f, sithParticleCloudsTest_aCalls[1].ambientLight.red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.3f, sithParticleCloudsTest_aCalls[1].ambientLight.green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.2f, sithParticleCloudsTest_aCalls[1].ambientLight.blue);
}

TEST(sithParticleClouds, SafeWithoutWorldCameraOrThings)
{
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);

    sithWorld_g_pCurrentWorld = NULL;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    sithWorld_g_pCurrentWorld = &sithParticleCloudsTest_world;

    sithParticleCloudsTest_world.numThings = 1;
    sithParticleCloudsTest_world.aThings = NULL;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    sithParticleCloudsTest_world.aThings = sithParticleCloudsTest_aThings;
    sithParticleCloudsTest_world.numThings = 0;

    rdCamera_g_pCurCamera = NULL;
    sithParticleClouds_DrawUnseen();
    TEST_ASSERT_EQUAL_size_t(0u, sithParticleCloudsTest_numCalls);
    rdCamera_g_pCurCamera = &sithParticleCloudsTest_camera;
}

TEST_GROUP_RUNNER(sithParticleClouds)
{
    RUN_TEST_CASE(sithParticleClouds, DrawsUnseenCloudAndRestoresThingAndCamera);
    RUN_TEST_CASE(sithParticleClouds, FlatThingLightIsAddedToSectorAmbient);
    RUN_TEST_CASE(sithParticleClouds, SkipsSeenFarInactiveAndNonCloudThings);
    RUN_TEST_CASE(sithParticleClouds, DrawsEachUnseenCloudOnceInThingOrderWithItsOwnSectorLight);
    RUN_TEST_CASE(sithParticleClouds, SafeWithoutWorldCameraOrThings);
}
