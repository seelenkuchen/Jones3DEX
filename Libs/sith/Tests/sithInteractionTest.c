// Added: the interaction target query. The suite compiles the real sithPlayerActions.c,
// sithPlayerControls.c and sithCollision.c with synthetic geometry and records the COG messages a
// press sends, so a test proves the prompt query names exactly the surface, thing or item the press
// acts on and leaves the collision scratch untouched.
#include <unity_fixture.h>

#include <string.h>

#include <rdroid/Math/rdVector.h>
#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithCollision.h>
#include <sith/Engine/sithIntersect.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerActions.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Gameplay/sithWhip.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWeapon.h>
#include <sith/World/sithWorld.h>
#include <std/General/std.h>
#include <std/General/stdUtil.h>
#include <std/General/stdControl.h>
#include <std/Null/stdControlNull.h>

static SithWorld sithInteractionTest_world;
static SithSector sithInteractionTest_sector;
static SithSurface sithInteractionTest_aSurfaces[2];
#define sithInteractionTest_surface sithInteractionTest_aSurfaces[0]
#define sithInteractionTest_floorSurface sithInteractionTest_aSurfaces[1]
static int sithInteractionTest_aFaceVertices[4];
static int sithInteractionTest_aFloorFaceVertices[4];
static rdVector3 sithInteractionTest_aVertices[8];
static SithThing sithInteractionTest_aThings[6];
static SithPlayer sithInteractionTest_player;
static SithCog sithInteractionTest_cog;
static SithCogScript sithInteractionTest_script;
static rdModel3 sithInteractionTest_model;
static tHostServices sithInteractionTest_hostServices;
static tHostServices* sithInteractionTest_pSavedHostServices;
static SithWorld* sithInteractionTest_pSavedWorld;
static SithThing* sithInteractionTest_pSavedLocalPlayer;
static int sithInteractionTest_numAsserts;
static int sithInteractionTest_numSurfaceMessages;
static int sithInteractionTest_numThingMessages;
static SithSurface* sithInteractionTest_pLastSurface;
static SithThing* sithInteractionTest_pLastThing;

#define PLAYER (&sithInteractionTest_aThings[0])
#define COG (&sithInteractionTest_aThings[1])
#define ITEM (&sithInteractionTest_aThings[2])
#define OTHERPLAYER (&sithInteractionTest_aThings[3])
#define VEHICLE (&sithInteractionTest_aThings[4])
#define VEHICLEPLAYER (&sithInteractionTest_aThings[5])

TEST_GROUP(sithInteraction);

static int J3DAPI sithInteractionTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI sithInteractionTest_RecordAssert(const char* pText, const char* pFile, int line)
{
    (void)pText;
    (void)pFile;
    (void)line;
    ++sithInteractionTest_numAsserts;
}

void J3DAPI sithInteractionTest_SurfaceSendMessage(const SithSurface* pSurf,
    const SithThing* pSrcThing, SithCogMsgType messageType)
{
    (void)pSrcThing;
    (void)messageType;
    ++sithInteractionTest_numSurfaceMessages;
    sithInteractionTest_pLastSurface = (SithSurface*)pSurf;
}

int J3DAPI sithInteractionTest_ThingSendMessage(const SithThing* pThing, const SithThing* pSrcThing,
    SithCogMsgType messageType)
{
    (void)pSrcThing;
    (void)messageType;
    ++sithInteractionTest_numThingMessages;
    sithInteractionTest_pLastThing = (SithThing*)pThing;
    return 0;
}

void J3DAPI sithInteractionTest_SendMessage(SithCog* pCog, SithCogMsgType messageType,
    SithCogSymbolRefType senderType, int senderIdx, SithCogSymbolRefType srcType, int srcIdx,
    int linkId)
{
    (void)pCog;
    (void)messageType;
    (void)senderType;
    (void)senderIdx;
    (void)srcType;
    (void)srcIdx;
    (void)linkId;
}

void J3DAPI sithInteractionTest_SectorSendMessage(const SithSector* pSector, const SithThing* pThing,
    SithCogMsgType messageType)
{
    (void)pSector;
    (void)pThing;
    (void)messageType;
}

int J3DAPI sithInteractionTest_ThingSendMessageEx(const SithThing* pThing,
    const SithThing* pSrcThing, SithCogMsgType messageType, int param0, int param1, int param2,
    int param3)
{
    (void)pThing;
    (void)pSrcThing;
    (void)messageType;
    (void)param0;
    (void)param1;
    (void)param2;
    (void)param3;
    return 0;
}

static void sithInteractionTest_InitThing(SithThing* pThing, int idx, SithThingType type,
    const rdVector3* pPos)
{
    STD_ZEROMEM(pThing, sizeof(*pThing));
    pThing->idx       = idx;
    pThing->type      = type;
    pThing->controlType = SITH_CT_PLAYER;
    pThing->moveType  = SITH_MT_PHYSICS;
    pThing->pos       = *pPos;
    pThing->pInSector = &sithInteractionTest_sector;
    pThing->collide.type = SITH_COLLIDE_SPHERE;
    pThing->collide.size = 0.05f;
    pThing->collide.movesize = 0.05f;
    pThing->orient.rvec = (rdVector3){ 1.0f, 0.0f, 0.0f };
    pThing->orient.lvec = (rdVector3){ 0.0f, 1.0f, 0.0f };
    pThing->orient.uvec = (rdVector3){ 0.0f, 0.0f, 1.0f };
    pThing->pNextThingInSector = NULL;
}

static void sithInteractionTest_ResetScene(void)
{
    STD_ZEROMEM(&sithInteractionTest_world, sizeof(sithInteractionTest_world));
    STD_ZEROMEM(&sithInteractionTest_sector, sizeof(sithInteractionTest_sector));
    STD_ZEROMEM(sithInteractionTest_aSurfaces, sizeof(sithInteractionTest_aSurfaces));
    STD_ZEROMEM(sithInteractionTest_aThings, sizeof(sithInteractionTest_aThings));
    STD_ZEROMEM(&sithInteractionTest_player, sizeof(sithInteractionTest_player));

    sithInteractionTest_aVertices[0] = (rdVector3){ -0.2f, 0.06f, -0.2f };
    sithInteractionTest_aVertices[1] = (rdVector3){  0.2f, 0.06f, -0.2f };
    sithInteractionTest_aVertices[2] = (rdVector3){  0.2f, 0.06f,  0.2f };
    sithInteractionTest_aVertices[3] = (rdVector3){ -0.2f, 0.06f,  0.2f };
    for ( int i = 0; i < 4; ++i )
    {
        sithInteractionTest_aFaceVertices[i] = i;
        sithInteractionTest_aFloorFaceVertices[i] = i + 4;
    }

    sithInteractionTest_world.aThings    = sithInteractionTest_aThings;
    sithInteractionTest_world.numThings  = STD_ARRAYLEN(sithInteractionTest_aThings);
    sithInteractionTest_world.aSectors   = &sithInteractionTest_sector;
    sithInteractionTest_world.numSectors = 1;
    sithInteractionTest_world.aVertices  = sithInteractionTest_aVertices;
    sithInteractionTest_world.numVertices = STD_ARRAYLEN(sithInteractionTest_aVertices);

    sithInteractionTest_sector.pFirstSurface = &sithInteractionTest_surface;
    sithInteractionTest_sector.numSurfaces   = 1;
    sithInteractionTest_sector.pFirstThingInSector = NULL;

    sithInteractionTest_surface.pSector = &sithInteractionTest_sector;
    sithInteractionTest_surface.flags   = SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION;
    sithInteractionTest_surface.face.numVertices = 4;
    sithInteractionTest_surface.face.aVertices   = sithInteractionTest_aFaceVertices;
    sithInteractionTest_surface.face.normal      = (rdVector3){ 0.0f, -1.0f, 0.0f };

    const rdVector3 zeroPos = { 0.0f, 0.0f, 0.0f };
    const rdVector3 frontPos = { 0.0f, 0.06f, 0.0f };
    sithInteractionTest_InitThing(PLAYER, 0, SITH_THING_PLAYER, &zeroPos);
    sithInteractionTest_InitThing(COG, 1, SITH_THING_COG, &frontPos);
    sithInteractionTest_InitThing(ITEM, 2, SITH_THING_ITEM, &frontPos);
    sithInteractionTest_InitThing(OTHERPLAYER, 3, SITH_THING_PLAYER, &frontPos);
    // Added: the vehicle and its vehicle player are outside the sector until a vehicle scene uses them.
    sithInteractionTest_InitThing(VEHICLE, 4, SITH_THING_COG, &zeroPos);
    sithInteractionTest_InitThing(VEHICLEPLAYER, 5, SITH_THING_PLAYER, &zeroPos);

    // Added: a COG with an activated handler is linked to the surface and attached to the things.
    STD_ZEROMEM(&sithInteractionTest_cog, sizeof(sithInteractionTest_cog));
    STD_ZEROMEM(&sithInteractionTest_script, sizeof(sithInteractionTest_script));
    sithInteractionTest_cog.pScript = &sithInteractionTest_script;
    sithInteractionTest_script.numHandlers = 1;
    sithInteractionTest_script.aHandlers[0].type = SITHCOG_MSG_ACTIVATE;
    STD_STRCPY(sithInteractionTest_cog.aName, "test_cog");

    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    PLAYER->thingInfo.actorInfo.pPlayer = &sithInteractionTest_player;
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID = SITHWEAPON_NOWEAPONSELECTED;
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInteractionTest_player.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInteractionTest_player.curItemID   = 0;

    COG->flags = SITH_TF_COGLINKED;

    sithWorld_g_pCurrentWorld      = &sithInteractionTest_world;
    sithPlayer_g_pLocalPlayerThing = PLAYER;
    sithPlayer_g_playerNum         = 0;
    sithPlayer_g_numPlayers        = 1;
    sithPlayer_g_aPlayers[0].pThing = PLAYER;

    sithTime_g_clockTime    = 1000u;
    sithTime_g_secGameTime  = 10.0;
    sithTime_g_bPaused      = 0;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithPlayerActions_msecCurActivateTime = 0;

    sithInteractionTest_numSurfaceMessages = 0;
    sithInteractionTest_numThingMessages   = 0;
    sithInteractionTest_pLastSurface       = NULL;
    sithInteractionTest_pLastThing         = NULL;

    COG->pCog = &sithInteractionTest_cog;
    ITEM->pCog = &sithInteractionTest_cog;
    OTHERPLAYER->pCog = &sithInteractionTest_cog;
    sithCog_LinkCogToSurface(&sithInteractionTest_cog, &sithInteractionTest_surface, 1,
        SITHTHING_TYPEMASK(SITH_THING_PLAYER));
}

// Added: a vertical wall in front of the player at y; its top edge is the climbable ledge height.
static void sithInteractionTest_SetWall(float y, float bottomZ, float topZ, SithSurfaceFlag flags)
{
    sithInteractionTest_aVertices[0] = (rdVector3){ -0.2f, y, bottomZ };
    sithInteractionTest_aVertices[1] = (rdVector3){  0.2f, y, bottomZ };
    sithInteractionTest_aVertices[2] = (rdVector3){  0.2f, y, topZ };
    sithInteractionTest_aVertices[3] = (rdVector3){ -0.2f, y, topZ };
    sithInteractionTest_surface.flags = flags;
    sithInteractionTest_surface.face.normal = (rdVector3){ 0.0f, -1.0f, 0.0f };
}

// Added: a floor below the player for the push/pull move checks.
static void sithInteractionTest_AddFloor(float z)
{
    sithInteractionTest_aVertices[4] = (rdVector3){ -1.0f, -1.0f, z };
    sithInteractionTest_aVertices[5] = (rdVector3){  1.0f, -1.0f, z };
    sithInteractionTest_aVertices[6] = (rdVector3){  1.0f,  1.0f, z };
    sithInteractionTest_aVertices[7] = (rdVector3){ -1.0f,  1.0f, z };

    sithInteractionTest_floorSurface.pSector = &sithInteractionTest_sector;
    sithInteractionTest_floorSurface.flags   = SITH_SURFACE_COLLISION;
    sithInteractionTest_floorSurface.face.numVertices = 4;
    sithInteractionTest_floorSurface.face.aVertices   = sithInteractionTest_aFloorFaceVertices;
    sithInteractionTest_floorSurface.face.normal      = (rdVector3){ 0.0f, 0.0f, 1.0f };
    sithInteractionTest_sector.numSurfaces = 2;
}

TEST_SETUP(sithInteraction)
{
    STD_ZEROMEM(&sithInteractionTest_hostServices, sizeof(sithInteractionTest_hostServices));
    sithInteractionTest_hostServices.pStatusPrint  = sithInteractionTest_Print;
    sithInteractionTest_hostServices.pMessagePrint = sithInteractionTest_Print;
    sithInteractionTest_hostServices.pWarningPrint = sithInteractionTest_Print;
    sithInteractionTest_hostServices.pErrorPrint   = sithInteractionTest_Print;
    sithInteractionTest_hostServices.pDebugPrint   = sithInteractionTest_Print;
    sithInteractionTest_hostServices.pAssert       = sithInteractionTest_RecordAssert;

    sithInteractionTest_pSavedHostServices = sith_g_pHS;
    sithInteractionTest_pSavedWorld        = sithWorld_g_pCurrentWorld;
    sithInteractionTest_pSavedLocalPlayer  = sithPlayer_g_pLocalPlayerThing;
    sith_g_pHS = &sithInteractionTest_hostServices;
    sithInteractionTest_numAsserts = 0;

    sithCollision_ResetGlobals();
    sithCollision_Startup();
    sithCog_ResetGlobals();
    sithControl_ClearKeyOverrides();
    sithPlayerControls_Reset();
    sithWeapon_ResetGlobals();
    sithWeapon_SetQuickWhipEnabled(J3D_QOL_VALUE(1, 0));
    sithInteractionTest_ResetScene();
    sithWhip_SetTargetsForTest(NULL, NULL);
}

TEST_TEAR_DOWN(sithInteraction)
{
    sithCollision_Shutdown();
    sithWorld_g_pCurrentWorld      = sithInteractionTest_pSavedWorld;
    sithPlayer_g_pLocalPlayerThing = sithInteractionTest_pSavedLocalPlayer;
    sith_g_pHS                     = sithInteractionTest_pSavedHostServices;
    TEST_ASSERT_EQUAL_INT(0, sithInteractionTest_numAsserts);
}

static void sithInteractionTest_KeepOnlySurface(const SithSurfaceFlag flags)
{
    sithInteractionTest_surface.flags = flags;
    sithInteractionTest_sector.pFirstThingInSector = NULL;
}

static void sithInteractionTest_KeepOnlyThing(SithThing* pThing)
{
    sithInteractionTest_surface.flags = SITH_SURFACE_COLLISION; // not COGLINKED
    sithInteractionTest_sector.pFirstThingInSector = pThing;
    pThing->pNextThingInSector = NULL;
}

// Added: puts the whip in the player's hands and installs the whip-aim targets directly, so the
// interaction query tests read the same target choice the press would make.
static void sithInteractionTest_EquipWhip(SithThing* pSwing, SithThing* pClimb)
{
    sithWeapon_InitalizeActorWeapon(PLAYER);
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_WHIP;
    sithInteractionTest_player.curWeaponID = SITHWEAPON_WHIP;
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP, SITHINVENTORY_TYPE_UNKNOWN_200);
    sithWhip_SetTargetsForTest(pSwing, pClimb);
}

// Added: a real search target for the whip finders, found by the collision code rather than
// installed with sithWhip_SetTargetsForTest.
static void sithInteractionTest_SetUpWhipSearchThing(SithThing* pThing, const rdVector3* pPos,
    SithThingFlag flags)
{
    sithInteractionTest_KeepOnlyThing(pThing);
    pThing->flags = flags;
    pThing->pos = *pPos;
    pThing->collide.type = SITH_COLLIDE_SPHERE;
    pThing->collide.size = 0.05f;
    pThing->collide.movesize = 0.05f;
    pThing->pInSector = &sithInteractionTest_sector;
}

// Added: the quick whip availability scene: standing on a whip-aim surface with the whip owned.
static void sithInteractionTest_SetUpQuickWhipScene(void)
{
    const rdVector3 swingPos = { 0.0f, 0.1f, 0.0f };
    sithInteractionTest_SetUpWhipSearchThing(COG, &swingPos, SITH_TF_WHIPSWING);

    sithInteractionTest_surface.flags |= SITH_SURFACE_WHIPAIM;
    PLAYER->attach.flags = SITH_ATTACH_SURFACE;
    PLAYER->attach.attachedToStructure.pSurfaceAttached = &sithInteractionTest_surface;

    sithWeapon_InitalizeActorWeapon(PLAYER);
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInteractionTest_player.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP, SITHINVENTORY_TYPE_REGISTERED);
    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].amount = 1.0f;
    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].status = SITHINVENTORY_ITEM_AVAILABLE;
}

// Added: the quick whip anywhere scene: the whip in the inventory and a previous weapon drawn,
// but no whip-aim point and no target, so the quick whip fires the whip normally.
static void sithInteractionTest_SetUpQuickWhipAnywhereScene(SithWeaponId previousWeaponID)
{
    sithInteractionTest_SetUpQuickWhipScene();
    sithWhip_SetTargetsForTest(NULL, NULL);
    sithInteractionTest_sector.pFirstThingInSector = NULL;
    PLAYER->attach.flags = 0;
    sithInteractionTest_surface.flags &= ~SITH_SURFACE_WHIPAIM;

    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = previousWeaponID;
    sithInteractionTest_player.curWeaponID = previousWeaponID;
    if ( previousWeaponID != SITHWEAPON_NO_WEAPON )
    {
        sithInventory_SetInventoryFlags(PLAYER, previousWeaponID,
            (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_REGISTERED | SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_PLAYERWEAPON));
        sithInteractionTest_player.aItems[previousWeaponID].amount = 1.0f;
        sithInteractionTest_player.aItems[previousWeaponID].status = SITHINVENTORY_ITEM_AVAILABLE;
    }

    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP,
        SITHINVENTORY_TYPE_WEAPON);
    // The fixture has no whip COG, so this scene takes the plain fire branch instead of the
    // swing/climb pre-check, exactly as the press does when the whip has no target.
    sithInventory_g_aTypes[SITHWEAPON_WHIP].flags &= ~SITHINVENTORY_TYPE_UNKNOWN_200;
    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].amount = 1.0f;
    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].status = SITHINVENTORY_ITEM_AVAILABLE;
}

// Added: completes the draw a previous weapon's selection started, so the whip is current.
static void sithInteractionTest_CompleteWhipDraw(void)
{
    PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID   = SITHWEAPON_NOWEAPONSELECTED;
    PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID = SITHWEAPON_NOWEAPONDESELECTED;
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID        = SITHWEAPON_WHIP;
    sithInteractionTest_player.curWeaponID                    = SITHWEAPON_WHIP;
}

// Added: the game registers every weapon key at startup; a test that reaches the ordinary weapon
// control loop must register them too, because sithControl_GetKey asserts on an unregistered one.
static void sithInteractionTest_RegisterWeaponKeys(void)
{
    sithControl_RegisterKeyFunction(SITHCONTROL_QUICKWHIP);
    for ( SithControlFunction keyId = SITHCONTROL_WSELECT0; (unsigned int)keyId <= SITHCONTROL_WSELECT16; ++keyId )
    {
        sithControl_RegisterKeyFunction(keyId);
    }

    sithControl_RegisterKeyFunction(SITHCONTROL_ACT2);
    sithControl_RegisterKeyFunction(SITHCONTROL_WEAPONTOGGLE);
    sithControl_RegisterKeyFunction(SITHCONTROL_LIGHTERTOGGLE);
    sithControl_RegisterKeyFunction(SITHCONTROL_NEXTWEAPON);
    sithControl_RegisterKeyFunction(SITHCONTROL_PREVWEAPON);
    sithControl_RegisterKeyFunction(SITHCONTROL_CHALK);
}

TEST(sithInteraction, QueryAndActivateAgreeOnCogSurface)
{
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION);

    SithPlayerActionsTarget target;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERACTIONS_TARGET_SURFACE, target.kind);
    TEST_ASSERT_EQUAL_PTR(&sithInteractionTest_surface, target.pSurface);
    TEST_ASSERT_NULL(target.pThing);
    TEST_ASSERT_EQUAL_INT(0, sithInteractionTest_numSurfaceMessages);

    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithInteractionTest_numSurfaceMessages);
    TEST_ASSERT_EQUAL_PTR(&sithInteractionTest_surface, sithInteractionTest_pLastSurface);
}

TEST(sithInteraction, QueryAndActivateAgreeOnCogThing)
{
    sithInteractionTest_KeepOnlyThing(COG);

    SithPlayerActionsTarget target;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERACTIONS_TARGET_THING, target.kind);
    TEST_ASSERT_EQUAL_PTR(COG, target.pThing);
    TEST_ASSERT_NULL(target.pSurface);
    TEST_ASSERT_EQUAL_INT(0, sithInteractionTest_numThingMessages);

    sithPlayerActions_msecCurActivateTime = 0;
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithInteractionTest_numThingMessages);
    TEST_ASSERT_EQUAL_PTR(COG, sithInteractionTest_pLastThing);
}

TEST(sithInteraction, MovableThingHasNoPromptAndNoActivation)
{
    COG->flags |= SITH_TF_MOVABLE;
    sithInteractionTest_KeepOnlyThing(COG);

    SithPlayerActionsTarget target;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERACTIONS_TARGET_NONE, target.kind);

    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithInteractionTest_numThingMessages);
}

TEST(sithInteraction, DrawnWeaponHasNoPromptAndNoActivation)
{
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION);
    sithInteractionTest_player.curWeaponID = SITHWEAPON_PISTOL;
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;

    SithPlayerActionsTarget target;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithInteractionTest_numSurfaceMessages);
}

TEST(sithInteraction, AiDoesNotActivatePlayerThings)
{
    OTHERPLAYER->flags = SITH_TF_COGLINKED;
    PLAYER->controlType = SITH_CT_AI;
    sithInteractionTest_KeepOnlyThing(OTHERPLAYER);

    SithPlayerActionsTarget target;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));

    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithInteractionTest_numThingMessages);
}

TEST(sithInteraction, RepeatGuardHidesThePromptAndThePress)
{
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION);

    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithInteractionTest_numSurfaceMessages);

    SithPlayerActionsTarget target;
    sithTime_g_clockTime = 1100u;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithInteractionTest_numSurfaceMessages);

    sithTime_g_clockTime = 1600u;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
}

TEST(sithInteraction, StandingQueryPicksTheItemThePressWouldFind)
{
    COG->pInSector = &sithInteractionTest_sector;
    sithInteractionTest_sector.pFirstThingInSector = ITEM;
    ITEM->pNextThingInSector = NULL;
    sithInteractionTest_surface.flags = SITH_SURFACE_COLLISION; // not COGLINKED

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_PICKUP, interaction.kind);
    TEST_ASSERT_EQUAL_PTR(ITEM, interaction.pThing);

    int bFoundFloorItem = -1;
    SithThing* pItemThing = sithCollision_FindItemThing(PLAYER, &bFoundFloorItem);
    TEST_ASSERT_EQUAL_PTR(ITEM, pItemThing);
    TEST_ASSERT_EQUAL_INT(interaction.bFloorItem, bFoundFloorItem);
}

TEST(sithInteraction, StandingQueryPicksAFloorItem)
{
    ITEM->pos = (rdVector3){ 0.0f, 0.025f, -0.06f };
    sithInteractionTest_sector.pFirstThingInSector = ITEM;
    ITEM->pNextThingInSector = NULL;
    sithInteractionTest_surface.flags = SITH_SURFACE_COLLISION; // not COGLINKED

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_PICKUP, interaction.kind);
    TEST_ASSERT_EQUAL_PTR(ITEM, interaction.pThing);
    TEST_ASSERT_EQUAL_INT(1, interaction.bFloorItem);

    int bFoundFloorItem = -1;
    TEST_ASSERT_EQUAL_PTR(ITEM, sithCollision_FindItemThing(PLAYER, &bFoundFloorItem));
    TEST_ASSERT_EQUAL_INT(1, bFoundFloorItem);
}

TEST(sithInteraction, ReadOnlySearchLeavesTheThingOrientationTranslation)
{
    // A face-collision target makes the intersection park the thing's position in orient.dvec.
    // The read-only scope must put the original value back.
    STD_ZEROMEM(&sithInteractionTest_model, sizeof(sithInteractionTest_model));
    COG->collide.type = SITH_COLLIDE_FACE;
    COG->renderData.type = RD_THING_MODEL3;
    COG->renderData.data.pModel3 = &sithInteractionTest_model;
    COG->orient.dvec = (rdVector3){ 0.3f, 0.4f, 0.5f };
    const rdVector3 savedDvec = COG->orient.dvec;

    const rdVector3 startPos = { 0.0f, 0.0f, 0.0f };
    const rdVector3 moveNorm = { 0.0f, 1.0f, 0.0f };
    float hitDistance = 0.0f;
    rdModel3Mesh* pMesh = NULL;
    rdFace* pFace = NULL;
    rdVector3 hitNorm = { 0.0f, 0.0f, 0.0f };

    TEST_ASSERT_TRUE(sithCollision_BeginReadOnlySearch());
    TEST_ASSERT_TRUE(sithCollision_IsReadOnlySearchActive());
    sithIntersect_CheckSphereThingIntersection(PLAYER, &startPos, &moveNorm, 0.08f, 0.025f,
        COG, 0, &hitDistance, &pMesh, &pFace, &hitNorm);
    sithCollision_EndReadOnlySearch();
    TEST_ASSERT_FALSE(sithCollision_IsReadOnlySearchActive());

    TEST_ASSERT_EQUAL_FLOAT(savedDvec.x, COG->orient.dvec.x);
    TEST_ASSERT_EQUAL_FLOAT(savedDvec.y, COG->orient.dvec.y);
    TEST_ASSERT_EQUAL_FLOAT(savedDvec.z, COG->orient.dvec.z);
}

TEST(sithInteraction, CogWithoutActivateHandlerHidesUse)
{
    sithInteractionTest_script.numHandlers = 0;
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION);

    SithPlayerActionsTarget target;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERACTIONS_TARGET_NONE, target.kind);

    // Activate itself is unchanged: it still sends the message even without a handler.
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithInteractionTest_numSurfaceMessages);
}

TEST(sithInteraction, ThingWithoutActivateHandlerHidesUse)
{
    sithInteractionTest_script.numHandlers = 0;
    sithInteractionTest_KeepOnlyThing(COG);

    SithPlayerActionsTarget target;
    TEST_ASSERT_FALSE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));

    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithInteractionTest_numThingMessages);
}

TEST(sithInteraction, ThingLinkedCogWithActivateHandlerShowsUse)
{
    COG->pCog = NULL;
    sithCog_LinkCogToThing(&sithInteractionTest_world, &sithInteractionTest_cog, COG, 1,
        SITHTHING_TYPEMASK(SITH_THING_PLAYER));
    sithInteractionTest_KeepOnlyThing(COG);

    SithPlayerActionsTarget target;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERACTIONS_TARGET_THING, target.kind);
    TEST_ASSERT_EQUAL_PTR(COG, target.pThing);
}

TEST(sithInteraction, ItemWithoutActivateHandlerHidesPickUp)
{
    sithInteractionTest_script.numHandlers = 0;
    ITEM->pCog = &sithInteractionTest_cog;
    sithInteractionTest_sector.pFirstThingInSector = ITEM;
    ITEM->pNextThingInSector = NULL;
    sithInteractionTest_surface.flags = SITH_SURFACE_COLLISION; // not COGLINKED

    SithPlayerInteraction interaction;
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));

    // The press's finder still sees the item; only the prompt is withheld.
    int bFoundFloorItem = -1;
    TEST_ASSERT_EQUAL_PTR(ITEM, sithCollision_FindItemThing(PLAYER, &bFoundFloorItem));
}

TEST(sithInteraction, QueryLeavesTheCollisionScratchUnchanged)
{
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION);

    const uint64_t before = sithCollision_GetScratchChecksumForTest();
    for ( int i = 0; i < 16; ++i )
    {
        SithPlayerActionsTarget target;
        TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    }
    TEST_ASSERT_EQUAL_UINT64(before, sithCollision_GetScratchChecksumForTest());
    TEST_ASSERT_EQUAL_INT(0, sithInteractionTest_numSurfaceMessages);
}

TEST(sithInteraction, QueryDoesNotStartTheRepeatGuard)
{
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COGLINKED | SITH_SURFACE_COLLISION);

    SithPlayerActionsTarget target;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_Activate(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithInteractionTest_numSurfaceMessages);
}

// Added: the movable-object scene the standing press uses for push/pull. The object must be in
// front and close enough for the grab search; the floor makes the press's move checks pass.
static void sithInteractionTest_SetUpMovableScene(float objectZ, float objectMovesize,
    SithSurfaceFlag wallFlags)
{
    sithInteractionTest_SetWall(0.06f, -0.2f, 0.2f, wallFlags);
    sithInteractionTest_AddFloor(-0.07f);

    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    PLAYER->attach.flags = SITH_ATTACH_THING; // the grab search requires an attached player
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInteractionTest_player.curWeaponID = SITHWEAPON_NO_WEAPON;

    COG->flags = SITH_TF_MOVABLE;
    COG->pCog = NULL;
    COG->pos = (rdVector3){ 0.0f, 0.05f, objectZ };
    COG->collide.type = SITH_COLLIDE_SPHERE;
    COG->collide.size = 0.05f;
    COG->collide.movesize = objectMovesize;
    COG->attach.flags = 0;
    COG->pInSector = &sithInteractionTest_sector;
    COG->pNextThingInSector = NULL;
    sithInteractionTest_sector.pFirstThingInSector = COG;
}

TEST(sithInteraction, StandingQueryShowsPushAndPull)
{
    sithInteractionTest_SetUpMovableScene(0.0f, 0.05f, (SithSurfaceFlag)0);

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_PUSH_PULL, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_ACT2, interaction.control);
    TEST_ASSERT_EQUAL_PTR(COG, interaction.pThing);
}

TEST(sithInteraction, StandingQueryShowsPushOnlyWhenPullIsTooHigh)
{
    // A large object below the player fails the press's pull height check but not the push checks.
    sithInteractionTest_SetUpMovableScene(-0.03f, 0.1f, (SithSurfaceFlag)0);

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_PUSH, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_ACT2, interaction.control);
    TEST_ASSERT_EQUAL_PTR(COG, interaction.pThing);
}

TEST(sithInteraction, StandingQueryShowsPullOnlyWhenPushIsBlocked)
{
    // The wall in front blocks the press's push move but not the pull move away from it.
    sithInteractionTest_SetUpMovableScene(0.0f, 0.05f, SITH_SURFACE_COLLISION);

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_PULL, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_ACT2, interaction.control);
    TEST_ASSERT_EQUAL_PTR(COG, interaction.pThing);
}

TEST(sithInteraction, JumpQueryShowsClimbOn1mLikeThePress)
{
    sithInteractionTest_SetWall(0.07f, -0.2f, 0.1f, SITH_SURFACE_COLLISION);
    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    PLAYER->attach.flags = 0;

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_CLIMB_UP, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_JUMP, interaction.control);

    // The press tries 2m first and then 1m; the query reports the same winner.
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_CanClimbOn2m(PLAYER));
    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_CanClimbOn1m(PLAYER));
}

TEST(sithInteraction, JumpQueryShowsClimbWallMount)
{
    sithInteractionTest_SetWall(0.07f, -0.2f, 0.03f, SITH_SURFACE_CLIMBABLE | SITH_SURFACE_COLLISION);
    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    PLAYER->attach.flags = 0;

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_CLIMB, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_JUMP, interaction.control);
    TEST_ASSERT_EQUAL_PTR(&sithInteractionTest_surface, interaction.pSurface);

    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_CanClimbOn2m(PLAYER));
    TEST_ASSERT_EQUAL_INT(0, sithPlayerActions_CanClimbOn1m(PLAYER));
}

TEST(sithInteraction, ClimbIdleQueryShowsPullUpWithActivate)
{
    sithInteractionTest_SetWall(0.07f, -0.2f, 0.03f, SITH_SURFACE_CLIMBABLE | SITH_SURFACE_COLLISION);
    PLAYER->moveStatus = SITHPLAYERMOVE_CLIMBIDLE;
    PLAYER->attach.flags = 0;

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_CLIMB_UP, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_ACT2, interaction.control);

    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_CanPullUp(PLAYER));
}

TEST(sithInteraction, HangingQueryShowsPullUpWithForward)
{
    sithInteractionTest_SetWall(0.07f, -0.2f, 0.03f, SITH_SURFACE_COLLISION);
    PLAYER->moveStatus = SITHPLAYERMOVE_HANGING;
    PLAYER->attach.flags = 0;

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_CLIMB_UP, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_FORWARD, interaction.control);

    TEST_ASSERT_EQUAL_INT(1, sithPlayerActions_CanPullUp(PLAYER));
}

TEST(sithInteraction, WaterSurfaceQueryShowsLedgePullUpWithJump)
{
    sithInteractionTest_SetWall(0.06f, -0.2f, 0.1f,
        SITH_SURFACE_COLLISION | SITH_SURFACE_WATERLEDGE);
    PLAYER->moveStatus = SITHPLAYERMOVE_SWIMIDLE;
    PLAYER->attach.flags = 0;
    PLAYER->moveInfo.physics.flags = SITH_PF_ONWATERSURFACE;
    sithPlayerControls_SetSwimIdleTimeForTest(1.0f);

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_CLIMB_UP, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_JUMP, interaction.control);
}

TEST(sithInteraction, PushPullClimbQueriesLeaveTheCollisionScratchUnchanged)
{
    sithInteractionTest_SetUpMovableScene(0.0f, 0.05f, (SithSurfaceFlag)0);

    SithPlayerInteraction interaction;
    const uint64_t before = sithCollision_GetScratchChecksumForTest();
    for ( int i = 0; i < 8; ++i )
    {
        TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    }
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_PUSH_PULL, interaction.kind);
    TEST_ASSERT_EQUAL_UINT64(before, sithCollision_GetScratchChecksumForTest());

    sithInteractionTest_ResetScene();
    sithInteractionTest_SetWall(0.07f, -0.2f, 0.1f, SITH_SURFACE_COLLISION);
    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    PLAYER->attach.flags = 0;

    const uint64_t climbBefore = sithCollision_GetScratchChecksumForTest();
    for ( int i = 0; i < 8; ++i )
    {
        TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    }
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_CLIMB_UP, interaction.kind);
    TEST_ASSERT_EQUAL_UINT64(climbBefore, sithCollision_GetScratchChecksumForTest());
}

TEST(sithInteraction, WhipSwingQueryShowsSwingWithActivate)
{
    sithInteractionTest_EquipWhip(COG, NULL);

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_WHIP_SWING, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_ACT2, interaction.control);
    TEST_ASSERT_EQUAL_PTR(COG, interaction.pThing);

    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_QueryWhipPress(PLAYER, &bSwing));
    TEST_ASSERT_EQUAL_INT(1, bSwing);
}

TEST(sithInteraction, WhipClimbQueryShowsClimbWithActivate)
{
    sithInteractionTest_EquipWhip(NULL, COG);

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_WHIP_CLIMB, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_ACT2, interaction.control);
    TEST_ASSERT_EQUAL_PTR(COG, interaction.pThing);

    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_QueryWhipPress(PLAYER, &bSwing));
    TEST_ASSERT_EQUAL_INT(0, bSwing);
}

TEST(sithInteraction, WhipSwingTargetFlaggedClimbGetsNoPrompt)
{
    sithInteractionTest_EquipWhip(COG, NULL);
    COG->flags |= SITH_TF_WHIPCLIMB;
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COLLISION);

    SithPlayerInteraction interaction;
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_NONE, interaction.kind);

    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_QueryWhipPress(PLAYER, &bSwing));
}

TEST(sithInteraction, NoWhipDrawnGetsNoWhipPrompt)
{
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COLLISION);
    sithWhip_SetTargetsForTest(COG, NULL);

    SithPlayerInteraction interaction;
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_NONE, interaction.kind);

    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_QueryWhipPress(PLAYER, &bSwing));
}

TEST(sithInteraction, QuickWhipQueryShowsSwingAndClimbWithItsBinding)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipScene();

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_WHIP_SWING, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_QUICKWHIP, interaction.control);
    TEST_ASSERT_EQUAL_PTR(COG, interaction.pThing);

    // The same query answers the climb target and kind from the whip finders.
    COG->flags = SITH_TF_WHIPCLIMB;
    COG->pos = (rdVector3){ 0.0f, 0.0f, 0.4f };
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_WHIP_CLIMB, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_QUICKWHIP, interaction.control);
    TEST_ASSERT_EQUAL_PTR(COG, interaction.pThing);

    // With the option off the fast path is gone, so with no other target there is no prompt.
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_WHIPAIM | SITH_SURFACE_COLLISION);
    sithWeapon_SetQuickWhipEnabled(0);
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_NONE, interaction.kind);
}

TEST(sithInteraction, WhipQueryRejectsDisabledControlsAndMoveStatusAboveRunning)
{
    sithInteractionTest_EquipWhip(COG, NULL);
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COLLISION);

    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_QueryWhipPress(PLAYER, &bSwing));
    TEST_ASSERT_EQUAL_INT(1, bSwing);

    PLAYER->thingInfo.actorInfo.bControlsDisabled = 1;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_QueryWhipPress(PLAYER, &bSwing));

    SithPlayerInteraction interaction;
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));

    PLAYER->thingInfo.actorInfo.bControlsDisabled = 0;
    PLAYER->moveStatus = SITHPLAYERMOVE_FALLING;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_QueryWhipPress(PLAYER, &bSwing));
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
}

TEST(sithInteraction, WhipQueryChangesNoState)
{
    sithInteractionTest_EquipWhip(COG, OTHERPLAYER);
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COLLISION);

    SithThing* pSwingBefore = sithWhip_GetWhipSwingThing();
    SithThing* pClimbBefore = sithWhip_GetWhipClimbThing();
    const SithThingMoveStatus moveBefore = PLAYER->moveStatus;
    const int controlsBefore = PLAYER->thingInfo.actorInfo.bControlsDisabled;
    const rdVector3 posBefore = PLAYER->pos;
    const SithWeaponId weaponBefore = PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID;
    const float timeBefore = (float)sithTime_g_secGameTime;
    const uint64_t scratchBefore = sithCollision_GetScratchChecksumForTest();

    SithPlayerInteraction interaction;
    for ( int i = 0; i < 8; ++i )
    {
        TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
        TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_WHIP_SWING, interaction.kind);
    }

    TEST_ASSERT_EQUAL_PTR(pSwingBefore, sithWhip_GetWhipSwingThing());
    TEST_ASSERT_EQUAL_PTR(pClimbBefore, sithWhip_GetWhipClimbThing());
    TEST_ASSERT_EQUAL_INT(moveBefore, PLAYER->moveStatus);
    TEST_ASSERT_EQUAL_INT(controlsBefore, PLAYER->thingInfo.actorInfo.bControlsDisabled);
    TEST_ASSERT_EQUAL_FLOAT(posBefore.x, PLAYER->pos.x);
    TEST_ASSERT_EQUAL_FLOAT(posBefore.y, PLAYER->pos.y);
    TEST_ASSERT_EQUAL_FLOAT(posBefore.z, PLAYER->pos.z);
    TEST_ASSERT_EQUAL_INT(weaponBefore, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_FLOAT(timeBefore, (float)sithTime_g_secGameTime);
    TEST_ASSERT_EQUAL_UINT64(scratchBefore, sithCollision_GetScratchChecksumForTest());
}

TEST(sithInteraction, WhipSearchSetsTheSwingTarget)
{
    const rdVector3 pos = { 0.0f, 0.1f, 0.0f };
    sithInteractionTest_SetUpWhipSearchThing(COG, &pos, SITH_TF_WHIPSWING);

    TEST_ASSERT_EQUAL_INT(1, sithWhip_SearchWhipSwingThing(PLAYER));
    TEST_ASSERT_EQUAL_PTR(COG, sithWhip_GetWhipSwingThing());
    TEST_ASSERT_NULL(sithWhip_GetWhipClimbThing());
}

TEST(sithInteraction, WhipSearchSetsTheClimbTarget)
{
    const rdVector3 pos = { 0.0f, 0.0f, 0.4f };
    sithInteractionTest_SetUpWhipSearchThing(COG, &pos, SITH_TF_WHIPCLIMB);

    TEST_ASSERT_EQUAL_INT(1, sithWhip_SearchWhipClimbThing(PLAYER));
    TEST_ASSERT_EQUAL_PTR(COG, sithWhip_GetWhipClimbThing());
    TEST_ASSERT_NULL(sithWhip_GetWhipSwingThing());
}

TEST(sithInteraction, WhipClimbSearchRejectsATargetTooLow)
{
    const rdVector3 pos = { 0.0f, 0.0f, 0.1f };
    sithInteractionTest_SetUpWhipSearchThing(COG, &pos, SITH_TF_WHIPCLIMB);

    TEST_ASSERT_EQUAL_INT(0, sithWhip_SearchWhipClimbThing(PLAYER));
    TEST_ASSERT_NULL(sithWhip_GetWhipClimbThing());
}

TEST(sithInteraction, WhipSearchFindsNothingWithoutATarget)
{
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COLLISION);

    TEST_ASSERT_EQUAL_INT(0, sithWhip_SearchWhipSwingThing(PLAYER));
    TEST_ASSERT_NULL(sithWhip_GetWhipSwingThing());
    TEST_ASSERT_EQUAL_INT(0, sithWhip_SearchWhipClimbThing(PLAYER));
    TEST_ASSERT_NULL(sithWhip_GetWhipClimbThing());
}

TEST(sithInteraction, QuickWhipQueryPicksTheSwingTargetAndChangesNoState)
{
    const rdVector3 swingPos = { 0.0f, 0.1f, 0.0f };
    const rdVector3 climbPos = { 0.0f, 0.0f, 0.4f };
    sithInteractionTest_SetUpWhipSearchThing(COG, &swingPos, SITH_TF_WHIPSWING);
    sithInteractionTest_InitThing(OTHERPLAYER, 3, SITH_THING_PLAYER, &climbPos);
    OTHERPLAYER->flags = SITH_TF_WHIPCLIMB;
    COG->pNextThingInSector = OTHERPLAYER;

    // The old globals point elsewhere; the query must not touch them.
    sithWhip_SetTargetsForTest(ITEM, ITEM);
    SithThing* pSwingBefore = sithWhip_GetWhipSwingThing();
    SithThing* pClimbBefore = sithWhip_GetWhipClimbThing();
    const SithWeaponId weaponBefore = PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID;
    const SithThingMoveStatus moveBefore = PLAYER->moveStatus;
    const uint64_t scratchBefore = sithCollision_GetScratchChecksumForTest();

    SithThing* pTarget = NULL;
    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(1, sithWhip_QueryQuickWhipTarget(PLAYER, &pTarget, &bSwing));
    TEST_ASSERT_EQUAL_PTR(COG, pTarget);
    TEST_ASSERT_EQUAL_INT(1, bSwing);

    TEST_ASSERT_EQUAL_PTR(pSwingBefore, sithWhip_GetWhipSwingThing());
    TEST_ASSERT_EQUAL_PTR(pClimbBefore, sithWhip_GetWhipClimbThing());
    TEST_ASSERT_EQUAL_INT(weaponBefore, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(moveBefore, PLAYER->moveStatus);
    TEST_ASSERT_EQUAL_UINT64(scratchBefore, sithCollision_GetScratchChecksumForTest());
}

TEST(sithInteraction, QuickWhipQueryPicksAClimbTarget)
{
    const rdVector3 pos = { 0.0f, 0.0f, 0.4f };
    sithInteractionTest_SetUpWhipSearchThing(COG, &pos, SITH_TF_WHIPCLIMB);

    SithThing* pTarget = NULL;
    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(1, sithWhip_QueryQuickWhipTarget(PLAYER, &pTarget, &bSwing));
    TEST_ASSERT_EQUAL_PTR(COG, pTarget);
    TEST_ASSERT_EQUAL_INT(0, bSwing);
}

TEST(sithInteraction, QuickWhipQueryRejectsAClimbTargetTooLow)
{
    const rdVector3 pos = { 0.0f, 0.0f, 0.1f };
    sithInteractionTest_SetUpWhipSearchThing(COG, &pos, SITH_TF_WHIPCLIMB);

    SithThing* pTarget = COG;
    int bSwing = 1;
    TEST_ASSERT_EQUAL_INT(0, sithWhip_QueryQuickWhipTarget(PLAYER, &pTarget, &bSwing));
    TEST_ASSERT_NULL(pTarget);
    TEST_ASSERT_EQUAL_INT(0, bSwing);
}

TEST(sithInteraction, CanQuickWhipAcceptsAWhipAimScene)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipScene();

    SithThing* pTarget = NULL;
    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    TEST_ASSERT_EQUAL_PTR(COG, pTarget);
    TEST_ASSERT_EQUAL_INT(1, bSwing);
}

TEST(sithInteraction, CanQuickWhipRejectsEachUnavailableCondition)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipScene();

    SithThing* pTarget = NULL;
    int bSwing = -1;
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    TEST_ASSERT_EQUAL_PTR(COG, pTarget);
    TEST_ASSERT_EQUAL_INT(1, bSwing);

    sithWeapon_SetQuickWhipEnabled(0);
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    sithWeapon_SetQuickWhipEnabled(J3D_QOL_VALUE(1, 0));

    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_WHIP;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;

    PLAYER->thingInfo.actorInfo.bControlsDisabled = 1;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    PLAYER->thingInfo.actorInfo.bControlsDisabled = 0;

    PLAYER->moveStatus = SITHPLAYERMOVE_FALLING;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;

    sithPlayerControls_g_bCutsceneMode = 1;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    sithPlayerControls_g_bCutsceneMode = 0;

    PLAYER->flags |= SITH_TF_DYING;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    PLAYER->flags &= ~SITH_TF_DYING;

    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].amount = 0.0f;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].amount = 1.0f;

    // Altered: away from a whip-aim point there is no target, but the quick whip binding still
    // works and fires the whip normally. Only the prompt and the whip's select key need a target.
    PLAYER->attach.flags = 0;
    pTarget = COG;
    bSwing = 1;
    TEST_ASSERT_EQUAL_INT(1, sithWeapon_CanQuickWhip(PLAYER, &pTarget, &bSwing));
    TEST_ASSERT_NULL(pTarget);
    TEST_ASSERT_EQUAL_INT(0, bSwing);

    sithInteractionTest_sector.pFirstThingInSector = NULL;
    sithInteractionTest_KeepOnlySurface(SITH_SURFACE_COLLISION);
    SithPlayerInteraction interaction;
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
}

TEST(sithInteraction, QuickWhipSwitchDefaultsAndRoundTrips)
{
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), sithWeapon_IsQuickWhipEnabled());

    sithWeapon_SetQuickWhipEnabled(0);
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_IsQuickWhipEnabled());

    sithWeapon_SetQuickWhipEnabled(1);
    TEST_ASSERT_EQUAL_INT(J3D_QOL_VALUE(1, 0), sithWeapon_IsQuickWhipEnabled());
}

// Added: the press takes the whip in hand on the same tick, with no selection pending. The fixture
// cannot start the real swing, so the target deadline restores the empty hands.
TEST(sithInteraction, QuickWhipPressIsInstantThenDeadlineRestoresEmptyHands)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipScene();
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP,
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_UNKNOWN_200));

    sithControl_RegisterKeyFunction(SITHCONTROL_QUICKWHIP);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, sithInteractionTest_player.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);

    // No target move starts in the fixture, so the target wait ends and the empty hands return.
    sithTime_g_secGameTime += 3.0;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithInteractionTest_player.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
}

// Added: the restore waits for the whole whip move. The fixture cannot start the real swing, so
// the move status is set by hand; this still proves the state machine does not restore until the
// whip move is over.
TEST(sithInteraction, QuickWhipRestoresAfterTheWhipMoveEnds)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipScene();
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP,
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_UNKNOWN_200));

    sithControl_RegisterKeyFunction(SITHCONTROL_QUICKWHIP);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    PLAYER->moveStatus = SITHPLAYERMOVE_WHIPSWINGING;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);

    PLAYER->moveStatus = SITHPLAYERMOVE_STILL;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
}

// Added: the quick whip binding without a target takes the whip in hand and fires it on the same
// tick, then only restores the pistol once the attack's fire wait is over, both without a mount
// wait.
TEST(sithInteraction, QuickWhipPadWithoutTargetFiresThenRestoresThePistol)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_PISTOL);
    PLAYER->thingInfo.actorInfo.weaponInfo.secAimWaitEndTime = (float)sithTime_g_secGameTime;
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitTime = 0.2f;

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);

    // The pistol is out and the whip is current as the press returns.
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, sithInteractionTest_player.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);

    // The attack is still running: no restore while the fire wait is in the future.
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    // Once the fire wait is over the pistol is current again, without a mount wait.
    sithTime_g_secGameTime += 0.3;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithInteractionTest_player.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_IsMountingWeapon(PLAYER));

    // The normal weapon update finds nothing left to change.
    sithWeapon_UpdateActorWeapon(PLAYER);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
}

// Added: one press is a single attack. The fire key is not held, so the engine's one-shot release
// tears the attack down instead of repeating it, and the restore happens at the attack's fire wait
// and never later than one normal crack.
TEST(sithInteraction, QuickWhipFiresOnceAndRestoresAfterTheFireWait)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_PISTOL);
    PLAYER->thingInfo.actorInfo.weaponInfo.secAimWaitEndTime = (float)sithTime_g_secGameTime;
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitTime = 0.0f;

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    // A tap: the attack continues after the key is released, but a new press is needed to fire again.
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 0.0f);

    // The whip script's FIRE sets the fire wait for this one shot.
    const double pressTime = sithTime_g_secGameTime;
    const float fireWait = 1.25f;
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitEndTime = (float)pressTime + fireWait;
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitTime = fireWait;

    sithTime_g_secGameTime = pressTime + 0.1;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    sithTime_g_secGameTime = pressTime + fireWait + 0.033;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.033f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_TRUE(sithTime_g_secGameTime - pressTime <= (double)fireWait + 0.033 + 1.0e-4);

    // No second attack and no second fire: later ticks leave the pistol alone.
    for ( int i = 0; i < 5; ++i )
    {
        sithTime_g_secGameTime += 0.033;
        TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.033f));
        TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
        TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED,
            PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
        TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED,
            PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
    }
}

// Added: with empty hands before the press, the quick whip puts them away again afterwards.
TEST(sithInteraction, QuickWhipPadWithoutTargetRestoresEmptyHands)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_NO_WEAPON);
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitTime = 0.2f;

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    sithTime_g_secGameTime += 0.3;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithInteractionTest_player.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED,
        PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
}

// Added: a normal whip select (keyboard 1 without a target) keeps the usual selection state and
// mount wait; only the quick whip binding mounts instantly.
TEST(sithInteraction, NormalWhipSelectKeepsItsMountWait)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_NO_WEAPON);

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_WSELECT1, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_WSELECT1, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    // The whip script sets its mount wait when it handles the selection; the fixture cannot, so
    // set it here and prove the mount still waits like the normal select.
    sithWeapon_SetMountWait(5.0f);
    sithWeapon_UpdateActorWeapon(PLAYER);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    sithTime_g_secGameTime += 6.0;
    sithWeapon_UpdateActorWeapon(PLAYER);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
}

// Added: after a quick whip, the ordinary weapon selection still works with its usual waits.
TEST(sithInteraction, NormalWeaponChangeWorksAfterAQuickWhip)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_PISTOL);
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitTime = 0.2f;

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    sithTime_g_secGameTime += 0.3;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    // Now a normal key-1 select, with the usual mount wait.
    sithControl_ClearKeyOverrides();
    sithControl_SetKeyOverride(SITHCONTROL_WSELECT1, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);

    // The whip script sets its mount wait when it handles the selection.
    sithWeapon_SetMountWait(5.0f);

    sithWeapon_UpdateActorWeapon(PLAYER);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);

    sithTime_g_secGameTime += 6.0;
    sithWeapon_UpdateActorWeapon(PLAYER);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
}

// Added: the whip's own select key keeps its old meaning. Without a target it only selects the
// whip; it does not arm the quick whip follow-up.
TEST(sithInteraction, QuickWhipKeyboardWithoutTargetOnlySelectsTheWhip)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_PISTOL);

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_WSELECT1, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_WSELECT1, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);

    sithInteractionTest_CompleteWhipDraw();

    // A plain select stays on the whip: no fire and no restore.
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONDESELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.deselectedWeaponID);
}

// Fixed: deselecting the whip on restore must not become the last weapon, or the weapon toggle
// draws the whip from empty hands.
TEST(sithInteraction, QuickWhipRestoreKeepsTheLastWeaponWithEmptyHands)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_NO_WEAPON);
    // The real whip is a player weapon; the fixture scene only marks it as a weapon.
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP, SITHINVENTORY_TYPE_PLAYERWEAPON);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitTime = 0.2f;

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithWeapon_GetLastWeapon());

    sithTime_g_secGameTime += 0.3;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, sithInteractionTest_player.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithWeapon_GetLastWeapon());
}

// Fixed: holding a weapon through a quick whip keeps that weapon as the last weapon.
TEST(sithInteraction, QuickWhipRestoreKeepsTheHeldWeaponAsLast)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_PISTOL);
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP, SITHINVENTORY_TYPE_PLAYERWEAPON);
    sithWeapon_SetLastWeapon(SITHWEAPON_PISTOL);
    PLAYER->thingInfo.actorInfo.weaponInfo.secActivationWaitTime = 0.2f;

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);

    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithWeapon_GetLastWeapon());

    sithTime_g_secGameTime += 0.3;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithInteractionTest_player.curWeaponID);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_PISTOL, sithWeapon_GetLastWeapon());
}

// Added: the quick whip binding does nothing when the option is off, the whip is missing, or the
// player cannot use a weapon.
TEST(sithInteraction, QuickWhipPadDoesNothingWhenUnavailable)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    sithInteractionTest_SetUpQuickWhipAnywhereScene(SITHWEAPON_PISTOL);

    sithInteractionTest_RegisterWeaponKeys();
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 0, 0.0f);
    sithControl_SetKeyOverride(SITHCONTROL_QUICKWHIP, 1, 1.0f);

    sithWeapon_SetQuickWhipEnabled(0);
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    sithWeapon_SetQuickWhipEnabled(J3D_QOL_VALUE(1, 0));

    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].amount = 0.0f;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
    sithInteractionTest_player.aItems[SITHWEAPON_WHIP].amount = 1.0f;

    sithPlayerControls_g_bCutsceneMode = 1;
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED, PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID);
}

// Added: a jeep at the origin with its forward axis on +y and its left side toward -x, and a
// matching jeepplayer as a second local player. The surface loses its COG link so only the jeep
// answers the Activate query, which is the case the prompt must not turn into Use.
static void sithInteractionTest_SetUpJeepScene(const rdVector3* pPlayerPos,
    const rdVector3* pPlayerLvec)
{
    sithInteractionTest_surface.flags = SITH_SURFACE_COLLISION;
    sithInteractionTest_sector.pFirstThingInSector = VEHICLE;

    const rdVector3 jeepPos = { 0.0f, 0.0f, 0.0f };
    sithInteractionTest_InitThing(VEHICLE, 4, SITH_THING_COG, &jeepPos);
    VEHICLE->flags        = SITH_TF_COGLINKED;
    VEHICLE->pCog         = &sithInteractionTest_cog;
    VEHICLE->collide.size = 0.15f;
    VEHICLE->orient.lvec  = (rdVector3){ 0.0f, 1.0f, 0.0f };
    VEHICLE->orient.rvec  = (rdVector3){ 1.0f, 0.0f, 0.0f };
    VEHICLE->orient.uvec  = (rdVector3){ 0.0f, 0.0f, 1.0f };
    STD_STRCPY(VEHICLE->aName, "jeep");
    VEHICLE->pNextThingInSector = NULL;

    sithInteractionTest_InitThing(VEHICLEPLAYER, 5, SITH_THING_PLAYER, &jeepPos);
    STD_STRCPY(VEHICLEPLAYER->aName, "jeepplayer");
    VEHICLEPLAYER->pNextThingInSector = NULL;

    sithPlayer_g_numPlayers         = 2;
    sithPlayer_g_aPlayers[0].pThing = PLAYER;
    sithPlayer_g_aPlayers[1].pThing = VEHICLEPLAYER;

    // Added: the earlier quick-whip cases leave a weapon mount wait behind; start the player's
    // weapon state clean so the boarding readiness check sees empty hands.
    sithWeapon_InitalizeActorWeapon(PLAYER);

    PLAYER->pos          = *pPlayerPos;
    PLAYER->orient.lvec  = *pPlayerLvec;
    PLAYER->moveStatus   = SITHPLAYERMOVE_STILL;
    PLAYER->attach.flags = 0;
    PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_NO_WEAPON;
    sithInteractionTest_player.curWeaponID             = SITHWEAPON_NO_WEAPON;
}

TEST(sithInteraction, JeepFromTheLeftFacingItShowsDrive)
{
    const rdVector3 playerPos  = { -0.05f, 0.0f, 0.0f };
    const rdVector3 playerLvec = { 1.0f, 0.0f, 0.0f };
    sithInteractionTest_SetUpJeepScene(&playerPos, &playerLvec);

    TEST_ASSERT_EQUAL_INT(1, sithPlayerControls_CanBoardVehicle(PLAYER));

    SithPlayerInteraction interaction;
    TEST_ASSERT_TRUE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_DRIVE, interaction.kind);
    TEST_ASSERT_EQUAL_INT(SITHCONTROL_ACT2, interaction.control);
    TEST_ASSERT_EQUAL_PTR(VEHICLE, interaction.pThing);
}

TEST(sithInteraction, JeepFromBehindFacingAlongItShowsNoPrompt)
{
    const rdVector3 playerPos  = { 0.0f, -0.05f, 0.0f };
    const rdVector3 playerLvec = { 0.0f, 1.0f, 0.0f };
    sithInteractionTest_SetUpJeepScene(&playerPos, &playerLvec);

    // The Activate ray still reaches the jeep, but boarding cannot start from behind.
    SithPlayerActionsTarget target;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_PTR(VEHICLE, target.pThing);
    TEST_ASSERT_EQUAL_INT(0, sithPlayerControls_CanBoardVehicle(PLAYER));

    SithPlayerInteraction interaction;
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_NONE, interaction.kind);
}

TEST(sithInteraction, JeepSideOutsideTheAlongRangeShowsNoPrompt)
{
    const rdVector3 playerPos  = { -0.05f, 0.12f, 0.0f };
    const rdVector3 playerLvec = { 1.0f, 0.0f, 0.0f };
    sithInteractionTest_SetUpJeepScene(&playerPos, &playerLvec);

    // On the door side but too far forward: the Activate ray reaches the jeep, boarding does not.
    SithPlayerActionsTarget target;
    TEST_ASSERT_TRUE(sithPlayerActions_QueryActivateTarget(PLAYER, &target));
    TEST_ASSERT_EQUAL_PTR(VEHICLE, target.pThing);
    TEST_ASSERT_EQUAL_INT(0, sithPlayerControls_CanBoardVehicle(PLAYER));

    SithPlayerInteraction interaction;
    TEST_ASSERT_FALSE(sithPlayerControls_QueryInteraction(PLAYER, &interaction));
    TEST_ASSERT_EQUAL_INT(SITHPLAYERINTERACTION_NONE, interaction.kind);
}

// Added: a select press queued by the weapon wheel for the whip only selects it, even at a whip
// target where the real select key (keyboard 1) still quick-whips.
TEST(sithInteraction, QueuedWhipSelectKeyOnlySelectsTheWhipWithATargetInReach)
{
#ifndef J3D_QOL_IMPROVEMENTS
    TEST_IGNORE_MESSAGE("quick whip is always off in a non-QOL build");
#endif

    tHostServices* pSavedStdHS = std_g_pHS;
    std_g_pHS = &sithInteractionTest_hostServices;

    TEST_ASSERT_EQUAL_INT(0, sithControl_Startup(0));
    TEST_ASSERT_EQUAL_INT(1, sithControl_Open());

    // A queued whip select at a whip target: it selects the whip and does not quick-whip it.
    sithInteractionTest_SetUpQuickWhipScene();
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP,
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_UNKNOWN_200));
    sithControl_QueueKeyPress(SITHCONTROL_WSELECT1);
    sithControl_ReadControls();
    TEST_ASSERT_TRUE(sithControl_IsKeyPressQueued(SITHCONTROL_WSELECT1));
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    const int queuedCurWeapon =
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID;
    const int queuedSelectedWeapon =
        PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID;
    const int queuedPlayerWeapon = sithInteractionTest_player.curWeaponID;
    sithControl_FinishRead();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_WSELECT1));

    // The real keyboard key at the same target still quick-whips: the whip is in hand at once.
    sithInteractionTest_SetUpQuickWhipScene();
    sithInventory_SetInventoryFlags(PLAYER, SITHWEAPON_WHIP,
        (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_WEAPON | SITHINVENTORY_TYPE_UNKNOWN_200));
    sithControl_ClearKeyOverrides();
    sithControl_BindControl(SITHCONTROL_WSELECT1, STDKEY_1, (SithControlBindFlag)0);
    TEST_ASSERT_TRUE(stdControl_QueueKeyEvent(STDKEY_1, 1));
    sithControl_ReadControls();
    TEST_ASSERT_FALSE(sithControl_IsKeyPressQueued(SITHCONTROL_WSELECT1));
    TEST_ASSERT_EQUAL_INT(0, sithWeapon_ProcessWeaponControls(PLAYER, 0.1f));
    const int realCurWeapon =
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID;
    const int realSelectedWeapon =
        PLAYER->thingInfo.actorInfo.weaponInfo.selectedWeaponID;

    sithControl_FinishRead();
    sithControl_ClearKeyOverrides();
    sithControl_Close();
    sithControl_Shutdown();
    std_g_pHS = pSavedStdHS;

    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, queuedCurWeapon);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NO_WEAPON, queuedPlayerWeapon);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, queuedSelectedWeapon);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_WHIP, realCurWeapon);
    TEST_ASSERT_EQUAL_INT(SITHWEAPON_NOWEAPONSELECTED, realSelectedWeapon);
}

TEST_GROUP_RUNNER(sithInteraction)
{
    RUN_TEST_CASE(sithInteraction, QueryAndActivateAgreeOnCogSurface);
    RUN_TEST_CASE(sithInteraction, QueryAndActivateAgreeOnCogThing);
    RUN_TEST_CASE(sithInteraction, MovableThingHasNoPromptAndNoActivation);
    RUN_TEST_CASE(sithInteraction, DrawnWeaponHasNoPromptAndNoActivation);
    RUN_TEST_CASE(sithInteraction, AiDoesNotActivatePlayerThings);
    RUN_TEST_CASE(sithInteraction, RepeatGuardHidesThePromptAndThePress);
    RUN_TEST_CASE(sithInteraction, StandingQueryPicksTheItemThePressWouldFind);
    RUN_TEST_CASE(sithInteraction, StandingQueryPicksAFloorItem);
    RUN_TEST_CASE(sithInteraction, CogWithoutActivateHandlerHidesUse);
    RUN_TEST_CASE(sithInteraction, ThingWithoutActivateHandlerHidesUse);
    RUN_TEST_CASE(sithInteraction, ThingLinkedCogWithActivateHandlerShowsUse);
    RUN_TEST_CASE(sithInteraction, ItemWithoutActivateHandlerHidesPickUp);
    RUN_TEST_CASE(sithInteraction, ReadOnlySearchLeavesTheThingOrientationTranslation);
    RUN_TEST_CASE(sithInteraction, QueryLeavesTheCollisionScratchUnchanged);
    RUN_TEST_CASE(sithInteraction, QueryDoesNotStartTheRepeatGuard);
    RUN_TEST_CASE(sithInteraction, StandingQueryShowsPushAndPull);
    RUN_TEST_CASE(sithInteraction, StandingQueryShowsPushOnlyWhenPullIsTooHigh);
    RUN_TEST_CASE(sithInteraction, StandingQueryShowsPullOnlyWhenPushIsBlocked);
    RUN_TEST_CASE(sithInteraction, JumpQueryShowsClimbOn1mLikeThePress);
    RUN_TEST_CASE(sithInteraction, JumpQueryShowsClimbWallMount);
    RUN_TEST_CASE(sithInteraction, ClimbIdleQueryShowsPullUpWithActivate);
    RUN_TEST_CASE(sithInteraction, HangingQueryShowsPullUpWithForward);
    RUN_TEST_CASE(sithInteraction, WaterSurfaceQueryShowsLedgePullUpWithJump);
    RUN_TEST_CASE(sithInteraction, PushPullClimbQueriesLeaveTheCollisionScratchUnchanged);
    RUN_TEST_CASE(sithInteraction, WhipSwingQueryShowsSwingWithActivate);
    RUN_TEST_CASE(sithInteraction, WhipClimbQueryShowsClimbWithActivate);
    RUN_TEST_CASE(sithInteraction, WhipSwingTargetFlaggedClimbGetsNoPrompt);
    RUN_TEST_CASE(sithInteraction, NoWhipDrawnGetsNoWhipPrompt);
    RUN_TEST_CASE(sithInteraction, QuickWhipQueryShowsSwingAndClimbWithItsBinding);
    RUN_TEST_CASE(sithInteraction, WhipQueryRejectsDisabledControlsAndMoveStatusAboveRunning);
    RUN_TEST_CASE(sithInteraction, WhipQueryChangesNoState);
    RUN_TEST_CASE(sithInteraction, WhipSearchSetsTheSwingTarget);
    RUN_TEST_CASE(sithInteraction, WhipSearchSetsTheClimbTarget);
    RUN_TEST_CASE(sithInteraction, WhipClimbSearchRejectsATargetTooLow);
    RUN_TEST_CASE(sithInteraction, WhipSearchFindsNothingWithoutATarget);
    RUN_TEST_CASE(sithInteraction, QuickWhipQueryPicksTheSwingTargetAndChangesNoState);
    RUN_TEST_CASE(sithInteraction, QuickWhipQueryPicksAClimbTarget);
    RUN_TEST_CASE(sithInteraction, QuickWhipQueryRejectsAClimbTargetTooLow);
    RUN_TEST_CASE(sithInteraction, CanQuickWhipAcceptsAWhipAimScene);
    RUN_TEST_CASE(sithInteraction, CanQuickWhipRejectsEachUnavailableCondition);
    RUN_TEST_CASE(sithInteraction, QuickWhipSwitchDefaultsAndRoundTrips);
    RUN_TEST_CASE(sithInteraction, QuickWhipPressIsInstantThenDeadlineRestoresEmptyHands);
    RUN_TEST_CASE(sithInteraction, QuickWhipRestoresAfterTheWhipMoveEnds);
    RUN_TEST_CASE(sithInteraction, QuickWhipPadWithoutTargetFiresThenRestoresThePistol);
    RUN_TEST_CASE(sithInteraction, QuickWhipFiresOnceAndRestoresAfterTheFireWait);
    RUN_TEST_CASE(sithInteraction, QuickWhipPadWithoutTargetRestoresEmptyHands);
    RUN_TEST_CASE(sithInteraction, NormalWhipSelectKeepsItsMountWait);
    RUN_TEST_CASE(sithInteraction, NormalWeaponChangeWorksAfterAQuickWhip);
    RUN_TEST_CASE(sithInteraction, QuickWhipKeyboardWithoutTargetOnlySelectsTheWhip);
    RUN_TEST_CASE(sithInteraction, QueuedWhipSelectKeyOnlySelectsTheWhipWithATargetInReach);
    RUN_TEST_CASE(sithInteraction, QuickWhipPadDoesNothingWhenUnavailable);
    RUN_TEST_CASE(sithInteraction, QuickWhipRestoreKeepsTheLastWeaponWithEmptyHands);
    RUN_TEST_CASE(sithInteraction, QuickWhipRestoreKeepsTheHeldWeaponAsLast);
    RUN_TEST_CASE(sithInteraction, JeepFromTheLeftFacingItShowsDrive);
    RUN_TEST_CASE(sithInteraction, JeepFromBehindFacingAlongItShowsNoPrompt);
    RUN_TEST_CASE(sithInteraction, JeepSideOutsideTheAlongRangeShowsNoPrompt);
}
