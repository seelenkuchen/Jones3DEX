#include <unity_fixture.h>

#include <math.h>
#include <string.h>

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Engine/rdClip.h>
#include <rdroid/Engine/rdQClip.h>
#include <rdroid/Primitives/rdParticleEffect.h>
#include <rdroid/Primitives/rdParticleEffectDraw.h>
#include <rdroid/Raster/rdCache.h>

#include <sith/Engine/sithExplosionRing.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/World/sithTemplate.h>
#include <sith/World/sithWorld.h>
#include <std/General/stdUtil.h>

#define SITHEXPLOSIONRINGTEST_MAXCALLS 16u

TEST_GROUP(sithExplosionRing);

typedef struct sSithExplosionRingTestCall
{
    rdThingType thingType;
    bool bEffect;
    uint32_t seed;
    float age;
    float life;
    float size;
    size_t numVertices;
    rdLightMode lightingMode;
    rdMaterial* pMaterial;
    rdParticleStyle style;
    int aCelNums[64];
    rdMatrix34 orient;
} SithExplosionRingTestCall;

static SithThing sithExplosionRingTest_template;
static rdParticle sithExplosionRingTest_particle;
static rdMaterial sithExplosionRingTest_material;
static bool sithExplosionRingTest_bTemplateFound;
static size_t sithExplosionRingTest_numLookups;
static const char* sithExplosionRingTest_pLastLookupName;
static size_t sithExplosionRingTest_numGetTemplateCalls;

static SithExplosionRingTestCall sithExplosionRingTest_aCalls[SITHEXPLOSIONRINGTEST_MAXCALLS];
static size_t sithExplosionRingTest_numCalls;

static rdCamera sithExplosionRingTest_camera;
static rdClipFrustum sithExplosionRingTest_frustum;
static rdCamera* sithExplosionRingTest_pSavedCamera;
static SithWorld* sithExplosionRingTest_pSavedWorld;

static rdCacheProcEntry sithExplosionRingTest_scratch;
static StdVertexTL sithExplosionRingTest_aScratchVerts[4];
static rdVector4 sithExplosionRingTest_aScratchIntensities[4];
static size_t sithExplosionRingTest_numAlphaFaces;
static rdFaceFlags sithExplosionRingTest_lastFaceFlags;
static rdLightMode sithExplosionRingTest_lastFaceLighting;
static rdMaterial* sithExplosionRingTest_pLastFaceMaterial;

static uint32_t sithExplosionRingTest_savedMsecGameTime;
static float sithExplosionRingTest_savedSecGameTime;
static float sithExplosionRingTest_savedSecRenderGameTime;
static int sithExplosionRingTest_savedFixedStep;
static bool sithExplosionRingTest_savedEnabled;

static void sithExplosionRingTest_ResetCalls(void)
{
    sithExplosionRingTest_numCalls      = 0;
    sithExplosionRingTest_numAlphaFaces = 0;
    sithExplosionRingTest_lastFaceFlags = 0;
    sithExplosionRingTest_lastFaceLighting = RD_LIGHTING_NONE;
    sithExplosionRingTest_pLastFaceMaterial = NULL;
}

SithThing* J3DAPI sithExplosionRingTest_CacheFind(const char* pName)
{
    ++sithExplosionRingTest_numLookups;
    sithExplosionRingTest_pLastLookupName = pName;
    if ( !sithExplosionRingTest_bTemplateFound || !pName || strcmp(pName, "+imp2_dust") != 0 )
    {
        return NULL;
    }
    return &sithExplosionRingTest_template;
}

SithThing* J3DAPI sithExplosionRingTest_ForbiddenGetTemplate(const char* pName)
{
    (void)pName;
    ++sithExplosionRingTest_numGetTemplateCalls;
    TEST_FAIL_MESSAGE("sithExplosionRing_Add must not call sithTemplate_GetTemplate");
    return NULL;
}

rdCacheProcEntry* sithExplosionRingTest_GetAlphaProcEntry(void)
{
    memset(&sithExplosionRingTest_scratch, 0, sizeof(sithExplosionRingTest_scratch));
    sithExplosionRingTest_scratch.aVertices        = sithExplosionRingTest_aScratchVerts;
    sithExplosionRingTest_scratch.aVertIntensities = sithExplosionRingTest_aScratchIntensities;
    return &sithExplosionRingTest_scratch;
}

void J3DAPI sithExplosionRingTest_AddAlphaProcFace(size_t numVertices)
{
    (void)numVertices;
    ++sithExplosionRingTest_numAlphaFaces;
    sithExplosionRingTest_lastFaceFlags    = sithExplosionRingTest_scratch.flags;
    sithExplosionRingTest_lastFaceLighting = sithExplosionRingTest_scratch.lightingMode;
    sithExplosionRingTest_pLastFaceMaterial = sithExplosionRingTest_scratch.pMaterial;
}

void J3DAPI sithExplosionRingTest_VerticesToPlane(rdCacheProcEntry* pProcFace,
    const rdVector3* aVerts, const rdVector2* aTexVerts, size_t numVerts)
{
    for ( size_t i = 0; i < numVerts && i < 4u; ++i )
    {
        pProcFace->aVertices[i].sx = aVerts[i].x;
        pProcFace->aVertices[i].sy = aVerts[i].y;
        pProcFace->aVertices[i].sz = aVerts[i].z;
        pProcFace->aVertices[i].tu = aTexVerts[i].x;
        pProcFace->aVertices[i].tv = aTexVerts[i].y;
    }
}

size_t J3DAPI sithExplosionRingTest_VerticesInFrustrum(const rdClipFrustum* pFrustum,
    const rdVector3* aVertices, size_t numVertices)
{
    (void)pFrustum;
    (void)aVertices;
    return numVertices;
}

int J3DAPI sithExplosionRingTest_Draw(const rdThing* pParticle, const rdMatrix34* pOrient)
{
    if ( sithExplosionRingTest_numCalls < SITHEXPLOSIONRINGTEST_MAXCALLS
        && pParticle && pParticle->data.pParticle && pOrient )
    {
        SithExplosionRingTestCall* pCall = &sithExplosionRingTest_aCalls[sithExplosionRingTest_numCalls];
        memset(pCall, 0, sizeof(*pCall));
        const rdParticle* pParticleData = pParticle->data.pParticle;
        pCall->thingType      = pParticle->type;
        pCall->bEffect        = pParticleData->bEffect;
        pCall->seed           = pParticleData->effectSeed;
        pCall->age            = pParticleData->secEffectAge;
        pCall->life           = pParticleData->secEffectLife;
        pCall->size           = pParticleData->size;
        pCall->numVertices    = pParticleData->numVertices;
        pCall->lightingMode   = pParticleData->lightningMode;
        pCall->pMaterial      = pParticleData->pMaterial;
        pCall->style          = pParticleData->effectStyle;
        pCall->orient         = *pOrient;
        if ( pParticleData->aVertMatCelNums )
        {
            for ( size_t i = 0; i < 64u; ++i )
            {
                pCall->aCelNums[i] = pParticleData->aVertMatCelNums[i];
            }
        }
    }
    ++sithExplosionRingTest_numCalls;
    return rdParticleEffect_Draw(pParticle, pOrient);
}

TEST_SETUP(sithExplosionRing)
{
    sithExplosionRingTest_savedMsecGameTime      = sithTime_g_msecGameTime;
    sithExplosionRingTest_savedSecGameTime       = sithTime_g_secGameTime;
    sithExplosionRingTest_savedSecRenderGameTime = sithTime_g_secRenderGameTime;
    sithExplosionRingTest_savedFixedStep         = sithTime_g_bFixedStep;
    sithExplosionRingTest_savedEnabled           = rdParticle_IsEffectEnabled();
    sithExplosionRingTest_pSavedCamera           = rdCamera_g_pCurCamera;
    sithExplosionRingTest_pSavedWorld            = sithWorld_g_pCurrentWorld;

    sithTime_g_bFixedStep         = 0;
    sithTime_g_msecGameTime       = 0;
    sithTime_g_secGameTime        = 0.0f;
    sithTime_g_secRenderGameTime  = 0.0f;

    rdParticle_SetEffectEnabled(false);
    sithExplosionRing_Clear();

    memset(&sithExplosionRingTest_template, 0, sizeof(sithExplosionRingTest_template));
    memset(&sithExplosionRingTest_particle, 0, sizeof(sithExplosionRingTest_particle));
    memset(&sithExplosionRingTest_material, 0, sizeof(sithExplosionRingTest_material));
    sithExplosionRingTest_material.numCels = 4;
    sithExplosionRingTest_particle.pMaterial = &sithExplosionRingTest_material;
    sithExplosionRingTest_template.type = SITH_THING_PARTICLE;
    sithExplosionRingTest_template.renderData.type = RD_THING_PARTICLE;
    sithExplosionRingTest_template.renderData.data.pParticle = &sithExplosionRingTest_particle;
    sithExplosionRingTest_bTemplateFound = true;
    sithExplosionRingTest_numLookups     = 0;
    sithExplosionRingTest_pLastLookupName = NULL;
    sithExplosionRingTest_numGetTemplateCalls = 0;

    memset(&sithExplosionRingTest_frustum, 0, sizeof(sithExplosionRingTest_frustum));
    memset(&sithExplosionRingTest_camera, 0, sizeof(sithExplosionRingTest_camera));
    sithExplosionRingTest_camera.viewMatrix = (rdMatrix34){
        { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }
    };
    sithExplosionRingTest_camera.ambientLight = (rdVector4){ 1.0f, 1.0f, 1.0f, 1.0f };
    sithExplosionRingTest_camera.pFrustum     = &sithExplosionRingTest_frustum;
    rdCamera_g_pCurCamera = &sithExplosionRingTest_camera;
    sithWorld_g_pCurrentWorld = NULL;

    sithExplosionRingTest_ResetCalls();
}

TEST_TEAR_DOWN(sithExplosionRing)
{
    sithExplosionRing_Clear();
    rdParticle_SetEffectEnabled(sithExplosionRingTest_savedEnabled);
    rdCamera_g_pCurCamera = sithExplosionRingTest_pSavedCamera;
    sithWorld_g_pCurrentWorld = sithExplosionRingTest_pSavedWorld;
    sithTime_g_msecGameTime      = sithExplosionRingTest_savedMsecGameTime;
    sithTime_g_secGameTime       = sithExplosionRingTest_savedSecGameTime;
    sithTime_g_secRenderGameTime = sithExplosionRingTest_savedSecRenderGameTime;
    sithTime_g_bFixedStep        = sithExplosionRingTest_savedFixedStep;
}

static void sithExplosionRingTest_SetClock(uint32_t msec)
{
    sithTime_g_msecGameTime      = msec;
    sithTime_g_secGameTime       = (float)msec * 0.001f;
    sithTime_g_secRenderGameTime = sithTime_g_secGameTime;
}

static void sithExplosionRingTest_SetRenderTime(float sec)
{
    sithTime_g_secGameTime       = sec;
    sithTime_g_secRenderGameTime = sec;
}

static void sithExplosionRingTest_InitExplosion(SithThing* pThing, SithSector* pSector,
    float range, float damage, uint32_t signature, rdVector3 pos)
{
    memset(pThing, 0, sizeof(*pThing));
    pThing->type                                 = SITH_THING_EXPLOSION;
    pThing->pInSector                            = pSector;
    pThing->signature                            = signature;
    pThing->pos                                  = pos;
    pThing->thingInfo.explosionInfo.range        = range;
    pThing->thingInfo.explosionInfo.damage       = damage;
}

TEST(sithExplosionRing, BuildStyleMatchesTheRingStyle)
{
    rdParticleStyle style;
    memset(&style, 0xA5, sizeof(style));
    TEST_ASSERT_TRUE(sithExplosionRing_BuildStyle(2.0f, &style));
    TEST_ASSERT_EQUAL_INT(RDPARTICLE_MOTION_RING, style.motion);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, style.countScale);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.minRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.1f, style.maxRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 10.0f, style.minSpeed);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 13.0f, style.maxSpeed);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 4.0f, style.drag);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.gravity);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.swayRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.swayRate);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f, style.minLife);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, style.maxLife);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.6f, style.minSize);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.4f, style.maxSize);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.maxSpin);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, style.aSizeCurve[0]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, style.aSizeCurve[1]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.7f, style.aSizeCurve[2]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.3f, style.aSizeCurve[3]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, style.aColorCurve[0].red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.95f, style.aColorCurve[0].green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.8f, style.aColorCurve[0].blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, style.aColorCurve[0].alpha);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, style.aColorCurve[1].red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.7f, style.aColorCurve[1].green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.35f, style.aColorCurve[1].blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.9f, style.aColorCurve[1].alpha);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, style.aColorCurve[2].red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.4f, style.aColorCurve[2].green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.15f, style.aColorCurve[2].blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f, style.aColorCurve[2].alpha);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.6f, style.aColorCurve[3].red);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.15f, style.aColorCurve[3].green);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.05f, style.aColorCurve[3].blue);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, style.aColorCurve[3].alpha);

    TEST_ASSERT_FALSE(sithExplosionRing_BuildStyle(1.0f, NULL));
}

TEST(sithExplosionRing, AddRejectsInvalidExplosionsAndReadsTheThingOnly)
{
    SithSector sector;
    memset(&sector, 0, sizeof(sector));
    SithThing explosion;
    sithExplosionRingTest_InitExplosion(&explosion, &sector, 1.0f, 1.0f, 123u, (rdVector3){ 1.0f, 2.0f, 3.0f });

    unsigned char aBefore[sizeof(SithThing)];
    memcpy(aBefore, &explosion, sizeof(aBefore));

    rdParticle_SetEffectEnabled(true);
    sithExplosionRing_Clear();
    sithExplosionRingTest_numLookups = 0;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRingTest_numLookups);
    TEST_ASSERT_EQUAL_STRING("+imp2_dust", sithExplosionRingTest_pLastLookupName);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numGetTemplateCalls);
    TEST_ASSERT_EQUAL_MEMORY(aBefore, &explosion, sizeof(aBefore));
    sithExplosionRing_Clear();

    // Option off: no ring and no template lookup.
    rdParticle_SetEffectEnabled(false);
    sithExplosionRingTest_numLookups = 0;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numLookups);

    rdParticle_SetEffectEnabled(true);
    sithExplosionRing_Add(NULL);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());

    explosion.type = SITH_THING_ACTOR;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    explosion.type = SITH_THING_EXPLOSION;

    explosion.thingInfo.explosionInfo.damage = 0.0f;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    explosion.thingInfo.explosionInfo.damage = -1.0f;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    explosion.thingInfo.explosionInfo.damage = 1.0f;

    explosion.thingInfo.explosionInfo.range = nextafterf(0.4f, 0.0f);
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    explosion.thingInfo.explosionInfo.range = 0.4f;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRing_GetCount());
    sithExplosionRing_Clear();
    explosion.thingInfo.explosionInfo.range = NAN;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    explosion.thingInfo.explosionInfo.range = INFINITY;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    explosion.thingInfo.explosionInfo.range = 1.0f;

    explosion.pInSector = NULL;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    explosion.pInSector = &sector;
    sector.flags = SITH_SECTOR_UNDERWATER;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    sector.flags = 0;

    sithExplosionRingTest_bTemplateFound = false;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    sithExplosionRingTest_bTemplateFound = true;

    sithExplosionRingTest_template.renderData.type = RD_THING_MODEL3;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    sithExplosionRingTest_template.renderData.type = RD_THING_PARTICLE;

    sithExplosionRingTest_template.renderData.data.pParticle = NULL;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    sithExplosionRingTest_template.renderData.data.pParticle = &sithExplosionRingTest_particle;

    sithExplosionRingTest_particle.pMaterial = NULL;
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    sithExplosionRingTest_particle.pMaterial = &sithExplosionRingTest_material;
}

TEST(sithExplosionRing, PoolHoldsEightAndReplacesTheOldest)
{
    SithSector sector;
    memset(&sector, 0, sizeof(sector));
    rdParticle_SetEffectEnabled(true);
    sithExplosionRingTest_SetClock(1000u);
    sithExplosionRing_Clear();

    SithThing aExplosions[9];
    for ( size_t i = 0; i < STD_ARRAYLEN(aExplosions); ++i )
    {
        sithExplosionRingTest_InitExplosion(&aExplosions[i], &sector, 1.0f, 1.0f, (uint32_t)i + 1u,
            (rdVector3){ (float)i + 1.0f, 0.0f, 0.0f });
        sithExplosionRing_Add(&aExplosions[i]);
        if ( i < 8u )
        {
            TEST_ASSERT_EQUAL_size_t(i + 1u, sithExplosionRing_GetCount());
        }
    }
    TEST_ASSERT_EQUAL_size_t(8u, sithExplosionRing_GetCount());

    sithExplosionRingTest_SetRenderTime(1.0f);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(8u, sithExplosionRingTest_numCalls);
    for ( size_t i = 0; i < 8u; ++i )
    {
        TEST_ASSERT_EQUAL_UINT32((uint32_t)i + 2u, sithExplosionRingTest_aCalls[i].seed);
        TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)i + 2.0f, sithExplosionRingTest_aCalls[i].orient.dvec.x);
    }
    TEST_ASSERT_EQUAL_size_t(8u, sithExplosionRing_GetCount());
}

TEST(sithExplosionRing, DrawFreesFinishedKeepsFutureAndClearsWhenOff)
{
    SithSector sector;
    memset(&sector, 0, sizeof(sector));
    SithThing explosion;
    sithExplosionRingTest_InitExplosion(&explosion, &sector, 1.0f, 1.0f, 321u, (rdVector3){ 4.0f, 5.0f, 6.0f });

    rdParticle_SetEffectEnabled(true);
    sithExplosionRingTest_SetClock(1000u);
    sithExplosionRing_Clear();
    sithExplosionRing_Add(&explosion);

    // -0.1..0: keep the future ring, draw nothing.
    sithExplosionRingTest_SetRenderTime(0.95f);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numAlphaFaces);

    // Below -0.1: free.
    sithExplosionRingTest_SetRenderTime(0.89f);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numCalls);

    // At and below 0.7: free; at 0.0 the ring draws.
    sithExplosionRing_Clear();
    sithExplosionRing_Add(&explosion);
    sithExplosionRingTest_SetRenderTime(1.0f);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRingTest_numCalls);
    TEST_ASSERT_TRUE(sithExplosionRingTest_numAlphaFaces > 0u);

    sithExplosionRingTest_SetRenderTime(1.7f);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numCalls);

    // Option off clears recorded rings and draws nothing.
    sithExplosionRing_Clear();
    sithExplosionRing_Add(&explosion);
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRing_GetCount());
    rdParticle_SetEffectEnabled(false);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(0u, sithExplosionRingTest_numAlphaFaces);
}

TEST(sithExplosionRing, DrawBuildsTheLocalCloudAndFaces)
{
    SithSector sector;
    memset(&sector, 0, sizeof(sector));
    SithThing explosion;
    sithExplosionRingTest_InitExplosion(&explosion, &sector, 1.0f, 1.0f, 777u,
        (rdVector3){ 1.5f, -2.0f, 3.0f });

    rdParticle_SetEffectEnabled(true);
    sithExplosionRingTest_SetClock(1000u);
    sithExplosionRing_Clear();
    sithExplosionRing_Add(&explosion);

    sithExplosionRingTest_SetRenderTime(1.1f);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();

    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRing_GetCount());
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRingTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(192u, sithExplosionRingTest_numAlphaFaces);
    const SithExplosionRingTestCall* pCall = &sithExplosionRingTest_aCalls[0];
    TEST_ASSERT_EQUAL_INT(RD_THING_PARTICLE, pCall->thingType);
    TEST_ASSERT_TRUE(pCall->bEffect);
    TEST_ASSERT_EQUAL_UINT32(777u, pCall->seed);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.1f, pCall->age);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.7f, pCall->life);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.05f, pCall->size);
    TEST_ASSERT_EQUAL_size_t(64u, pCall->numVertices);
    TEST_ASSERT_EQUAL_INT(RD_LIGHTING_NONE, pCall->lightingMode);
    TEST_ASSERT_EQUAL_PTR(&sithExplosionRingTest_material, pCall->pMaterial);
    for ( size_t i = 0; i < 64u; ++i )
    {
        TEST_ASSERT_EQUAL_INT((int)(i % 4u), pCall->aCelNums[i]);
    }

    rdParticleStyle expectedStyle;
    TEST_ASSERT_TRUE(sithExplosionRing_BuildStyle(1.0f, &expectedStyle));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expectedStyle.maxRadius, pCall->style.maxRadius);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expectedStyle.minSpeed, pCall->style.minSpeed);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, expectedStyle.maxSpeed, pCall->style.maxSpeed);
    TEST_ASSERT_EQUAL_INT(RDPARTICLE_MOTION_RING, pCall->style.motion);

    TEST_ASSERT_EQUAL_FLOAT(1.0f, pCall->orient.rvec.x);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, pCall->orient.rvec.y);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, pCall->orient.lvec.y);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, pCall->orient.uvec.z);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.5f, pCall->orient.dvec.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, -2.0f, pCall->orient.dvec.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, pCall->orient.dvec.z);

    TEST_ASSERT_EQUAL_HEX32(RD_FF_ZWRITE_DISABLED | RD_FF_TEX_TRANSLUCENT,
        sithExplosionRingTest_lastFaceFlags & (RD_FF_ZWRITE_DISABLED | RD_FF_TEX_TRANSLUCENT));
    TEST_ASSERT_EQUAL_HEX32(0u, sithExplosionRingTest_lastFaceFlags & RD_FF_FOG_ENABLED);
    TEST_ASSERT_EQUAL_INT(RD_LIGHTING_LIT, sithExplosionRingTest_lastFaceLighting);
    TEST_ASSERT_EQUAL_PTR(&sithExplosionRingTest_material, sithExplosionRingTest_pLastFaceMaterial);

    // Cel numbers follow 0..3 modulo a different material cel count.
    sithExplosionRingTest_material.numCels = 2;
    sithExplosionRing_Clear();
    sithExplosionRing_Add(&explosion);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRingTest_numCalls);
    for ( size_t i = 0; i < 64u; ++i )
    {
        TEST_ASSERT_EQUAL_INT((int)(i % 2u), sithExplosionRingTest_aCalls[0].aCelNums[i]);
    }

    // The stored range is clamped to 2.0.
    sithExplosionRingTest_material.numCels = 4;
    explosion.thingInfo.explosionInfo.range = 5.0f;
    sithExplosionRing_Clear();
    sithExplosionRing_Add(&explosion);
    sithExplosionRingTest_ResetCalls();
    sithExplosionRing_Draw();
    TEST_ASSERT_EQUAL_size_t(1u, sithExplosionRingTest_numCalls);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.1f, sithExplosionRingTest_aCalls[0].size);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 13.0f, sithExplosionRingTest_aCalls[0].style.maxSpeed);
}

TEST_GROUP_RUNNER(sithExplosionRing)
{
    RUN_TEST_CASE(sithExplosionRing, BuildStyleMatchesTheRingStyle);
    RUN_TEST_CASE(sithExplosionRing, AddRejectsInvalidExplosionsAndReadsTheThingOnly);
    RUN_TEST_CASE(sithExplosionRing, PoolHoldsEightAndReplacesTheOldest);
    RUN_TEST_CASE(sithExplosionRing, DrawFreesFinishedKeepsFutureAndClearsWhenOff);
    RUN_TEST_CASE(sithExplosionRing, DrawBuildsTheLocalCloudAndFaces);
}
