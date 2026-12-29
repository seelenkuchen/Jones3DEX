// Added: the raft wake's sprite (#49). The suite compiles the real sithFX.c and sithSprite.c against
// two sprite files in memory: a stand-in for the game's default.spr and the wake_ripple.spr this
// project ships, read from the source tree. The thing, template, collision and animation calls are
// seams, so no game data is needed.
#include <unity_fixture.h>

#include <sith/Gameplay/sithFX.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithSprite.h>
#include <sith/World/sithWorld.h>

#include <rdroid/Engine/rdMaterial.h>
#include <rdroid/Main/rdroid.h>

#include <std/General/std.h>
#include <std/General/stdUtil.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SITHRAFTWAKETEST_FILE     ((tFileHandle)1)
#define SITHRAFTWAKETEST_MOVESIZE 0.5f

static tHostServices sithRaftWakeTest_hostServices;
static SithWorld sithRaftWakeTest_world;
static SithSector sithRaftWakeTest_sector;
static SithSurface sithRaftWakeTest_water;
static SithThing sithRaftWakeTest_template;
static SithThing sithRaftWakeTest_raft;
static SithThing sithRaftWakeTest_ripple;
static rdSprite3 sithRaftWakeTest_templateSprite;
static rdMaterial sithRaftWakeTest_material;
static rdVector3 sithRaftWakeTest_startSize;

static bool sithRaftWakeTest_bHasSprite;   // wake_ripple.spr can be opened
static bool sithRaftWakeTest_bHasMaterial; // its material can be loaded
static char sithRaftWakeTest_aWakeSprite[1024];
static const char* sithRaftWakeTest_pRead; // rest of the open file

TEST_GROUP(sithRaftWake);

static void J3DAPI sithRaftWakeTest_Assert(const char* pText, const char* pFile, int line)
{
    (void)pFile;
    (void)line;
    TEST_FAIL_MESSAGE(pText);
}

static int J3DAPI sithRaftWakeTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void* J3DAPI sithRaftWakeTest_Malloc(size_t size)
{
    return malloc(size);
}

static void J3DAPI sithRaftWakeTest_Free(void* pData)
{
    free(pData);
}

static tFileHandle J3DAPI sithRaftWakeTest_FileOpen(const char* pFilename, const char* pMode)
{
    (void)pMode;
    if ( streq(pFilename, "misc\\spr\\default.spr") )
    {
        sithRaftWakeTest_pRead = "dflt.mat 0 0.1 0.1 4 3 0 0 0 0 0 0 0 0\n";
        return SITHRAFTWAKETEST_FILE;
    }

    if ( sithRaftWakeTest_bHasSprite && streq(pFilename, "misc\\spr\\wake_ripple.spr") )
    {
        sithRaftWakeTest_pRead = sithRaftWakeTest_aWakeSprite;
        return SITHRAFTWAKETEST_FILE;
    }

    return 0;
}

static int J3DAPI sithRaftWakeTest_FileClose(tFileHandle fh)
{
    TEST_ASSERT_TRUE(fh == SITHRAFTWAKETEST_FILE);
    return 0;
}

static char* J3DAPI sithRaftWakeTest_FileGets(tFileHandle fh, char* pStr, size_t size)
{
    TEST_ASSERT_TRUE(fh == SITHRAFTWAKETEST_FILE);
    if ( !*sithRaftWakeTest_pRead )
    {
        return NULL;
    }

    size_t len = 0;
    while ( len + 1 < size && *sithRaftWakeTest_pRead )
    {
        pStr[len++] = *sithRaftWakeTest_pRead++;
        if ( pStr[len - 1] == '\n' )
        {
            break;
        }
    }

    pStr[len] = '\0';
    return pStr;
}

static rdMaterial* J3DAPI sithRaftWakeTest_LoadMaterial(const char* pFilename)
{
    if ( streq(pFilename, "gen_4sfx_wake_ripple.mat") && !sithRaftWakeTest_bHasMaterial )
    {
        return NULL;
    }

    return &sithRaftWakeTest_material;
}

SithThing* J3DAPI sithRaftWakeTest_GetTemplate(const char* pName)
{
    TEST_ASSERT_EQUAL_STRING("+ripples", pName);
    return &sithRaftWakeTest_template;
}

SithThing* J3DAPI sithRaftWakeTest_CreateThingAtPos(const SithThing* pTemplate, const rdVector3* pPos, const rdMatrix34* pOrient, SithSector* pSector, SithThing* pParent)
{
    (void)pPos;
    (void)pOrient;
    (void)pSector;
    (void)pParent;
    sithRaftWakeTest_ripple = *pTemplate;
    return &sithRaftWakeTest_ripple;
}

SithSector* J3DAPI sithRaftWakeTest_FindSectorInRadius(SithSector* pStartSector, const rdVector3* pStartPos, rdVector3* pEndPos, float radius)
{
    (void)pStartSector;
    (void)pStartPos;
    (void)pEndPos;
    (void)radius;
    return NULL;
}

SithAnimationSlot* J3DAPI sithRaftWakeTest_StartAnimateSpriteSize(SithThing* pSprite, const rdVector3* pStart, const rdVector3* pEnd, float timeDelta)
{
    (void)pEnd;
    (void)timeDelta;
    TEST_ASSERT_EQUAL_PTR(&sithRaftWakeTest_ripple, pSprite);
    sithRaftWakeTest_startSize = *pStart;
    return NULL;
}

int J3DAPI sithRaftWakeTest_ConfigGetInt(const char* pKey, int defaultValue)
{
    (void)pKey;
    return defaultValue;
}

bool sithRaftWakeTest_ConfigContains(const char* pKey)
{
    (void)pKey;
    return true;
}

bool J3DAPI sithRaftWakeTest_ConfigSetInt(const char* pKey, int value)
{
    (void)pKey;
    (void)value;
    return true;
}

static void sithRaftWakeTest_ReadShippedSprite(void)
{
    FILE* pFile = NULL;
    TEST_ASSERT_EQUAL_INT(0, fopen_s(&pFile, SITHRAFTWAKE_TEST_RESOURCE_DIR "/misc/spr/wake_ripple.spr", "rb"));
    TEST_ASSERT_NOT_NULL(pFile);
    size_t size = fread(sithRaftWakeTest_aWakeSprite, 1, sizeof(sithRaftWakeTest_aWakeSprite) - 1, pFile);
    TEST_ASSERT_EQUAL_INT(0, fclose(pFile));

    // The game reads the file in text mode, without '\r'.
    size_t len = 0;
    for ( size_t i = 0; i < size; ++i )
    {
        if ( sithRaftWakeTest_aWakeSprite[i] != '\r' )
        {
            sithRaftWakeTest_aWakeSprite[len++] = sithRaftWakeTest_aWakeSprite[i];
        }
    }

    sithRaftWakeTest_aWakeSprite[len] = '\0';
}

static void sithRaftWakeTest_OpenStaticWorld(void)
{
    memset(&sithRaftWakeTest_world, 0, sizeof(sithRaftWakeTest_world));
    TEST_ASSERT_EQUAL_INT(0, sithSprite_AllocWorldSprites(&sithRaftWakeTest_world, 4));
    sithWorld_g_pStaticWorld = &sithRaftWakeTest_world;
}

TEST_SETUP(sithRaftWake)
{
    memset(&sithRaftWakeTest_hostServices, 0, sizeof(sithRaftWakeTest_hostServices));
    sithRaftWakeTest_hostServices.pAssert       = sithRaftWakeTest_Assert;
    sithRaftWakeTest_hostServices.pStatusPrint  = sithRaftWakeTest_Print;
    sithRaftWakeTest_hostServices.pMessagePrint = sithRaftWakeTest_Print;
    sithRaftWakeTest_hostServices.pWarningPrint = sithRaftWakeTest_Print;
    sithRaftWakeTest_hostServices.pErrorPrint   = sithRaftWakeTest_Print;
    sithRaftWakeTest_hostServices.pDebugPrint   = sithRaftWakeTest_Print;
    sithRaftWakeTest_hostServices.pMalloc       = sithRaftWakeTest_Malloc;
    sithRaftWakeTest_hostServices.pFree         = sithRaftWakeTest_Free;
    sithRaftWakeTest_hostServices.pFileOpen     = sithRaftWakeTest_FileOpen;
    sithRaftWakeTest_hostServices.pFileClose    = sithRaftWakeTest_FileClose;
    sithRaftWakeTest_hostServices.pFileGets     = sithRaftWakeTest_FileGets;
    sith_g_pHS   = &sithRaftWakeTest_hostServices;
    std_g_pHS    = &sithRaftWakeTest_hostServices;
    rdroid_g_pHS = &sithRaftWakeTest_hostServices;

    sithRaftWakeTest_ReadShippedSprite();
    sithRaftWakeTest_bHasSprite   = true;
    sithRaftWakeTest_bHasMaterial = true;
    rdMaterial_RegisterLoader(sithRaftWakeTest_LoadMaterial);

    memset(&sithRaftWakeTest_template, 0, sizeof(sithRaftWakeTest_template));
    memset(&sithRaftWakeTest_ripple, 0, sizeof(sithRaftWakeTest_ripple));
    memset(&sithRaftWakeTest_templateSprite, 0, sizeof(sithRaftWakeTest_templateSprite));
    sithRaftWakeTest_template.renderData.type          = RD_THING_SPRITE3;
    sithRaftWakeTest_template.renderData.data.pSprite3 = &sithRaftWakeTest_templateSprite;

    // A raft on water that moves along its own forward axis.
    memset(&sithRaftWakeTest_raft, 0, sizeof(sithRaftWakeTest_raft));
    memset(&sithRaftWakeTest_water, 0, sizeof(sithRaftWakeTest_water));
    sithRaftWakeTest_water.flags         = SITH_SURFACE_WATER;
    sithRaftWakeTest_water.face.normal.z = 1.0f;
    sithRaftWakeTest_raft.orient.rvec.x  = 1.0f;
    sithRaftWakeTest_raft.orient.lvec.y  = 1.0f;
    sithRaftWakeTest_raft.orient.uvec.z  = 1.0f;
    sithRaftWakeTest_raft.pInSector      = &sithRaftWakeTest_sector;
    sithRaftWakeTest_raft.collide.movesize            = SITHRAFTWAKETEST_MOVESIZE;
    sithRaftWakeTest_raft.moveInfo.physics.velocity.y = 1.0f;
    sithRaftWakeTest_raft.attach.flags                = SITH_ATTACH_SURFACE;
    sithRaftWakeTest_raft.attach.pFace                = &sithRaftWakeTest_water.face;
    sithRaftWakeTest_raft.attach.attachedToStructure.pSurfaceAttached = &sithRaftWakeTest_water;

    sithFX_ResetGlobals();
    TEST_ASSERT_EQUAL_INT(0, sithSprite_Startup());
    sithRaftWakeTest_OpenStaticWorld();
}

TEST_TEAR_DOWN(sithRaftWake)
{
    sithSprite_FreeWorldSprites(&sithRaftWakeTest_world);
    sithSprite_Shutdown();
    sithWorld_g_pStaticWorld = NULL;
    rdMaterial_RegisterLoader(NULL);
    sith_g_pHS   = NULL;
    std_g_pHS    = NULL;
    rdroid_g_pHS = NULL;
}

TEST(sithRaftWake, UsesTheShippedWakeSprite)
{
    sithFX_CreateRaftWakeFX(&sithRaftWakeTest_raft);

    TEST_ASSERT_EQUAL_STRING("wake_ripple.spr", sithRaftWakeTest_ripple.renderData.data.pSprite3->aName);
    TEST_ASSERT_EQUAL_FLOAT(SITHRAFTWAKETEST_MOVESIZE * 2.0f, sithRaftWakeTest_startSize.x);
}

TEST(sithRaftWake, MissingSpriteFileKeepsTheRippleSprite)
{
    sithRaftWakeTest_bHasSprite = false;

    // Twice: the first call looks for the file, the second uses the remembered result.
    for ( int i = 0; i < 2; ++i )
    {
        sithFX_CreateRaftWakeFX(&sithRaftWakeTest_raft);
        TEST_ASSERT_EQUAL_PTR(&sithRaftWakeTest_templateSprite, sithRaftWakeTest_ripple.renderData.data.pSprite3);
        TEST_ASSERT_EQUAL_FLOAT(SITHRAFTWAKETEST_MOVESIZE, sithRaftWakeTest_startSize.x);
        TEST_ASSERT_EQUAL_FLOAT(SITHRAFTWAKETEST_MOVESIZE, sithRaftWakeTest_startSize.y);
    }

    // Other callers of sithSprite_Load still get the default sprite.
    rdSprite3* pSprite = sithSprite_Load(&sithRaftWakeTest_world, "wake_ripple.spr");
    TEST_ASSERT_NOT_NULL(pSprite);
    TEST_ASSERT_EQUAL_STRING("default.spr", pSprite->aName);
}

TEST(sithRaftWake, MissingMaterialKeepsTheRippleSprite)
{
    sithRaftWakeTest_bHasMaterial = false;
    sithFX_CreateRaftWakeFX(&sithRaftWakeTest_raft);
    TEST_ASSERT_EQUAL_PTR(&sithRaftWakeTest_templateSprite, sithRaftWakeTest_ripple.renderData.data.pSprite3);
}

// A second game run in the same process frees the static world and loads a new one.
TEST(sithRaftWake, SecondRunLoadsTheSpriteAgain)
{
    sithFX_CreateRaftWakeFX(&sithRaftWakeTest_raft);
    TEST_ASSERT_EQUAL_size_t(1, sithRaftWakeTest_world.numSprites);

    sithSprite_FreeWorldSprites(&sithRaftWakeTest_world);
    sithFX_ResetGlobals();
    sithRaftWakeTest_OpenStaticWorld();

    sithFX_CreateRaftWakeFX(&sithRaftWakeTest_raft);
    TEST_ASSERT_EQUAL_size_t(1, sithRaftWakeTest_world.numSprites);
    TEST_ASSERT_EQUAL_PTR(&sithRaftWakeTest_world.aSprites[0], sithRaftWakeTest_ripple.renderData.data.pSprite3);
}

TEST_GROUP_RUNNER(sithRaftWake)
{
    RUN_TEST_CASE(sithRaftWake, UsesTheShippedWakeSprite);
    RUN_TEST_CASE(sithRaftWake, MissingSpriteFileKeepsTheRippleSprite);
    RUN_TEST_CASE(sithRaftWake, MissingMaterialKeepsTheRippleSprite);
    RUN_TEST_CASE(sithRaftWake, SecondRunLoadsTheSpriteAgain);
}
