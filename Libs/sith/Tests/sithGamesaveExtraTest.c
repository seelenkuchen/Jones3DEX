// Added: the NDS save game's extra trailer (ADR-0050): no bytes with free slots, exact bytes
// with assigned slots, round trip, old or foreign tails, unknown tags, bad ids, damaged
// counts/lengths and every cut position, and a failed write.
#include <unity_fixture.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sith/Dss/sithGamesaveExtra.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithWeaponSlots.h>
#include <sith/Main/sithMain.h>

#include <std/General/std.h>

#define SITHGAMESAVEEXTRA_TEST_FILE "sithGamesaveExtraTest.nds"

TEST_GROUP(sithGamesaveExtra);

static tHostServices sithGamesaveExtraTest_hostServices;
static int sithGamesaveExtraTest_numLogs;
static int sithGamesaveExtraTest_failWrite;

static int J3DAPI sithGamesaveExtraTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    ++sithGamesaveExtraTest_numLogs;
    return 0;
}

static void* J3DAPI sithGamesaveExtraTest_Malloc(size_t size)
{
    return malloc(size ? size : 1u);
}

static void J3DAPI sithGamesaveExtraTest_Free(void* pData)
{
    free(pData);
}

static void* J3DAPI sithGamesaveExtraTest_Realloc(void* pData, size_t size)
{
    return realloc(pData, size);
}

static size_t J3DAPI sithGamesaveExtraTest_FileWrite(tFileHandle fh, const void* pData,
    size_t size)
{
    if ( sithGamesaveExtraTest_failWrite )
    {
        return 0;
    }
    return stdFileWrite(fh, pData, size);
}

static void sithGamesaveExtraTest_WriteBytes(const uint8_t* pData, size_t size)
{
    FILE* pFile = fopen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_NOT_NULL(pFile);
    if ( size > 0u )
    {
        TEST_ASSERT_EQUAL_size_t(size, fwrite(pData, 1u, size, pFile));
    }
    TEST_ASSERT_EQUAL_INT(0, fclose(pFile));
}

static size_t sithGamesaveExtraTest_ReadFile(uint8_t* pOut, size_t maxSize)
{
    FILE* pFile = fopen(SITHGAMESAVEEXTRA_TEST_FILE, "rb");
    TEST_ASSERT_NOT_NULL(pFile);
    const size_t size = fread(pOut, 1u, maxSize, pFile);
    TEST_ASSERT_EQUAL_INT(0, fclose(pFile));
    return size;
}

static size_t sithGamesaveExtraTest_BuildTrailer(uint8_t* pOut, SithWeaponId left,
    SithWeaponId right)
{
    const uint8_t aBytes[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        1u, 0u,
        'W', 'S', 'L', 'T',
        2u, 0u, 0u, 0u,
        (uint8_t)left,
        (uint8_t)right,
    };
    memcpy(pOut, aBytes, sizeof(aBytes));
    return sizeof(aBytes);
}

static size_t sithGamesaveExtraTest_BuildHealTrailer(uint8_t* pOut, int healthItem)
{
    const uint8_t aBytes[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        1u, 0u,
        'H', 'E', 'A', 'L',
        1u, 0u, 0u, 0u,
        (uint8_t)healthItem,
    };
    memcpy(pOut, aBytes, sizeof(aBytes));
    return sizeof(aBytes);
}

static size_t sithGamesaveExtraTest_BuildBothTrailer(uint8_t* pOut, SithWeaponId left,
    SithWeaponId right, int healthItem)
{
    const uint8_t aBytes[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        2u, 0u,
        'W', 'S', 'L', 'T',
        2u, 0u, 0u, 0u,
        (uint8_t)left,
        (uint8_t)right,
        'H', 'E', 'A', 'L',
        1u, 0u, 0u, 0u,
        (uint8_t)healthItem,
    };
    memcpy(pOut, aBytes, sizeof(aBytes));
    return sizeof(aBytes);
}

static void sithGamesaveExtraTest_AssertHealthChoice(int expected)
{
    TEST_ASSERT_EQUAL_INT(expected, sithHealthChoice_Get());
}

static void sithGamesaveExtraTest_RestoreFromFile(const uint8_t* pPrefix, size_t prefixSize,
    const uint8_t* pTrailer, size_t trailerSize)
{
    uint8_t aFile[256];
    TEST_ASSERT_TRUE(prefixSize + trailerSize <= sizeof(aFile));
    if ( prefixSize )
    {
        memcpy(aFile, pPrefix, prefixSize);
    }
    if ( trailerSize )
    {
        memcpy(aFile + prefixSize, pTrailer, trailerSize);
    }
    sithGamesaveExtraTest_WriteBytes(aFile, prefixSize + trailerSize);

    tFileHandle fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "rb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, stdFileSeek(fh, (int)prefixSize, 0));
    sithGamesaveExtra_Restore(fh);
    stdFileClose(fh);
}

static void sithGamesaveExtraTest_AssertFree(void)
{
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
}

TEST_SETUP(sithGamesaveExtra)
{
    memset(&sithGamesaveExtraTest_hostServices, 0, sizeof(sithGamesaveExtraTest_hostServices));
    sithGamesaveExtraTest_hostServices.pStatusPrint  = sithGamesaveExtraTest_Print;
    sithGamesaveExtraTest_hostServices.pMessagePrint = sithGamesaveExtraTest_Print;
    sithGamesaveExtraTest_hostServices.pWarningPrint = sithGamesaveExtraTest_Print;
    sithGamesaveExtraTest_hostServices.pErrorPrint   = sithGamesaveExtraTest_Print;
    sithGamesaveExtraTest_hostServices.pDebugPrint   = sithGamesaveExtraTest_Print;
    sithGamesaveExtraTest_hostServices.pMalloc       = sithGamesaveExtraTest_Malloc;
    sithGamesaveExtraTest_hostServices.pFree         = sithGamesaveExtraTest_Free;
    sithGamesaveExtraTest_hostServices.pRealloc      = sithGamesaveExtraTest_Realloc;
    sithGamesaveExtraTest_hostServices.pFileOpen     = stdFileOpen;
    sithGamesaveExtraTest_hostServices.pFileClose    = stdFileClose;
    sithGamesaveExtraTest_hostServices.pFileRead     = stdFileRead;
    sithGamesaveExtraTest_hostServices.pFileWrite    = sithGamesaveExtraTest_FileWrite;
    sithGamesaveExtraTest_hostServices.pFileEOF      = stdFileEof;
    sithGamesaveExtraTest_hostServices.pFileTell     = stdFileTell;
    sithGamesaveExtraTest_hostServices.pFileSeek     = stdFileSeek;
    sithGamesaveExtraTest_hostServices.pFileSize     = stdFileSize;
    std_g_pHS  = &sithGamesaveExtraTest_hostServices;
    sith_g_pHS = &sithGamesaveExtraTest_hostServices;

    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_failWrite = 0;
    sithWeaponSlots_Reset();
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);
}

TEST_TEAR_DOWN(sithGamesaveExtra)
{
    remove(SITHGAMESAVEEXTRA_TEST_FILE);
    sithGamesaveExtraTest_failWrite = 0;
    sithWeaponSlots_Reset();
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);
    std_g_pHS  = NULL;
    sith_g_pHS = NULL;
}

TEST(sithGamesaveExtra, FreeSlotsWriteNothingAndLeaveTheBytesUnchanged)
{
    static const uint8_t aPrefix[] = { 'O', 'L', 'D', '!' };
    sithGamesaveExtraTest_WriteBytes(aPrefix, sizeof(aPrefix));

    tFileHandle fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "ab");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);

    uint8_t aRead[32];
    const size_t size = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(sizeof(aPrefix), size);
    TEST_ASSERT_EQUAL_MEMORY(aPrefix, aRead, sizeof(aPrefix));
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(sithGamesaveExtra, WritesTheExactTaggedTrailerAndRoundTrips)
{
    static const uint8_t aExpected[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        1u, 0u,
        'W', 'S', 'L', 'T',
        2u, 0u, 0u, 0u,
        3u, 9u,
    };
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);

    tFileHandle fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);

    uint8_t aRead[64];
    const size_t size = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(sizeof(aExpected), size);
    TEST_ASSERT_EQUAL_MEMORY(aExpected, aRead, sizeof(aExpected));

    sithWeaponSlots_Reset();
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aRead, size);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // Only the right slot assigned writes a free left id first.
    sithWeaponSlots_Reset();
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_MAUSER);
    fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);
    const size_t size2 = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(18u, size2);
    TEST_ASSERT_EQUAL_HEX8(0u, aRead[16]);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)SITHWEAPON_MAUSER, aRead[17]);

    sithWeaponSlots_Reset();
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aRead, size2);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
}

TEST(sithGamesaveExtra, HealChoiceWritesExactTrailerBytesAndRoundTrips)
{
    static const uint8_t aExpectedHeal[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        1u, 0u,
        'H', 'E', 'A', 'L',
        1u, 0u, 0u, 0u,
        48u,
    };
    sithHealthChoice_Restore(48);

    tFileHandle fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);

    uint8_t aRead[64];
    size_t size = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(sizeof(aExpectedHeal), size);
    TEST_ASSERT_EQUAL_MEMORY(aExpectedHeal, aRead, sizeof(aExpectedHeal));

    sithHealthChoice_Reset();
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aRead, size);
    sithGamesaveExtraTest_AssertFree();
    sithGamesaveExtraTest_AssertHealthChoice(48);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // The poison kit 46 round-trips with its exact byte.
    static const uint8_t aExpectedKit[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        1u, 0u,
        'H', 'E', 'A', 'L',
        1u, 0u, 0u, 0u,
        46u,
    };
    sithHealthChoice_Restore(SITHHEALTHCHOICE_POISONKIT);
    fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);
    size = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(sizeof(aExpectedKit), size);
    TEST_ASSERT_EQUAL_MEMORY(aExpectedKit, aRead, sizeof(aExpectedKit));
    sithHealthChoice_Reset();
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aRead, size);
    sithGamesaveExtraTest_AssertHealthChoice(SITHHEALTHCHOICE_POISONKIT);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // Both slots and a heal choice: WSLT first, then HEAL.
    static const uint8_t aExpectedBoth[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        2u, 0u,
        'W', 'S', 'L', 'T',
        2u, 0u, 0u, 0u,
        (uint8_t)SITHWEAPON_PISTOL, (uint8_t)SITHWEAPON_SHOTGUN,
        'H', 'E', 'A', 'L',
        1u, 0u, 0u, 0u,
        38u,
    };
    sithWeaponSlots_Reset();
    sithHealthChoice_Reset();
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    sithHealthChoice_Restore(38);

    fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);

    size = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(sizeof(aExpectedBoth), size);
    TEST_ASSERT_EQUAL_MEMORY(aExpectedBoth, aRead, sizeof(aExpectedBoth));

    sithWeaponSlots_Reset();
    sithHealthChoice_Reset();
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aRead, size);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    sithGamesaveExtraTest_AssertHealthChoice(38);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // Automatic with active set and both slots free writes nothing, like today.
    static const uint8_t aPrefix[] = { 'O', 'L', 'D', '!' };
    sithWeaponSlots_Reset();
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(true);
    sithGamesaveExtraTest_WriteBytes(aPrefix, sizeof(aPrefix));
    fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "ab");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);
    size = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(sizeof(aPrefix), size);
    TEST_ASSERT_EQUAL_MEMORY(aPrefix, aRead, sizeof(aPrefix));
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // A trailer without HEAL restores automatic and frees the slots.
    uint8_t aSlotsTrailer[32];
    const size_t slotsSize = sithGamesaveExtraTest_BuildTrailer(aSlotsTrailer,
        SITHWEAPON_PISTOL, SITHWEAPON_SHOTGUN);
    sithHealthChoice_Restore(48);
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aSlotsTrailer, slotsSize);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    sithGamesaveExtraTest_AssertHealthChoice(0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
}

TEST(sithGamesaveExtra, HealIdsAndBlocksRestoreRules)
{
    // HEAL without WSLT gives free slots.
    uint8_t aTrailer[40];
    size_t size = sithGamesaveExtraTest_BuildHealTrailer(aTrailer, 48);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
    sithGamesaveExtraTest_AssertFree();
    sithGamesaveExtraTest_AssertHealthChoice(48);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // Every valid id restores; unknown ids (including 0) become automatic without a warning.
    static const int aValidIds[] = { 39, 49, 38, 48, 46 };
    for ( size_t i = 0u; i < sizeof(aValidIds) / sizeof(aValidIds[0]); ++i )
    {
        size = sithGamesaveExtraTest_BuildHealTrailer(aTrailer, aValidIds[i]);
        sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
        sithGamesaveExtraTest_AssertHealthChoice(aValidIds[i]);
        TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
    }

    static const int aInvalidIds[] = { 0, 1, 37, 40, 45, 47, 50, 200, 255 };
    for ( size_t i = 0u; i < sizeof(aInvalidIds) / sizeof(aInvalidIds[0]); ++i )
    {
        sithHealthChoice_Restore(39);
        size = sithGamesaveExtraTest_BuildHealTrailer(aTrailer, aInvalidIds[i]);
        sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
        sithGamesaveExtraTest_AssertHealthChoice(0);
        TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
    }

    // Two HEAL blocks: the last wins and the trailer is still valid.
    static const uint8_t aTwoHeals[] =
    {
        'J', '3', 'E', 'X', 1u, 0u, 2u, 0u,
        'H', 'E', 'A', 'L', 1u, 0u, 0u, 0u, 38u,
        'H', 'E', 'A', 'L', 1u, 0u, 0u, 0u, 48u,
    };
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTwoHeals, sizeof(aTwoHeals));
    sithGamesaveExtraTest_AssertHealthChoice(48);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // Two HEAL blocks plus WSLT: slots restored too.
    static const uint8_t aTwoHealsAndSlots[] =
    {
        'J', '3', 'E', 'X', 1u, 0u, 3u, 0u,
        'W', 'S', 'L', 'T', 2u, 0u, 0u, 0u,
        (uint8_t)SITHWEAPON_PISTOL, (uint8_t)SITHWEAPON_MAUSER,
        'H', 'E', 'A', 'L', 1u, 0u, 0u, 0u, 39u,
        'H', 'E', 'A', 'L', 1u, 0u, 0u, 0u, 38u,
    };
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTwoHealsAndSlots,
        sizeof(aTwoHealsAndSlots));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    sithGamesaveExtraTest_AssertHealthChoice(38);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
}

TEST(sithGamesaveExtra, HealBadLengthIsDamagedAndResetsEverything)
{
    uint8_t aTrailer[40];
    size_t size;

    // HEAL with length 0.
    size = sithGamesaveExtraTest_BuildHealTrailer(aTrailer, 48);
    aTrailer[12] = 0u;
    --size;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithHealthChoice_Restore(48);
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
    sithGamesaveExtraTest_AssertFree();
    sithGamesaveExtraTest_AssertHealthChoice(0);
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);

    // HEAL with length 2 and two data bytes present: rejected for the length itself.
    static const uint8_t aLength2[] =
    {
        'J', '3', 'E', 'X', 1u, 0u, 1u, 0u,
        'H', 'E', 'A', 'L', 2u, 0u, 0u, 0u, 38u, 0u,
    };
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithHealthChoice_Restore(39);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aLength2, sizeof(aLength2));
    sithGamesaveExtraTest_AssertFree();
    sithGamesaveExtraTest_AssertHealthChoice(0);
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);

    // HEAL with length 2 and only one byte present.
    size = sithGamesaveExtraTest_BuildHealTrailer(aTrailer, 48);
    aTrailer[12] = 2u;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithHealthChoice_Restore(39);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
    sithGamesaveExtraTest_AssertFree();
    sithGamesaveExtraTest_AssertHealthChoice(0);
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);

    // HEAL with a huge length.
    static const uint8_t aHugeLength[] =
    {
        'J', '3', 'E', 'X', 1u, 0u, 1u, 0u,
        'H', 'E', 'A', 'L', 0xFFu, 0xFFu, 0xFFu, 0xFFu, 38u,
    };
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithHealthChoice_Restore(39);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aHugeLength, sizeof(aHugeLength));
    sithGamesaveExtraTest_AssertFree();
    sithGamesaveExtraTest_AssertHealthChoice(0);
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);
}

TEST(sithGamesaveExtra, EveryCutByteOfHealTrailersIsDamagedExceptAnAbsentOne)
{
    uint8_t aHealTrailer[32];
    const size_t healSize = sithGamesaveExtraTest_BuildHealTrailer(aHealTrailer, 38);
    for ( size_t cut = 0u; cut < healSize; ++cut )
    {
        sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
        sithHealthChoice_Restore(48);
        sithGamesaveExtraTest_numLogs = 0;
        sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aHealTrailer, cut);
        sithGamesaveExtraTest_AssertFree();
        sithGamesaveExtraTest_AssertHealthChoice(0);
        char aMessage[64];
        snprintf(aMessage, sizeof(aMessage), "heal cut at %u", (unsigned)cut);
        TEST_ASSERT_EQUAL_INT_MESSAGE(cut == 0u ? 0 : 1,
            sithGamesaveExtraTest_numLogs, aMessage);
    }

    uint8_t aBothTrailer[40];
    const size_t bothSize = sithGamesaveExtraTest_BuildBothTrailer(aBothTrailer,
        SITHWEAPON_PISTOL, SITHWEAPON_SHOTGUN, 48);
    for ( size_t cut = 0u; cut < bothSize; ++cut )
    {
        sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
        sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_MACHETE);
        sithHealthChoice_Restore(38);
        sithGamesaveExtraTest_numLogs = 0;
        sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aBothTrailer, cut);
        sithGamesaveExtraTest_AssertFree();
        sithGamesaveExtraTest_AssertHealthChoice(0);
        char aMessage[64];
        snprintf(aMessage, sizeof(aMessage), "both cut at %u", (unsigned)cut);
        TEST_ASSERT_EQUAL_INT_MESSAGE(cut == 0u ? 0 : 1,
            sithGamesaveExtraTest_numLogs, aMessage);
    }
}

TEST(sithGamesaveExtra, FailedWriteFailsTrailerWithHealChoice)
{
    sithHealthChoice_Restore(48);
    sithGamesaveExtraTest_failWrite = 1;
    tFileHandle fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);

    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);
}

TEST(sithGamesaveExtra, OldSaveAndAnotherMagicGiveFreeSlotsWithoutLog)
{
    static const uint8_t aPrefix[] = { 'O', 'L', 'D', 'B', 'L', 'O', 'C', 'K' };

    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    sithGamesaveExtraTest_RestoreFromFile(aPrefix, sizeof(aPrefix), NULL, 0u);
    sithGamesaveExtraTest_AssertFree();
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    static const uint8_t aOtherMagic[] = { 'X', 'X', 'X', 'X', 1u, 2u, 3u };
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithGamesaveExtraTest_RestoreFromFile(aPrefix, sizeof(aPrefix),
        aOtherMagic, sizeof(aOtherMagic));
    sithGamesaveExtraTest_AssertFree();
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
}

TEST(sithGamesaveExtra, UnknownTagsAreSkippedByLength)
{
    const uint8_t aTrailer[] =
    {
        'J', '3', 'E', 'X', 1u, 0u, 2u, 0u,
        'A', 'B', 'C', 'D', 3u, 0u, 0u, 0u, 1u, 2u, 3u,
        'W', 'S', 'L', 'T', 2u, 0u, 0u, 0u, (uint8_t)SITHWEAPON_PISTOL,
        (uint8_t)SITHWEAPON_SHOTGUN,
    };
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, sizeof(aTrailer));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
}

TEST(sithGamesaveExtra, InvalidIdsBecomeFreeAndDuplicateFreesRight)
{
    uint8_t aTrailer[32];
    size_t size = sithGamesaveExtraTest_BuildTrailer(aTrailer, SITHWEAPON_NO_WEAPON,
        SITHWEAPON_MAUSER);
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_MAUSER,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));

    size = sithGamesaveExtraTest_BuildTrailer(aTrailer, SITHWEAPON_ZIPPO, (SithWeaponId)200);
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
    sithGamesaveExtraTest_AssertFree();

    size = sithGamesaveExtraTest_BuildTrailer(aTrailer, SITHWEAPON_PISTOL, SITHWEAPON_PISTOL);
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
}

TEST(sithGamesaveExtra, EveryCutByteOfTheTrailerIsDamagedExceptAnAbsentOne)
{
    uint8_t aTrailer[32];
    const size_t fullSize = sithGamesaveExtraTest_BuildTrailer(aTrailer,
        SITHWEAPON_PISTOL, SITHWEAPON_SHOTGUN);

    for ( size_t cut = 0u; cut < fullSize; ++cut )
    {
        sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
        sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_MACHETE);
        sithGamesaveExtraTest_numLogs = 0;
        sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, cut);
        sithGamesaveExtraTest_AssertFree();
        char aMessage[64];
        snprintf(aMessage, sizeof(aMessage), "cut at %u", (unsigned)cut);
        TEST_ASSERT_EQUAL_INT_MESSAGE(cut == 0u ? 0 : 1,
            sithGamesaveExtraTest_numLogs, aMessage);
    }
}

TEST(sithGamesaveExtra, HugeCountsLengthsAndWrongVersionAreDamaged)
{
    uint8_t aTrailer[32];
    size_t size;

    // Version 2.
    size = sithGamesaveExtraTest_BuildTrailer(aTrailer, SITHWEAPON_PISTOL, SITHWEAPON_SHOTGUN);
    aTrailer[4] = 2u;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size);
    sithGamesaveExtraTest_AssertFree();
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);

    // Huge block count.
    static const uint8_t aManyBlocks[] =
    {
        'J', '3', 'E', 'X', 1u, 0u, 0xFFu, 0xFFu,
        'W', 'S', 'L', 'T', 2u, 0u, 0u, 0u, 3u, 9u,
    };
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aManyBlocks, sizeof(aManyBlocks));
    sithGamesaveExtraTest_AssertFree();
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);

    // Huge unknown block length.
    static const uint8_t aHugeLength[] =
    {
        'J', '3', 'E', 'X', 1u, 0u, 1u, 0u,
        'A', 'B', 'C', 'D', 0xFFu, 0xFFu, 0xFFu, 0xFFu, 1u,
    };
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aHugeLength, sizeof(aHugeLength));
    sithGamesaveExtraTest_AssertFree();
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);

    // WSLT with a wrong length.
    size = sithGamesaveExtraTest_BuildTrailer(aTrailer, SITHWEAPON_PISTOL, SITHWEAPON_SHOTGUN);
    aTrailer[12] = 1u;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aTrailer, size - 1u);
    sithGamesaveExtraTest_AssertFree();
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);

    // Extra bytes after the declared blocks.
    uint8_t aExtra[40];
    size = sithGamesaveExtraTest_BuildTrailer(aExtra, SITHWEAPON_PISTOL, SITHWEAPON_SHOTGUN);
    aExtra[size] = 0xEEu;
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_MAUSER);
    sithGamesaveExtraTest_numLogs = 0;
    sithGamesaveExtraTest_RestoreFromFile(NULL, 0u, aExtra, size + 1u);
    sithGamesaveExtraTest_AssertFree();
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtraTest_numLogs);
}

TEST(sithGamesaveExtra, FailedWriteFailsTheTrailer)
{
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithGamesaveExtraTest_failWrite = 1;
    tFileHandle fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(1, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);
}

#else

TEST(sithGamesaveExtra, NonQolBuildWritesNothingAndRestoresNothing)
{
    static const uint8_t aTrailer[] =
    {
        'J', '3', 'E', 'X',
        1u, 0u,
        2u, 0u,
        'W', 'S', 'L', 'T',
        2u, 0u, 0u, 0u,
        (uint8_t)SITHWEAPON_PISTOL,
        (uint8_t)SITHWEAPON_SHOTGUN,
        'H', 'E', 'A', 'L',
        1u, 0u, 0u, 0u,
        38u,
    };
    const uint8_t aPrefix[] = { 'O', 'L', 'D', '!' };

    // Save writes no byte with assigned slots and a chosen heal item and still returns success.
    sithWeaponSlots_Assign(SITHWEAPONSLOT_LEFT, SITHWEAPON_PISTOL);
    sithWeaponSlots_Assign(SITHWEAPONSLOT_RIGHT, SITHWEAPON_SHOTGUN);
    sithHealthChoice_Restore(48);
    tFileHandle fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "wb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtra_Save(fh));
    stdFileClose(fh);

    uint8_t aRead[64];
    const size_t size = sithGamesaveExtraTest_ReadFile(aRead, sizeof(aRead));
    TEST_ASSERT_EQUAL_size_t(0u, size);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);

    // Restore leaves the file position, the assigned slots and the heal choice alone and logs
    // nothing.
    uint8_t aFile[128];
    TEST_ASSERT_TRUE(sizeof(aPrefix) + sizeof(aTrailer) <= sizeof(aFile));
    memcpy(aFile, aPrefix, sizeof(aPrefix));
    memcpy(aFile + sizeof(aPrefix), aTrailer, sizeof(aTrailer));
    sithGamesaveExtraTest_WriteBytes(aFile, sizeof(aPrefix) + sizeof(aTrailer));

    fh = stdFileOpen(SITHGAMESAVEEXTRA_TEST_FILE, "rb");
    TEST_ASSERT_TRUE(fh != 0);
    TEST_ASSERT_EQUAL_INT(0, stdFileSeek(fh, (int)sizeof(aPrefix), 0));
    const int posBefore = stdFileTell(fh);
    sithGamesaveExtra_Restore(fh);
    TEST_ASSERT_EQUAL_INT(posBefore, stdFileTell(fh));
    stdFileClose(fh);

    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_LEFT));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_SHOTGUN,
        (int)sithWeaponSlots_Get(SITHWEAPONSLOT_RIGHT));
    sithGamesaveExtraTest_AssertHealthChoice(48);
    TEST_ASSERT_EQUAL_INT(0, sithGamesaveExtraTest_numLogs);
}

#endif

TEST_GROUP_RUNNER(sithGamesaveExtra)
{
    RUN_TEST_CASE(sithGamesaveExtra, FreeSlotsWriteNothingAndLeaveTheBytesUnchanged);
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(sithGamesaveExtra, WritesTheExactTaggedTrailerAndRoundTrips);
    RUN_TEST_CASE(sithGamesaveExtra, HealChoiceWritesExactTrailerBytesAndRoundTrips);
    RUN_TEST_CASE(sithGamesaveExtra, HealIdsAndBlocksRestoreRules);
    RUN_TEST_CASE(sithGamesaveExtra, HealBadLengthIsDamagedAndResetsEverything);
    RUN_TEST_CASE(sithGamesaveExtra, EveryCutByteOfHealTrailersIsDamagedExceptAnAbsentOne);
    RUN_TEST_CASE(sithGamesaveExtra, FailedWriteFailsTrailerWithHealChoice);
    RUN_TEST_CASE(sithGamesaveExtra, OldSaveAndAnotherMagicGiveFreeSlotsWithoutLog);
    RUN_TEST_CASE(sithGamesaveExtra, UnknownTagsAreSkippedByLength);
    RUN_TEST_CASE(sithGamesaveExtra, InvalidIdsBecomeFreeAndDuplicateFreesRight);
    RUN_TEST_CASE(sithGamesaveExtra, EveryCutByteOfTheTrailerIsDamagedExceptAnAbsentOne);
    RUN_TEST_CASE(sithGamesaveExtra, HugeCountsLengthsAndWrongVersionAreDamaged);
    RUN_TEST_CASE(sithGamesaveExtra, FailedWriteFailsTheTrailer);
#else
    RUN_TEST_CASE(sithGamesaveExtra, NonQolBuildWritesNothingAndRestoresNothing);
#endif
}
