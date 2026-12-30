// Added: the healing page's real use path: a release on the page queues the item and the next
// simulation tick sends its USER0 message; a request is dropped on death, cutscene, focus loss,
// reset and when the item is gone by the tick. The real player controls, health choice,
// quick-select and inventory run with only the COG send renamed to a recorder.
#include <unity_fixture.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <rdroid/Main/rdroid.h>

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponSlotsGame.h>
#include <Jones3D/Display/JonesWeaponWheel.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <sith/Cog/sithCog.h>
#include <sith/Devices/sithControl.h>
#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Main/sithMain.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWeapon.h>

#include <std/General/std.h>

TEST_GROUP(JonesHealthChoiceGamePath);

#define PLAYER     (&JonesHealthChoiceGamePathTest_playerThing)
#define PLAYERDATA (&JonesHealthChoiceGamePathTest_player)

static tHostServices JonesHealthChoiceGamePathTest_hostServices;
static SithThing JonesHealthChoiceGamePathTest_playerThing;
static SithPlayer JonesHealthChoiceGamePathTest_player;
static SithCog JonesHealthChoiceGamePathTest_dummyCog;
static int JonesHealthChoiceGamePathTest_numMessages;
static int JonesHealthChoiceGamePathTest_lastSenderIdx;
static SithCogMsgType JonesHealthChoiceGamePathTest_lastMessageType;

static JonesWeaponWheelState JonesHealthChoiceGamePathTest_wheelState;
static bool JonesHealthChoiceGamePathTest_bOpenedByPad;
static bool JonesHealthChoiceGamePathTest_bHealthHeld;
static bool JonesHealthChoiceGamePathTest_bFocused;

int JonesConsole_g_bVisible;
int jonesCog_g_bShowHealthHUD = 1;

static int J3DAPI JonesHealthChoiceGamePathTest_Print(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static void J3DAPI JonesHealthChoiceGamePathTest_Assert(const char* pCondition,
    const char* pFile, int line)
{
    (void)pCondition;
    (void)pFile;
    (void)line;
    abort();
}

static void* J3DAPI JonesHealthChoiceGamePathTest_Malloc(size_t size)
{
    return malloc(size ? size : 1u);
}

static void J3DAPI JonesHealthChoiceGamePathTest_Free(void* pMemory)
{
    free(pMemory);
}

// The seam in sithPlayerControls.c renames its sithCog_SendMessage call to this recorder.
void J3DAPI JonesHealthChoiceGamePathTest_SendMessage(SithCog* pCog,
    SithCogMsgType messageType, SithCogSymbolRefType senderType, int senderIdx,
    SithCogSymbolRefType srcType, int srcIdx, int linkId)
{
    (void)pCog;
    (void)senderType;
    (void)srcType;
    (void)srcIdx;
    (void)linkId;

    ++JonesHealthChoiceGamePathTest_numMessages;
    JonesHealthChoiceGamePathTest_lastSenderIdx  = senderIdx;
    JonesHealthChoiceGamePathTest_lastMessageType = messageType;
}

bool JonesWeaponSlotsGame_IsActive(void)
{
    return true;
}

const JonesWeaponWheelState* JonesWeaponWheelGame_GetState(void)
{
    return &JonesHealthChoiceGamePathTest_wheelState;
}

bool JonesWeaponWheelGame_IsHealthKeyActive(void)
{
    return false;
}

bool JonesWeaponWheelGame_IsOpenedByPad(void)
{
    return JonesHealthChoiceGamePathTest_bOpenedByPad;
}

void JonesWeaponSlotsInput_Read(JonesWeaponSlotsInput* pOut)
{
    pOut->bLeftHeld    = false;
    pOut->bRightHeld   = false;
    pOut->bHealthHeld  = JonesHealthChoiceGamePathTest_bHealthHeld;
    pOut->bLighterHeld = false;
    pOut->bFocused     = JonesHealthChoiceGamePathTest_bFocused;
}

bool JonesHud_IsOverlaySuppressedByMenu(void)
{
    return false;
}

static void JonesHealthChoiceGamePathTest_SetHealthItems(void)
{
    for ( size_t i = 0u; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        const int itemId = sithHealthChoice_aItems[i];
        sithInventory_g_aTypes[itemId].flags =
            (SithInventoryTypeFlag)(SITHINVENTORY_TYPE_REGISTERED | SITHINVENTORY_TYPE_ITEM);
        sithInventory_g_aTypes[itemId].pCog = &JonesHealthChoiceGamePathTest_dummyCog;
        PLAYERDATA->aItems[itemId].amount = 1.0f;
        PLAYERDATA->aItems[itemId].status = SITHINVENTORY_ITEM_AVAILABLE;
    }
}

static void JonesHealthChoiceGamePathTest_ResetState(void)
{
    memset(PLAYER, 0, sizeof(*PLAYER));
    memset(PLAYERDATA, 0, sizeof(*PLAYERDATA));
    memset(&JonesHealthChoiceGamePathTest_dummyCog, 0,
        sizeof(JonesHealthChoiceGamePathTest_dummyCog));
    memset(&JonesHealthChoiceGamePathTest_wheelState, 0,
        sizeof(JonesHealthChoiceGamePathTest_wheelState));
    JonesHealthChoiceGamePathTest_wheelState.pointedPlace = -1;

    sithInventory_ResetGlobals();
    sithWeapon_ResetGlobals();
    sithControl_ResetGlobals();
    sithPlayerControls_Reset();
    sithHealthChoice_Reset();
    sithHealthChoice_SetActive(false);
    JonesHealthChoiceGame_Reset();

    PLAYER->type = SITH_THING_PLAYER;
    PLAYER->thingInfo.actorInfo.pPlayer = PLAYERDATA;
    sithWeapon_InitalizeActorWeapon(PLAYER);
    PLAYERDATA->curWeaponID = SITHWEAPON_NO_WEAPON;
    sithPlayer_g_pLocalPlayerThing = PLAYER;
    sithPlayerControls_g_bCutsceneMode = 0;
    sithTime_g_bPaused = 0;
    JonesConsole_g_bVisible    = 0;
    jonesCog_g_bShowHealthHUD  = 1;

    sithControl_RegisterKeyFunction(SITHCONTROL_MAP);
    sithControl_RegisterKeyFunction(SITHCONTROL_INCREASE);
    sithControl_RegisterKeyFunction(SITHCONTROL_DECREASE);
    sithControl_RegisterKeyFunction(SITHCONTROL_HEALTH);
    sithControl_ClearKeyOverrides();

    JonesHealthChoiceGamePathTest_bOpenedByPad = false;
    JonesHealthChoiceGamePathTest_bHealthHeld  = false;
    JonesHealthChoiceGamePathTest_bFocused     = true;
    JonesHealthChoiceGamePathTest_numMessages  = 0;
    JonesHealthChoiceGamePathTest_lastSenderIdx = -1;
    JonesHealthChoiceGamePathTest_lastMessageType = (SithCogMsgType)0;

    JonesHealthChoiceGamePathTest_SetHealthItems();
}

static void JonesHealthChoiceGamePathTest_Step(void)
{
    JonesHealthChoiceGame_UpdateFrame();
}

static void JonesHealthChoiceGamePathTest_OpenPageAndPoint(int place)
{
    JonesHealthChoiceGamePathTest_bOpenedByPad = true;
    JonesHealthChoiceGamePathTest_wheelState.bOpen = true;
    JonesHealthChoiceGamePathTest_Step(); // wheel open on the weapon page

    JonesHealthChoiceGamePathTest_bHealthHeld = true;
    JonesHealthChoiceGamePathTest_Step(); // opens the healing page
    JonesHealthChoiceGamePathTest_bHealthHeld = false;
    JonesHealthChoiceGamePathTest_Step();
#ifdef J3D_QOL_IMPROVEMENTS
    TEST_ASSERT_TRUE(JonesHealthChoiceGame_IsPageShown());
#endif

    const float degrees = (float)place * 72.0f;
    const float radians = degrees * 3.14159265358979323846f / 180.0f;
    JonesHealthChoiceGame_OfferWheelFrame(sinf(radians), cosf(radians), false);
    JonesHealthChoiceGamePathTest_Step();
}

static void JonesHealthChoiceGamePathTest_ReleaseOnPage(void)
{
    JonesHealthChoiceGamePathTest_wheelState.bOpen = false;
    JonesHealthChoiceGamePathTest_bOpenedByPad = false;
    JonesHealthChoiceGame_OfferWheelFrame(0.0f, 0.0f, true);
    JonesHealthChoiceGamePathTest_Step();
    TEST_ASSERT_FALSE(JonesHealthChoiceGame_IsPageShown());
}

static void JonesHealthChoiceGamePathTest_Tick(void)
{
    sithPlayerControls_Reset();
    sithControl_ClearKeyOverrides();
    JonesHealthChoiceGamePathTest_numMessages   = 0;
    JonesHealthChoiceGamePathTest_lastSenderIdx = -1;
    JonesHealthChoiceGamePathTest_lastMessageType = (SithCogMsgType)0;
    sithPlayerControls_ProcessHUDControlsForTest(PLAYER, 0.0f);
}

TEST_SETUP(JonesHealthChoiceGamePath)
{
    memset(&JonesHealthChoiceGamePathTest_hostServices, 0,
        sizeof(JonesHealthChoiceGamePathTest_hostServices));
    JonesHealthChoiceGamePathTest_hostServices.pAssert = JonesHealthChoiceGamePathTest_Assert;
    JonesHealthChoiceGamePathTest_hostServices.pStatusPrint =
        JonesHealthChoiceGamePathTest_Print;
    JonesHealthChoiceGamePathTest_hostServices.pMessagePrint =
        JonesHealthChoiceGamePathTest_Print;
    JonesHealthChoiceGamePathTest_hostServices.pWarningPrint =
        JonesHealthChoiceGamePathTest_Print;
    JonesHealthChoiceGamePathTest_hostServices.pErrorPrint =
        JonesHealthChoiceGamePathTest_Print;
    JonesHealthChoiceGamePathTest_hostServices.pDebugPrint =
        JonesHealthChoiceGamePathTest_Print;
    JonesHealthChoiceGamePathTest_hostServices.pMalloc = JonesHealthChoiceGamePathTest_Malloc;
    JonesHealthChoiceGamePathTest_hostServices.pFree   = JonesHealthChoiceGamePathTest_Free;
    sith_g_pHS   = &JonesHealthChoiceGamePathTest_hostServices;
    std_g_pHS    = &JonesHealthChoiceGamePathTest_hostServices;
    rdroid_g_pHS = &JonesHealthChoiceGamePathTest_hostServices;

    JonesHealthChoiceGamePathTest_ResetState();
}

TEST_TEAR_DOWN(JonesHealthChoiceGamePath)
{
    JonesHealthChoiceGame_Reset();
    sithPlayer_g_pLocalPlayerThing = NULL;
    sith_g_pHS   = NULL;
    std_g_pHS    = NULL;
    rdroid_g_pHS = NULL;
}

#ifdef J3D_QOL_IMPROVEMENTS

TEST(JonesHealthChoiceGamePath, ReleaseOnPageQueuesTheItemUsedInTheNextTick)
{
    JonesHealthChoiceGamePathTest_OpenPageAndPoint(1); // 49 small health pack
    JonesHealthChoiceGamePathTest_ReleaseOnPage();

    JonesHealthChoiceGamePathTest_Tick();
    TEST_ASSERT_EQUAL_INT(1, JonesHealthChoiceGamePathTest_numMessages);
    TEST_ASSERT_EQUAL_INT(SITHCOG_MSG_USER0,
        JonesHealthChoiceGamePathTest_lastMessageType);
    TEST_ASSERT_EQUAL_INT(49, JonesHealthChoiceGamePathTest_lastSenderIdx);

    // The request is one-shot: the next tick sends nothing.
    JonesHealthChoiceGamePathTest_Tick();
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGamePathTest_numMessages);
}

TEST(JonesHealthChoiceGamePath, RequestIsDroppedOnDeathCutsceneFocusLossAndReset)
{
    for ( int reason = 0; reason < 4; ++reason )
    {
        JonesHealthChoiceGamePathTest_ResetState();
        JonesHealthChoiceGamePathTest_OpenPageAndPoint(2); // 38 big herbs
        JonesHealthChoiceGamePathTest_ReleaseOnPage();

        if ( reason == 0 )
        {
            PLAYER->flags |= SITH_TF_DYING;
        }
        else if ( reason == 1 )
        {
            sithPlayerControls_g_bCutsceneMode = 1;
        }
        else if ( reason == 2 )
        {
            JonesHealthChoiceGamePathTest_bFocused = false;
        }
        else
        {
            JonesHealthChoiceGame_Reset();
        }
        if ( reason != 3 )
        {
            JonesHealthChoiceGamePathTest_Step();
        }
        TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

        JonesHealthChoiceGamePathTest_Tick();
        TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGamePathTest_numMessages);
    }
}

TEST(JonesHealthChoiceGamePath, RequestIsDroppedWhenTheItemIsGoneByTheTick)
{
    JonesHealthChoiceGamePathTest_OpenPageAndPoint(1); // 49 small health pack
    JonesHealthChoiceGamePathTest_ReleaseOnPage();

    // The item is used up before the next simulation tick.
    PLAYERDATA->aItems[49].amount = 0.0f;
    JonesHealthChoiceGamePathTest_Tick();
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGamePathTest_numMessages);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());

    // Restoring it later does not resurrect the dropped request.
    PLAYERDATA->aItems[49].amount = 1.0f;
    JonesHealthChoiceGamePathTest_Tick();
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGamePathTest_numMessages);
}

#else

TEST(JonesHealthChoiceGamePath, NonQolBuildUsesNoRequest)
{
    JonesHealthChoiceGamePathTest_OpenPageAndPoint(1);
    JonesHealthChoiceGamePathTest_ReleaseOnPage();
    JonesHealthChoiceGamePathTest_Tick();
    TEST_ASSERT_EQUAL_INT(0, JonesHealthChoiceGamePathTest_numMessages);
    TEST_ASSERT_EQUAL_INT(0, sithHealthChoice_TakeUseRequest());
}

#endif

TEST_GROUP_RUNNER(JonesHealthChoiceGamePath)
{
#ifdef J3D_QOL_IMPROVEMENTS
    RUN_TEST_CASE(JonesHealthChoiceGamePath, ReleaseOnPageQueuesTheItemUsedInTheNextTick);
    RUN_TEST_CASE(JonesHealthChoiceGamePath,
        RequestIsDroppedOnDeathCutsceneFocusLossAndReset);
    RUN_TEST_CASE(JonesHealthChoiceGamePath, RequestIsDroppedWhenTheItemIsGoneByTheTick);
#else
    RUN_TEST_CASE(JonesHealthChoiceGamePath, NonQolBuildUsesNoRequest);
#endif
}

static void JonesHealthChoiceGamePathTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesHealthChoiceGamePath);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHealthChoiceGamePathTest_RunAllTests);
}
