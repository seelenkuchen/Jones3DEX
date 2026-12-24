// Added: M11.4b. Tests of the torch shadow-emitter collection: the flame/lamp model table, the
// emitter an added thing produces, what disqualifies a thing, and the list handed to the renderer.
// The std3D_SetShadowEmitters call is renamed to this suite's recorder by CMake, so the production
// End step runs exactly as in the game.
#include <unity_fixture.h>

#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdModel3.h>
#include <sith/Engine/sithCamera.h>
#include <sith/Engine/sithRender.h>
#include <sith/Engine/sithRenderShadowEmitters.h>
#include <sith/World/sithThing.h>
#include <std/General/std3D.h>
#include <std/General/stdUtil.h>

#include <math.h>
#include <string.h>

#define SITHRENDERSHADOWEMITTERSTEST_MAX 64

static StdShadowEmitter sithRenderShadowEmittersTest_aEmitters[SITHRENDERSHADOWEMITTERSTEST_MAX];
static size_t sithRenderShadowEmittersTest_numEmitters;
static size_t sithRenderShadowEmittersTest_numCalls;

// Added: M11.4b. The camera the distance cases measure from, and the one the suite found in place.
static SithCamera sithRenderShadowEmittersTest_camera;
static SithCamera* sithRenderShadowEmittersTest_pSavedCamera;

void sithRenderTest_SetShadowEmitters(const StdShadowEmitter* aEmitters, size_t numEmitters)
{
    ++sithRenderShadowEmittersTest_numCalls;

    if ( !aEmitters )
    {
        numEmitters = 0u;
    }
    else if ( numEmitters > SITHRENDERSHADOWEMITTERSTEST_MAX )
    {
        numEmitters = SITHRENDERSHADOWEMITTERSTEST_MAX;
    }

    sithRenderShadowEmittersTest_numEmitters = numEmitters;
    if ( numEmitters != 0u )
    {
        memcpy(sithRenderShadowEmittersTest_aEmitters, aEmitters,
            numEmitters * sizeof(StdShadowEmitter));
    }
}

static void sithRenderShadowEmittersTest_SetupThing(SithThing* pThing, rdModel3* pModel, const char* pName)
{
    memset(pThing, 0, sizeof(*pThing));
    memset(pModel, 0, sizeof(*pModel));
    STD_STRCPY(pModel->aName, pName);

    pThing->renderData.type          = RD_THING_MODEL3;
    pThing->renderData.data.pModel3  = pModel;
    pThing->pos.x                    = 1.0f;
    pThing->pos.y                    = 2.0f;
    pThing->pos.z                    = 3.0f;
    pThing->orient.uvec.x            = 0.0f;
    pThing->orient.uvec.y            = 0.0f;
    pThing->orient.uvec.z            = 1.0f;
}

TEST_GROUP(sithRenderShadowEmitters);

TEST_SETUP(sithRenderShadowEmitters)
{
    sithRenderShadowEmittersTest_pSavedCamera = sithCamera_g_pCurCamera;
    // The original cases keep the NULL-camera path; the distance cases install the origin camera.
    sithCamera_g_pCurCamera = NULL;
    memset(&sithRenderShadowEmittersTest_camera, 0, sizeof(sithRenderShadowEmittersTest_camera));

    memset(sithRenderShadowEmittersTest_aEmitters, 0, sizeof(sithRenderShadowEmittersTest_aEmitters));
    sithRenderShadowEmittersTest_numEmitters = 0;
    sithRenderShadowEmittersTest_numCalls    = 0;
    sithRenderShadowEmitters_Begin();
}

TEST_TEAR_DOWN(sithRenderShadowEmitters)
{
    sithCamera_g_pCurCamera = sithRenderShadowEmittersTest_pSavedCamera;
}

TEST(sithRenderShadowEmitters, FindModelMatchesListedNamesInAnyCase)
{
    static const struct
    {
        const char* pName;
        float zOffset;
        float scale;
    } aModels[] = {
        { "gen_torch_flame.3do",   0.0f,   1.0f },
        { "teo_bowl_flame.3do",    0.0f,   1.0f },
        { "pru_torch_fire.3do",    0.035f, 1.0f },
        { "pyr_torch.3do",         0.035f, 1.0f },
        { "vol_statue_fire.3do",   0.0f,   1.0f },
        { "pyr_kndlng_fire.3do",   0.0f,   1.0f },
        { "pyr_firebx_wall.3do",   0.0f,   0.6f },
        { "gen_lantern_lit.3do",   0.0f,   1.0f },
        { "gen_sfx_lilflame.3do",  0.0f,   0.5f },
        { "shs_lamp_chain_lit.3do", 0.0f,  1.0f },
        { "shs_lamp_hang_lit.3do", 0.0f,   1.0f },
        { "shs_crnr_lamp.3do",     0.0f,   1.0f },
        { "sol_lamp_hang.3do",     0.0f,   1.0f },
        { "bab_lamp_hang.3do",     0.0f,   1.0f },
        { "sea_lamp_desk.3do",     0.0f,   1.0f },
    };

    for ( size_t i = 0; i < STD_ARRAYLEN(aModels); ++i )
    {
        float zOffset = -1.0f;
        float scale   = -1.0f;
        TEST_ASSERT_TRUE(sithRenderShadowEmitters_FindModel(aModels[i].pName, &zOffset, &scale));
        TEST_ASSERT_EQUAL_FLOAT(aModels[i].zOffset, zOffset);
        TEST_ASSERT_EQUAL_FLOAT(aModels[i].scale, scale);

        char aUpper[64];
        STD_STRCPY(aUpper, aModels[i].pName);
        for ( char* pCur = aUpper; *pCur; ++pCur )
        {
            if ( *pCur >= 'a' && *pCur <= 'z' )
            {
                *pCur = (char)(*pCur - 'a' + 'A');
            }
        }
        TEST_ASSERT_TRUE(sithRenderShadowEmitters_FindModel(aUpper, &zOffset, &scale));
        TEST_ASSERT_EQUAL_FLOAT(aModels[i].zOffset, zOffset);
        TEST_ASSERT_EQUAL_FLOAT(aModels[i].scale, scale);
    }

    TEST_ASSERT_FALSE(sithRenderShadowEmitters_FindModel("rock.3do", NULL, NULL));
    TEST_ASSERT_FALSE(sithRenderShadowEmitters_FindModel("gen_torch_flame.3do.bak", NULL, NULL));
    TEST_ASSERT_FALSE(sithRenderShadowEmitters_FindModel(NULL, NULL, NULL));
}

TEST(sithRenderShadowEmitters, IsOpenFlameMatchesEveryTableRow)
{
    static const struct
    {
        const char* pName;
        bool bOpenFlame;
    } aModels[] = {
        { "gen_torch_flame.3do",   true  },
        { "teo_bowl_flame.3do",    true  },
        { "pru_torch_fire.3do",    true  },
        { "pyr_torch.3do",         true  },
        { "vol_statue_fire.3do",   true  },
        { "pyr_kndlng_fire.3do",   true  },
        { "pyr_firebx_wall.3do",   true  },
        { "gen_lantern_lit.3do",   false },
        { "gen_sfx_lilflame.3do",  true  },
        { "shs_lamp_chain_lit.3do", false },
        { "shs_lamp_hang_lit.3do", false },
        { "shs_crnr_lamp.3do",     false },
        { "sol_lamp_hang.3do",     false },
        { "bab_lamp_hang.3do",     false },
        { "sea_lamp_desk.3do",     false },
    };

    for ( size_t i = 0; i < STD_ARRAYLEN(aModels); ++i )
    {
        TEST_ASSERT_EQUAL(aModels[i].bOpenFlame,
            sithRenderShadowEmitters_IsOpenFlame(aModels[i].pName));

        char aUpper[64];
        STD_STRCPY(aUpper, aModels[i].pName);
        for ( char* pCur = aUpper; *pCur; ++pCur )
        {
            if ( *pCur >= 'a' && *pCur <= 'z' )
            {
                *pCur = (char)(*pCur - 'a' + 'A');
            }
        }
        TEST_ASSERT_EQUAL(aModels[i].bOpenFlame, sithRenderShadowEmitters_IsOpenFlame(aUpper));
    }

    TEST_ASSERT_FALSE(sithRenderShadowEmitters_IsOpenFlame(NULL));
    TEST_ASSERT_FALSE(sithRenderShadowEmitters_IsOpenFlame("rock.3do"));
    TEST_ASSERT_FALSE(sithRenderShadowEmitters_IsOpenFlame("gen_torch_flame.3do.bak"));
}

TEST(sithRenderShadowEmitters, AddThingAddsAFlameAtItsUpOffset)
{
    SithThing thing;
    rdModel3 model;
    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "gen_torch_flame.3do");

    sithRenderShadowEmitters_AddThing(&thing);
    sithRenderShadowEmitters_End();

    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numEmitters);

    const StdShadowEmitter* pEmitter = &sithRenderShadowEmittersTest_aEmitters[0];
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pEmitter->x);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 2.0f, pEmitter->y);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, pEmitter->z);
    TEST_ASSERT_EQUAL_FLOAT(SITHRENDERSHADOWEMITTERS_REACH, pEmitter->reach);
    TEST_ASSERT_EQUAL_FLOAT(SITHRENDERSHADOWEMITTERS_STRENGTH, pEmitter->strength);
}

TEST(sithRenderShadowEmitters, AddThingUsesTheTallTorchOffsetAndStrengthScale)
{
    SithThing thing;
    rdModel3 model;
    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "pyr_torch.3do");
    thing.orient.uvec.y = 1.0f;
    thing.orient.uvec.z = 0.0f;

    sithRenderShadowEmitters_AddThing(&thing);
    sithRenderShadowEmitters_End();

    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numEmitters);
    const StdShadowEmitter* pEmitter = &sithRenderShadowEmittersTest_aEmitters[0];
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, pEmitter->x);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 2.035f, pEmitter->y);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 3.0f, pEmitter->z);
    TEST_ASSERT_EQUAL_FLOAT(SITHRENDERSHADOWEMITTERS_STRENGTH, pEmitter->strength);

    sithRenderShadowEmitters_Begin();
    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "pyr_firebx_wall.3do");
    sithRenderShadowEmitters_AddThing(&thing);
    sithRenderShadowEmitters_End();

    TEST_ASSERT_EQUAL_size_t(2u, sithRenderShadowEmittersTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numEmitters);
    TEST_ASSERT_EQUAL_FLOAT(SITHRENDERSHADOWEMITTERS_STRENGTH * 0.6f,
        sithRenderShadowEmittersTest_aEmitters[0].strength);
}

TEST(sithRenderShadowEmitters, DisabledUnlistedAndDynamicLightThingsAddNothing)
{
    SithThing thing;
    rdModel3 model;

    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "gen_torch_flame.3do");
    thing.flags = SITH_TF_DISABLED;
    sithRenderShadowEmitters_AddThing(&thing);

    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "rock.3do");
    sithRenderShadowEmitters_AddThing(&thing);

    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "gen_torch_flame.3do");
    thing.flags              = SITH_TF_EMITLIGHT;
    thing.light.color.red    = 1.0f;
    thing.light.color.green  = 1.0f;
    thing.light.color.blue   = 1.0f;
    thing.light.color.alpha  = 1.0f;
    sithRenderShadowEmitters_AddThing(&thing);

    sithRenderShadowEmitters_End();

    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(0u, sithRenderShadowEmittersTest_numEmitters);
}

TEST(sithRenderShadowEmitters, AddWorldThingsAddsEveryNonFreeFlame)
{
    static SithWorld world;
    SithThing aThings[3];
    rdModel3 aModels[3];

    memset(&world, 0, sizeof(world));
    memset(aThings, 0, sizeof(aThings));
    memset(aModels, 0, sizeof(aModels));

    sithRenderShadowEmittersTest_SetupThing(&aThings[0], &aModels[0], "gen_torch_flame.3do");
    aThings[0].type = SITH_THING_ITEM;
    sithRenderShadowEmittersTest_SetupThing(&aThings[1], &aModels[1], "pyr_torch.3do");
    aThings[1].type = SITH_THING_ITEM;
    // A free slot is skipped even when it still names a flame model.
    sithRenderShadowEmittersTest_SetupThing(&aThings[2], &aModels[2], "gen_torch_flame.3do");
    aThings[2].type = SITH_THING_FREE;

    world.aThings   = aThings;
    world.numThings = STD_ARRAYLEN(aThings);

    sithRenderShadowEmitters_AddWorldThings(NULL);
    sithRenderShadowEmitters_AddWorldThings(&world);
    sithRenderShadowEmitters_End();

    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numCalls);
    TEST_ASSERT_EQUAL_size_t(2u, sithRenderShadowEmittersTest_numEmitters);
}

TEST(sithRenderShadowEmitters, AFlatLightDoesNotDisqualifyAFlame)
{
    SithThing thing;
    rdModel3 model;
    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "gen_torch_flame.3do");
    thing.flags             = SITH_TF_EMITLIGHT;
    thing.light.color.red   = 1.0f;
    thing.light.color.green = 1.0f;
    thing.light.color.blue  = 1.0f;
    thing.light.color.alpha = 0.0f;

    sithRenderShadowEmitters_AddThing(&thing);
    sithRenderShadowEmitters_End();

    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numEmitters);
}

TEST(sithRenderShadowEmitters, AFlameBeyondMaxDistanceAddsNothing)
{
    SithThing thing;
    rdModel3 model;
    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "gen_torch_flame.3do");
    sithCamera_g_pCurCamera = &sithRenderShadowEmittersTest_camera;
    thing.pos.y = 0.0f;
    thing.pos.z = 0.0f;

    // Beyond the shadow distance plus the flame's reach: never chosen.
    thing.pos.x = SITHRENDERSHADOWEMITTERS_MAXDISTANCE + SITHRENDERSHADOWEMITTERS_REACH + 0.5f;
    sithRenderShadowEmitters_AddThing(&thing);
    sithRenderShadowEmitters_End();
    TEST_ASSERT_EQUAL_size_t(0u, sithRenderShadowEmittersTest_numEmitters);

    // Just inside the same bound: added.
    thing.pos.x = SITHRENDERSHADOWEMITTERS_MAXDISTANCE + SITHRENDERSHADOWEMITTERS_REACH - 0.1f;
    sithRenderShadowEmitters_AddThing(&thing);
    sithRenderShadowEmitters_End();
    TEST_ASSERT_EQUAL_size_t(1u, sithRenderShadowEmittersTest_numEmitters);
}

TEST(sithRenderShadowEmitters, ANearFlameReplacesTheFarthestWhenTheListIsFull)
{
    SithThing thing;
    rdModel3 model;
    sithRenderShadowEmittersTest_SetupThing(&thing, &model, "gen_torch_flame.3do");
    sithCamera_g_pCurCamera = &sithRenderShadowEmittersTest_camera;
    thing.pos.y = 0.0f;
    thing.pos.z = 0.0f;

    // Fill every slot with flames at 1.0 .. 2.26 units, all inside the shadow distance.
    for ( size_t i = 0; i < STD3D_MAXSHADOWEMITTERS; ++i )
    {
        thing.pos.x = 1.0f + (float)i * 0.02f;
        sithRenderShadowEmitters_AddThing(&thing);
    }
    sithRenderShadowEmitters_End();
    TEST_ASSERT_EQUAL_size_t(STD3D_MAXSHADOWEMITTERS, sithRenderShadowEmittersTest_numEmitters);

    const float farthestX = 1.0f + (float)(STD3D_MAXSHADOWEMITTERS - 1u) * 0.02f;
    const float nearX     = 0.1f;

    thing.pos.x = nearX;
    sithRenderShadowEmitters_AddThing(&thing);
    sithRenderShadowEmitters_End();

    TEST_ASSERT_EQUAL_size_t(STD3D_MAXSHADOWEMITTERS, sithRenderShadowEmittersTest_numEmitters);

    bool bFoundNear = false;
    bool bFoundFar  = false;
    for ( size_t i = 0; i < sithRenderShadowEmittersTest_numEmitters; ++i )
    {
        const float x = sithRenderShadowEmittersTest_aEmitters[i].x;
        if ( fabsf(x - nearX) < 1e-5f )
        {
            bFoundNear = true;
        }
        if ( fabsf(x - farthestX) < 1e-5f )
        {
            bFoundFar = true;
        }
    }

    TEST_ASSERT_TRUE(bFoundNear);
    TEST_ASSERT_FALSE(bFoundFar);
}

TEST_GROUP_RUNNER(sithRenderShadowEmitters)
{
    RUN_TEST_CASE(sithRenderShadowEmitters, FindModelMatchesListedNamesInAnyCase);
    RUN_TEST_CASE(sithRenderShadowEmitters, IsOpenFlameMatchesEveryTableRow);
    RUN_TEST_CASE(sithRenderShadowEmitters, AddThingAddsAFlameAtItsUpOffset);
    RUN_TEST_CASE(sithRenderShadowEmitters, AddThingUsesTheTallTorchOffsetAndStrengthScale);
    RUN_TEST_CASE(sithRenderShadowEmitters, DisabledUnlistedAndDynamicLightThingsAddNothing);
    RUN_TEST_CASE(sithRenderShadowEmitters, AddWorldThingsAddsEveryNonFreeFlame);
    RUN_TEST_CASE(sithRenderShadowEmitters, AFlatLightDoesNotDisqualifyAFlame);
    RUN_TEST_CASE(sithRenderShadowEmitters, AFlameBeyondMaxDistanceAddsNothing);
    RUN_TEST_CASE(sithRenderShadowEmitters, ANearFlameReplacesTheFarthestWhenTheListIsFull);
}
