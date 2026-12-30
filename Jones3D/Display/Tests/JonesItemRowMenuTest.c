// Added: the new inventory row's session: open, use, refusal, blocked sound, close fade, each
// close key, mouse wheel and click, keyboard and gamepad repeat timing and the stick release
// latch. The row and layout are compiled directly; the input reader, game fill and HUD actions
// are stubs this test records.
#include <unity_fixture.h>

#include <Jones3D/Display/JonesItemRowDeviceInput.h>
#include <Jones3D/Display/JonesItemRowMenu.h>
#include <Jones3D/Display/JonesItemRowLayout.h>

#include <sith/Devices/sithControl.h>

#include <std/General/std.h>
#include <std/General/stdUtil.h>

#include <math.h>
#include <string.h>

TEST_GROUP(JonesItemRowMenu);

static JonesItemRowDeviceInput JonesItemRowMenuTest_input;
static bool JonesItemRowMenuTest_bLeftHeld;
static bool JonesItemRowMenuTest_bRightHeld;
static bool JonesItemRowMenuTest_bLeftWasDown;
static bool JonesItemRowMenuTest_bRightWasDown;
static int   JonesItemRowMenuTest_menuIds[16];
static bool  JonesItemRowMenuTest_blocked[16];
static int   JonesItemRowMenuTest_numItems;
static int   JonesItemRowMenuTest_startSelected;

static bool  JonesItemRowMenuTest_pauseFadeEnabled;
static int   JonesItemRowMenuTest_numPauseFadeCalls;
static int   JonesItemRowMenuTest_numUseCalls;
static int   JonesItemRowMenuTest_lastUseMenu;
static int   JonesItemRowMenuTest_lastUseInventory;
static int   JonesItemRowMenuTest_numBlockedSounds;
static int   JonesItemRowMenuTest_numFinishClose;
static int   JonesItemRowMenuTest_numInputResets;
static int   JonesItemRowMenuTest_pointerFree;
static int   JonesItemRowMenuTest_numPointerFreeCalls;
static bool  JonesItemRowMenuTest_bModernKeyboard;
static bool  JonesItemRowMenuTest_bModernGamepad;

static int JonesItemRowMenuTest_Log(const char* pFormat, ...)
{
    (void)pFormat;
    return 0;
}

static tHostServices JonesItemRowMenuTest_hostServices;

void JonesItemRowDeviceInput_Read(JonesItemRowDeviceInput* pOut)
{
    const bool bLeftPressed = JonesItemRowMenuTest_input.bMouseLeftPressed
        || (JonesItemRowMenuTest_bLeftHeld && !JonesItemRowMenuTest_bLeftWasDown);
    const bool bRightPressed = JonesItemRowMenuTest_input.bMouseRightPressed
        || (JonesItemRowMenuTest_bRightHeld && !JonesItemRowMenuTest_bRightWasDown);
    JonesItemRowMenuTest_bLeftWasDown  = JonesItemRowMenuTest_bLeftHeld;
    JonesItemRowMenuTest_bRightWasDown = JonesItemRowMenuTest_bRightHeld;

    *pOut = JonesItemRowMenuTest_input;
    pOut->bMouseLeftPressed  = bLeftPressed;
    pOut->bMouseRightPressed = bRightPressed;
    JonesItemRowMenuTest_input.wheelSteps         = 0;
    JonesItemRowMenuTest_input.bMouseLeftPressed  = false;
    JonesItemRowMenuTest_input.bMouseRightPressed = false;
}

void JonesItemRowDeviceInput_Reset(void)
{
    ++JonesItemRowMenuTest_numInputResets;
    JonesItemRowMenuTest_bLeftWasDown  = JonesItemRowMenuTest_bLeftHeld;
    JonesItemRowMenuTest_bRightWasDown = JonesItemRowMenuTest_bRightHeld;
    JonesItemRowDeviceInput_SetPointerFree(false);
}

void JonesItemRowDeviceInput_SetPointerFree(bool bFree)
{
    JonesItemRowMenuTest_pointerFree = bFree ? 1 : 0;
    ++JonesItemRowMenuTest_numPointerFreeCalls;
}

bool J3DAPI sithControl_IsModernKeyboardStyle(void)
{
    return JonesItemRowMenuTest_bModernKeyboard;
}

bool J3DAPI sithControl_IsModernGamepadStyle(void)
{
    return JonesItemRowMenuTest_bModernGamepad;
}

void sithRender_SetPauseFadeEnabled(bool bEnabled)
{
    JonesItemRowMenuTest_pauseFadeEnabled = bEnabled;
    ++JonesItemRowMenuTest_numPauseFadeCalls;
}

void JonesHud_UseInventoryItem(int menuId, int inventoryID)
{
    ++JonesItemRowMenuTest_numUseCalls;
    JonesItemRowMenuTest_lastUseMenu      = menuId;
    JonesItemRowMenuTest_lastUseInventory = inventoryID;
}

void JonesHud_PlayBlockedItemSound(void)
{
    ++JonesItemRowMenuTest_numBlockedSounds;
}

void JonesHud_FinishInventoryClose(void)
{
    ++JonesItemRowMenuTest_numFinishClose;
}

void JonesItemRowGame_Fill(JonesItemRow* pRow, JonesItemRowHeader* pHeader)
{
    JonesItemRow_Clear(pRow);
    if ( pHeader )
    {
        memset(pHeader, 0, sizeof(*pHeader));
    }
    pRow->numItems = JonesItemRowMenuTest_numItems;
    for ( int i = 0; i < JonesItemRowMenuTest_numItems; ++i )
    {
        JonesItemRowItem* pItem = &pRow->aItems[i];
        pItem->menuId        = JonesItemRowMenuTest_menuIds[i];
        pItem->inventoryId   = 200 + JonesItemRowMenuTest_menuIds[i];
        pItem->pNameKey      = "KEY";
        pItem->count         = 0;
        pItem->bBlocked      = JonesItemRowMenuTest_blocked[i];
        pItem->bIsWeaponItem = false;
        pItem->bInHand       = false;
    }
    pRow->selectedIndex = JonesItemRowMenuTest_numItems > 0
        ? JonesItemRowMenuTest_startSelected : -1;
}

JonesItemRowResult JonesItemRowGame_Update(JonesItemRow* pRow,
    const JonesItemRowInput* pInput, JonesItemRowOutput* pOutput)
{
    return JonesItemRow_Update(pRow, pInput, pOutput);
}

static void JonesItemRowMenuTest_Prepare(int numItems)
{
    memset(&JonesItemRowMenuTest_input, 0, sizeof(JonesItemRowMenuTest_input));
    JonesItemRowMenuTest_input.bFocused     = true;
    JonesItemRowMenuTest_input.canvasWidth  = 640.0f;
    JonesItemRowMenuTest_input.canvasHeight = 480.0f;
    JonesItemRowMenuTest_input.msecNow      = 1000u;
    JonesItemRowMenuTest_numItems           = numItems;
    JonesItemRowMenuTest_startSelected      = 0;
    for ( int i = 0; i < 16; ++i )
    {
        JonesItemRowMenuTest_menuIds[i] = JONESHUD_MENU_INVITEM_ZIPPO + i;
        JonesItemRowMenuTest_blocked[i] = false;
    }
    JonesItemRowMenuTest_numPauseFadeCalls   = 0;
    JonesItemRowMenuTest_numUseCalls         = 0;
    JonesItemRowMenuTest_lastUseMenu         = -1;
    JonesItemRowMenuTest_lastUseInventory    = -1;
    JonesItemRowMenuTest_numBlockedSounds    = 0;
    JonesItemRowMenuTest_numFinishClose      = 0;
    JonesItemRowMenuTest_numInputResets      = 0;
    JonesItemRowMenuTest_pointerFree         = 0;
    JonesItemRowMenuTest_numPointerFreeCalls = 0;
    JonesItemRowMenuTest_bModernKeyboard     = true;
    JonesItemRowMenuTest_bModernGamepad      = true;
    JonesItemRowMenuTest_bLeftHeld           = false;
    JonesItemRowMenuTest_bRightHeld          = false;
    JonesItemRowMenuTest_bLeftWasDown        = false;
    JonesItemRowMenuTest_bRightWasDown       = false;
    JonesItemRowMenu_Reset();
}

static void JonesItemRowMenuTest_Step(uint32_t msecNow)
{
    JonesItemRowMenuTest_input.msecNow = msecNow;
    JonesItemRowMenu_UpdateFrame();
}

static void JonesItemRowMenuTest_FinishFade(void)
{
    const uint32_t start = JonesItemRowMenuTest_input.msecNow;
    JonesItemRowMenuTest_Step(start + JONESITEMROWMENU_CLOSE_FADE_MS - 1u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numFinishClose);
    JonesItemRowMenuTest_Step(start + JONESITEMROWMENU_CLOSE_FADE_MS);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numFinishClose);
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsActive());
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsOpen());
}

TEST_SETUP(JonesItemRowMenu)
{
    memset(&JonesItemRowMenuTest_hostServices, 0, sizeof(JonesItemRowMenuTest_hostServices));
    JonesItemRowMenuTest_hostServices.pDebugPrint = JonesItemRowMenuTest_Log;
    std_g_pHS = &JonesItemRowMenuTest_hostServices;
    JonesItemRowMenuTest_Prepare(5);
}

TEST_TEAR_DOWN(JonesItemRowMenu)
{
    JonesItemRowMenu_Reset();
}

TEST(JonesItemRowMenu, OpenFreesThePointerAndCloseFadesThenFinishes)
{
    JonesItemRowMenu_Open();
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsOpen());
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsActive());
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_pointerFree);
    TEST_ASSERT_EQUAL_INT(5, JonesItemRowMenu_GetRow()->numItems);

    // The inventory key requests a close from outside the input update.
    JonesItemRowMenu_RequestClose();
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
    JonesItemRowMenuTest_Step(1000u); // the fade's start is this frame's real time
    JonesItemRowMenuTest_Step(1149u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numFinishClose);
    JonesItemRowMenuTest_Step(1150u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numFinishClose);
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsActive());
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_pointerFree);
}

TEST(JonesItemRowMenu, PauseFadeIsOffForTheOpenRowAndBackOnWhenItCloses)
{
    JonesItemRowMenuTest_Prepare(3);
    TEST_ASSERT_TRUE(JonesItemRowMenuTest_pauseFadeEnabled);

    JonesItemRowMenu_Open();
    TEST_ASSERT_FALSE(JonesItemRowMenuTest_pauseFadeEnabled);

    JonesItemRowMenu_RequestClose();
    JonesItemRowMenuTest_Step(1000u);
    JonesItemRowMenuTest_Step(1149u);
    TEST_ASSERT_FALSE(JonesItemRowMenuTest_pauseFadeEnabled);
    JonesItemRowMenuTest_Step(1150u);
    TEST_ASSERT_TRUE(JonesItemRowMenuTest_pauseFadeEnabled);
}

TEST(JonesItemRowMenu, PauseFadeIsRestoredAfterUseEndsTheRow)
{
    JonesItemRowMenuTest_Prepare(3);
    JonesItemRowMenu_Open();
    TEST_ASSERT_FALSE(JonesItemRowMenuTest_pauseFadeEnabled);

    JonesItemRowMenuTest_input.bKeyUse = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numUseCalls);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
    TEST_ASSERT_FALSE(JonesItemRowMenuTest_pauseFadeEnabled);

    JonesItemRowMenuTest_input.bKeyUse = false;
    JonesItemRowMenuTest_FinishFade();
    TEST_ASSERT_TRUE(JonesItemRowMenuTest_pauseFadeEnabled);
}

TEST(JonesItemRowMenu, ResetRestoresThePauseFade)
{
    JonesItemRowMenuTest_Prepare(3);
    JonesItemRowMenu_Open();
    TEST_ASSERT_FALSE(JonesItemRowMenuTest_pauseFadeEnabled);

    JonesItemRowMenu_Reset();
    TEST_ASSERT_TRUE(JonesItemRowMenuTest_pauseFadeEnabled);
}

TEST(JonesItemRowMenu, EachCloseKeyCloses)
{
    struct
    {
        bool  bEscape;
        bool  bPadB;
        bool  bMouseRight;
    } aCases[] = {
        { true, false, false },
        { false, true, false },
        { false, false, true },
    };
    for ( size_t i = 0; i < STD_ARRAYLEN(aCases); ++i )
    {
        JonesItemRowMenuTest_Prepare(5);
        JonesItemRowMenu_Open();
        JonesItemRowMenuTest_input.bKeyEscape          = aCases[i].bEscape;
        JonesItemRowMenuTest_input.bPadB               = aCases[i].bPadB;
        JonesItemRowMenuTest_input.bMouseRightPressed  = aCases[i].bMouseRight;
        JonesItemRowMenuTest_Step(1000u);
        TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
        JonesItemRowMenuTest_FinishFade();
    }
}

TEST(JonesItemRowMenu, BlockedItemPlaysASoundAndKeepsTheRowOpen)
{
    JonesItemRowMenuTest_Prepare(3);
    JonesItemRowMenuTest_blocked[1] = true;
    JonesItemRowMenuTest_startSelected = 1;
    JonesItemRowMenu_Open();
    JonesItemRowMenuTest_input.bKeyUse = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numBlockedSounds);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numUseCalls);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsOpen());
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsClosing());
}

TEST(JonesItemRowMenu, UsedItemIsUsedThenTheRowCloses)
{
    JonesItemRowMenuTest_Prepare(3);
    JonesItemRowMenuTest_startSelected = 2;
    JonesItemRowMenu_Open();
    JonesItemRowMenuTest_input.bKeyUse = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numUseCalls);
    TEST_ASSERT_EQUAL_INT(JonesItemRowMenuTest_menuIds[2],
        JonesItemRowMenuTest_lastUseMenu);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
    JonesItemRowMenuTest_FinishFade();
}

TEST(JonesItemRowMenu, KeyboardAndGamepadRepeatAfterDelayAndRate)
{
    JonesItemRowMenuTest_Prepare(6);
    JonesItemRowMenu_Open();

    JonesItemRowMenuTest_input.bKeyRight = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(1349u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(1350u);
    TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(1449u);
    TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(1450u);
    TEST_ASSERT_EQUAL_INT(3, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_input.bKeyRight = false;
    JonesItemRowMenuTest_Step(1460u);

    // The D-pad uses the same repeat timing.
    JonesItemRowMenuTest_input.bDpadRight = true;
    JonesItemRowMenuTest_Step(2000u);
    TEST_ASSERT_EQUAL_INT(4, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(2349u);
    TEST_ASSERT_EQUAL_INT(4, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(2350u);
    TEST_ASSERT_EQUAL_INT(5, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_input.bDpadRight = false;
    JonesItemRowMenuTest_Step(2351u);

    // D-pad up goes back and the left stick's down direction is next.
    JonesItemRowMenuTest_input.bDpadUp = true;
    JonesItemRowMenuTest_Step(3000u);
    TEST_ASSERT_EQUAL_INT(4, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_input.bDpadUp = false;
    JonesItemRowMenuTest_Step(3001u);
    JonesItemRowMenuTest_input.stickY = 0.7f;
    JonesItemRowMenuTest_Step(3100u);
    TEST_ASSERT_EQUAL_INT(5, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_input.stickY = 0.0f;
}

TEST(JonesItemRowMenu, AStickAlreadyPushedAtOpenCountsOnlyAfterRelease)
{
    JonesItemRowMenuTest_Prepare(4);
    JonesItemRowMenuTest_input.stickX = 0.9f;
    JonesItemRowMenu_Open();
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(1100u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenu_GetRow()->selectedIndex);

    // Releasing clears the latch; the next push moves at once.
    JonesItemRowMenuTest_input.stickX = 0.3f;
    JonesItemRowMenuTest_Step(1200u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_input.stickX = 0.8f;
    JonesItemRowMenuTest_Step(1300u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(1500u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_Step(1650u);
    TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
}

TEST(JonesItemRowMenu, WheelStepsAndPointerClicksUseTheSharedLayout)
{
    JonesItemRowMenuTest_Prepare(5);
    JonesItemRowMenu_Open();

    JonesItemRowMenuTest_input.wheelSteps = 2;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_input.wheelSteps = -1;
    JonesItemRowMenuTest_Step(1010u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenu_GetRow()->selectedIndex);

    JonesItemRowRect rect;
    TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(5, JonesItemRowMenu_GetRow()->selectedIndex,
        JonesItemRowMenu_GetSlideOffset(), 3, 640.0f, 480.0f, &rect));
    JonesItemRowMenuTest_input.pointerX = rect.x + rect.width * 0.5f;
    JonesItemRowMenuTest_input.pointerY = rect.y + rect.height * 0.5f;
    JonesItemRowMenuTest_input.bMouseLeftPressed = true;
    JonesItemRowMenuTest_Step(1020u);
    TEST_ASSERT_EQUAL_INT(3, JonesItemRowMenu_GetRow()->selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numUseCalls);

    // Once the slide settles, clicking the selected item uses it.
    JonesItemRowMenuTest_Step(1140u);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, JonesItemRowMenu_GetSlideOffset());
    TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(5, JonesItemRowMenu_GetRow()->selectedIndex,
        JonesItemRowMenu_GetSlideOffset(), 3, 640.0f, 480.0f, &rect));
    JonesItemRowMenuTest_input.pointerX = rect.x + rect.width * 0.5f;
    JonesItemRowMenuTest_input.pointerY = rect.y + rect.height * 0.5f;
    JonesItemRowMenuTest_input.bMouseLeftPressed = true;
    JonesItemRowMenuTest_Step(1150u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numUseCalls);
    TEST_ASSERT_EQUAL_INT(JonesItemRowMenuTest_menuIds[3],
        JonesItemRowMenuTest_lastUseMenu);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
}

TEST(JonesItemRowMenu, AnEmptyRowStaysOpenUntilClosed)
{
    JonesItemRowMenuTest_Prepare(0);
    JonesItemRowMenu_Open();
    JonesItemRowMenuTest_input.bKeyUse = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numUseCalls);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsOpen());

    JonesItemRowMenuTest_input.bKeyUse = false;
    JonesItemRowMenuTest_input.bKeyEscape = true;
    JonesItemRowMenuTest_Step(1010u);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
}

TEST(JonesItemRowMenu, ClassicStylesIgnoreTheirDevices)
{
    JonesItemRowMenuTest_Prepare(5);
    JonesItemRowMenuTest_bModernKeyboard = false;
    JonesItemRowMenuTest_bModernGamepad  = false;
    JonesItemRowMenu_Open();
    JonesItemRowMenuTest_input.bKeyRight = true;
    JonesItemRowMenuTest_input.bKeyUse   = true;
    JonesItemRowMenuTest_input.bDpadRight = true;
    JonesItemRowMenuTest_input.bPadA      = true;
    JonesItemRowMenuTest_input.bPadB      = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenu_GetRow()->selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numUseCalls);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsOpen());

    // The mouse remains available.
    JonesItemRowMenuTest_input.bMouseRightPressed = true;
    JonesItemRowMenuTest_Step(1010u);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
}

TEST(JonesItemRowMenu, ResetRestoresThePointerAndDropsTheSession)
{
    JonesItemRowMenu_Open();
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsActive());
    JonesItemRowMenu_Reset();
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsActive());
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_pointerFree);
}

enum
{
    JonesItemRowMenuTest_HeldKeyLeft,
    JonesItemRowMenuTest_HeldKeyRight,
    JonesItemRowMenuTest_HeldDpadLeft,
    JonesItemRowMenuTest_HeldDpadRight,
    JonesItemRowMenuTest_HeldDpadUp,
    JonesItemRowMenuTest_HeldDpadDown,
    JonesItemRowMenuTest_HeldCount,
};

static void JonesItemRowMenuTest_SetHeld(int which, bool bHeld)
{
    switch ( which )
    {
        case JonesItemRowMenuTest_HeldKeyLeft:   JonesItemRowMenuTest_input.bKeyLeft = bHeld; break;
        case JonesItemRowMenuTest_HeldKeyRight:  JonesItemRowMenuTest_input.bKeyRight = bHeld; break;
        case JonesItemRowMenuTest_HeldDpadLeft:  JonesItemRowMenuTest_input.bDpadLeft = bHeld; break;
        case JonesItemRowMenuTest_HeldDpadRight: JonesItemRowMenuTest_input.bDpadRight = bHeld; break;
        case JonesItemRowMenuTest_HeldDpadUp:    JonesItemRowMenuTest_input.bDpadUp = bHeld; break;
        case JonesItemRowMenuTest_HeldDpadDown:  JonesItemRowMenuTest_input.bDpadDown = bHeld; break;
        default: break;
    }
}

TEST(JonesItemRowMenu, EachDirectionHeldAtOpeningWaitsForRelease)
{
    static const int aExpectedDirs[JonesItemRowMenuTest_HeldCount] = {
        -1, 1, -1, 1, -1, 1,
    };
    for ( int which = 0; which < JonesItemRowMenuTest_HeldCount; ++which )
    {
        JonesItemRowMenuTest_Prepare(5);
        JonesItemRowMenuTest_startSelected = 2;
        JonesItemRowMenuTest_SetHeld(which, true);
        JonesItemRowMenu_Open();
        TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
        JonesItemRowMenuTest_Step(1000u);
        TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
        JonesItemRowMenuTest_Step(1400u); // past the repeat delay and several repeat steps
        TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);

        JonesItemRowMenuTest_SetHeld(which, false);
        JonesItemRowMenuTest_Step(1410u);
        TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
        JonesItemRowMenuTest_SetHeld(which, true);
        JonesItemRowMenuTest_Step(1420u);
        TEST_ASSERT_EQUAL_INT(2 + aExpectedDirs[which],
            JonesItemRowMenu_GetRow()->selectedIndex);
    }
}

TEST(JonesItemRowMenu, HeldUseAndCloseInputsWaitForRelease)
{
    struct
    {
        int which;
    } aCases[] = {
        { 0 }, // use key
        { 1 }, // pad A
        { 2 }, // pad B
        { 3 }, // Escape
        { 4 }, // left mouse on the selected item
        { 5 }, // right mouse
    };
    for ( size_t c = 0; c < STD_ARRAYLEN(aCases); ++c )
    {
        JonesItemRowMenuTest_Prepare(5);
        JonesItemRowMenuTest_startSelected = 0;
        JonesItemRowRect rect;
        TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(5, 0, 0.0f, 0, 640.0f, 480.0f, &rect));
        JonesItemRowMenuTest_input.pointerX = rect.x + rect.width * 0.5f;
        JonesItemRowMenuTest_input.pointerY = rect.y + rect.height * 0.5f;

        const int which = aCases[c].which;
        if ( which == 0 )
        {
            JonesItemRowMenuTest_input.bKeyUse = true;
        }
        else if ( which == 1 )
        {
            JonesItemRowMenuTest_input.bPadA = true;
        }
        else if ( which == 2 )
        {
            JonesItemRowMenuTest_input.bPadB = true;
        }
        else if ( which == 3 )
        {
            JonesItemRowMenuTest_input.bKeyEscape = true;
        }
        else if ( which == 4 )
        {
            JonesItemRowMenuTest_bLeftHeld = true;
        }
        else
        {
            JonesItemRowMenuTest_bRightHeld = true;
        }

        JonesItemRowMenu_Open();
        JonesItemRowMenuTest_Step(1000u);
        JonesItemRowMenuTest_Step(1400u);
        TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numUseCalls);
        TEST_ASSERT_FALSE(JonesItemRowMenu_IsClosing());

        if ( which == 0 )
        {
            JonesItemRowMenuTest_input.bKeyUse = false;
        }
        else if ( which == 1 )
        {
            JonesItemRowMenuTest_input.bPadA = false;
        }
        else if ( which == 2 )
        {
            JonesItemRowMenuTest_input.bPadB = false;
        }
        else if ( which == 3 )
        {
            JonesItemRowMenuTest_input.bKeyEscape = false;
        }
        else if ( which == 4 )
        {
            JonesItemRowMenuTest_bLeftHeld = false;
        }
        else
        {
            JonesItemRowMenuTest_bRightHeld = false;
        }
        JonesItemRowMenuTest_Step(1410u);
        TEST_ASSERT_FALSE(JonesItemRowMenu_IsClosing());

        if ( which == 0 )
        {
            JonesItemRowMenuTest_input.bKeyUse = true;
        }
        else if ( which == 1 )
        {
            JonesItemRowMenuTest_input.bPadA = true;
        }
        else if ( which == 2 )
        {
            JonesItemRowMenuTest_input.bPadB = true;
        }
        else if ( which == 3 )
        {
            JonesItemRowMenuTest_input.bKeyEscape = true;
        }
        else if ( which == 4 )
        {
            JonesItemRowMenuTest_bLeftHeld = true;
        }
        else
        {
            JonesItemRowMenuTest_bRightHeld = true;
        }
        JonesItemRowMenuTest_Step(1420u);
        if ( which == 0 || which == 1 || which == 4 )
        {
            TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numUseCalls);
        }
        TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
    }
}

TEST(JonesItemRowMenu, HeldDAtOpeningDoesNotBlockPressingA)
{
    JonesItemRowMenuTest_Prepare(5);
    JonesItemRowMenuTest_startSelected = 2;
    JonesItemRowMenuTest_input.bKeyRight = true; // D held at opening
    JonesItemRowMenu_Open();
    JonesItemRowMenuTest_input.bKeyLeft = true; // A pressed afterwards
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenu_GetRow()->selectedIndex);
}

TEST(JonesItemRowMenu, WithoutFocusInputIsIgnoredAndHeldCountsAfterRelease)
{
    JonesItemRowMenuTest_Prepare(5);
    JonesItemRowMenuTest_startSelected = 2;
    JonesItemRowMenu_Open();

    JonesItemRowMenuTest_input.bFocused = false;
    JonesItemRowMenuTest_input.bKeyRight = true;
    JonesItemRowMenuTest_input.bKeyUse = true;
    JonesItemRowMenuTest_input.bKeyEscape = true;
    JonesItemRowMenuTest_input.bPadB = true;
    JonesItemRowMenuTest_input.bMouseRightPressed = true;
    JonesItemRowMenuTest_Step(1000u);
    JonesItemRowMenuTest_Step(1400u);
    TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numUseCalls);
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsClosing());

    // The direction held when the focus returns waits for release once.
    JonesItemRowMenuTest_input.bFocused = true;
    JonesItemRowMenuTest_input.bKeyUse = false;
    JonesItemRowMenuTest_input.bKeyEscape = false;
    JonesItemRowMenuTest_input.bPadB = false;
    JonesItemRowMenuTest_input.bMouseRightPressed = false;
    JonesItemRowMenuTest_Step(2000u);
    JonesItemRowMenuTest_Step(2350u);
    TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
    JonesItemRowMenuTest_input.bKeyRight = false;
    JonesItemRowMenuTest_Step(2360u);
    JonesItemRowMenuTest_input.bKeyRight = true;
    JonesItemRowMenuTest_Step(2370u);
    TEST_ASSERT_EQUAL_INT(3, JonesItemRowMenu_GetRow()->selectedIndex);
}

TEST(JonesItemRowMenu, CloseProgressRisesOverTheFade)
{
    JonesItemRowMenuTest_Prepare(3);
    JonesItemRowMenu_Open();
    TEST_ASSERT_EQUAL_FLOAT(0.0f, JonesItemRowMenu_GetCloseProgress());
    JonesItemRowMenuTest_input.bKeyEscape = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, JonesItemRowMenu_GetCloseProgress());
    JonesItemRowMenuTest_Step(1075u);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5f, JonesItemRowMenu_GetCloseProgress());
    JonesItemRowMenuTest_Step(1149u);
    TEST_ASSERT_TRUE(JonesItemRowMenu_GetCloseProgress() > 0.99f);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
    JonesItemRowMenuTest_Step(1150u);
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsActive());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, JonesItemRowMenu_GetCloseProgress());
}

TEST(JonesItemRowMenu, SlideOffsetEasesOutAndHitTestUsesTheDrawnOffset)
{
    JonesItemRowMenuTest_Prepare(5);
    JonesItemRowMenu_Open();
    TEST_ASSERT_EQUAL_FLOAT(0.0f, JonesItemRowMenu_GetSlideOffset());

    JonesItemRowMenuTest_input.bKeyRight = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenu_GetRow()->selectedIndex);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, JonesItemRowMenu_GetSlideOffset());

    // Halfway through the slide the offset has eased toward zero.
    JonesItemRowMenuTest_input.bKeyRight = false;
    JonesItemRowMenuTest_Step(1060u);
    TEST_ASSERT_TRUE(JonesItemRowMenu_GetSlideOffset() > 0.0f);
    TEST_ASSERT_TRUE(JonesItemRowMenu_GetSlideOffset() < 0.5f);
    JonesItemRowMenuTest_Step(1120u);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, JonesItemRowMenu_GetSlideOffset());

    // A click during a slide hits the cell at the current slide offset.
    JonesItemRowMenuTest_input.bKeyRight = true;
    JonesItemRowMenuTest_Step(1200u);
    TEST_ASSERT_EQUAL_INT(2, JonesItemRowMenu_GetRow()->selectedIndex);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, JonesItemRowMenu_GetSlideOffset());
    JonesItemRowMenuTest_input.bKeyRight = false;

    JonesItemRowRect rect;
    const int clickedIndex = 4;
    TEST_ASSERT_TRUE(JonesItemRowLayout_GetRect(5, 2, 1.0f, clickedIndex, 640.0f, 480.0f,
        &rect));
    JonesItemRowMenuTest_input.pointerX = rect.x + rect.width * 0.5f;
    JonesItemRowMenuTest_input.pointerY = rect.y + rect.height * 0.5f;
    JonesItemRowMenuTest_input.bMouseLeftPressed = true;
    JonesItemRowMenuTest_Step(1200u);
    TEST_ASSERT_EQUAL_INT(clickedIndex, JonesItemRowMenu_GetRow()->selectedIndex);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numUseCalls);
}

TEST(JonesItemRowMenu, CloseFadeKeepsRunningWithoutFocus)
{
    JonesItemRowMenuTest_Prepare(5);
    JonesItemRowMenu_Open();
    JonesItemRowMenuTest_input.bKeyEscape = true;
    JonesItemRowMenuTest_Step(1000u);
    TEST_ASSERT_TRUE(JonesItemRowMenu_IsClosing());
    JonesItemRowMenuTest_input.bFocused = false;
    JonesItemRowMenuTest_Step(1149u);
    TEST_ASSERT_EQUAL_INT(0, JonesItemRowMenuTest_numFinishClose);
    JonesItemRowMenuTest_Step(1150u);
    TEST_ASSERT_EQUAL_INT(1, JonesItemRowMenuTest_numFinishClose);
    TEST_ASSERT_FALSE(JonesItemRowMenu_IsActive());
}

TEST_GROUP_RUNNER(JonesItemRowMenu)
{
    RUN_TEST_CASE(JonesItemRowMenu, OpenFreesThePointerAndCloseFadesThenFinishes);
    RUN_TEST_CASE(JonesItemRowMenu, PauseFadeIsOffForTheOpenRowAndBackOnWhenItCloses);
    RUN_TEST_CASE(JonesItemRowMenu, PauseFadeIsRestoredAfterUseEndsTheRow);
    RUN_TEST_CASE(JonesItemRowMenu, ResetRestoresThePauseFade);
    RUN_TEST_CASE(JonesItemRowMenu, EachCloseKeyCloses);
    RUN_TEST_CASE(JonesItemRowMenu, BlockedItemPlaysASoundAndKeepsTheRowOpen);
    RUN_TEST_CASE(JonesItemRowMenu, UsedItemIsUsedThenTheRowCloses);
    RUN_TEST_CASE(JonesItemRowMenu, KeyboardAndGamepadRepeatAfterDelayAndRate);
    RUN_TEST_CASE(JonesItemRowMenu, AStickAlreadyPushedAtOpenCountsOnlyAfterRelease);
    RUN_TEST_CASE(JonesItemRowMenu, WheelStepsAndPointerClicksUseTheSharedLayout);
    RUN_TEST_CASE(JonesItemRowMenu, AnEmptyRowStaysOpenUntilClosed);
    RUN_TEST_CASE(JonesItemRowMenu, ClassicStylesIgnoreTheirDevices);
    RUN_TEST_CASE(JonesItemRowMenu, ResetRestoresThePointerAndDropsTheSession);
    RUN_TEST_CASE(JonesItemRowMenu, EachDirectionHeldAtOpeningWaitsForRelease);
    RUN_TEST_CASE(JonesItemRowMenu, HeldUseAndCloseInputsWaitForRelease);
    RUN_TEST_CASE(JonesItemRowMenu, HeldDAtOpeningDoesNotBlockPressingA);
    RUN_TEST_CASE(JonesItemRowMenu, WithoutFocusInputIsIgnoredAndHeldCountsAfterRelease);
    RUN_TEST_CASE(JonesItemRowMenu, CloseProgressRisesOverTheFade);
    RUN_TEST_CASE(JonesItemRowMenu, SlideOffsetEasesOutAndHitTestUsesTheDrawnOffset);
    RUN_TEST_CASE(JonesItemRowMenu, CloseFadeKeepsRunningWithoutFocus);
}

static void JonesItemRowMenuTest_RunAllTests(void)
{
    RUN_TEST_GROUP(JonesItemRowMenu);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesItemRowMenuTest_RunAllTests);
}
