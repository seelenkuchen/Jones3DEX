// Added: the new inventory row's open, use and close session; see JonesItemRowMenu.h.
#include "JonesItemRowMenu.h"

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesItemRowDeviceInput.h>
#include <Jones3D/Display/JonesItemRowLayout.h>

#include <sith/Devices/sithControl.h>
#include <sith/Engine/sithRender.h>

#include <std/General/std.h>

#include <math.h>
#include <string.h>

typedef enum eJonesItemRowMenuState
{
    JONESITEMROWMENU_STATE_NONE = 0,
    JONESITEMROWMENU_STATE_OPEN,
    JONESITEMROWMENU_STATE_CLOSING,
} JonesItemRowMenuState;

static JonesItemRowMenuState JonesItemRowMenu_state = JONESITEMROWMENU_STATE_NONE;
static JonesItemRow JonesItemRowMenu_row;
static JonesItemRowHeader JonesItemRowMenu_header;
static uint32_t JonesItemRowMenu_msecCloseStart;
static bool JonesItemRowMenu_bCloseStartPending;
static int JonesItemRowMenu_lastDir;
static uint32_t JonesItemRowMenu_msecNextRepeat;
static bool JonesItemRowMenu_bUseWasHeld;
static bool JonesItemRowMenu_bPadAWasHeld;
static bool JonesItemRowMenu_bEscapeWasHeld;
static bool JonesItemRowMenu_bPadBWasHeld;
static bool JonesItemRowMenu_bStickAwaitRelease;
static bool JonesItemRowMenu_bKeyLeftAwaitRelease;
static bool JonesItemRowMenu_bKeyRightAwaitRelease;
static bool JonesItemRowMenu_bDpadLeftAwaitRelease;
static bool JonesItemRowMenu_bDpadRightAwaitRelease;
static bool JonesItemRowMenu_bDpadUpAwaitRelease;
static bool JonesItemRowMenu_bDpadDownAwaitRelease;
static bool JonesItemRowMenu_bKeyUseAwaitRelease;
static bool JonesItemRowMenu_bPadAAwaitRelease;
static bool JonesItemRowMenu_bPadBAwaitRelease;
static bool JonesItemRowMenu_bEscapeAwaitRelease;
static bool JonesItemRowMenu_bFocusLatchPending;
// Added: the close fade progress and the running selection slide.
static float JonesItemRowMenu_closeProgress;
static float JonesItemRowMenu_slideOffset;
static float JonesItemRowMenu_slideFrom;
static uint32_t JonesItemRowMenu_msecSlideStart;
static bool JonesItemRowMenu_bSliding;

static void JonesItemRowMenu_ResetInputState(void)
{
    JonesItemRowMenu_lastDir            = 0;
    JonesItemRowMenu_msecNextRepeat     = 0u;
    JonesItemRowMenu_bUseWasHeld        = false;
    JonesItemRowMenu_bPadAWasHeld       = false;
    JonesItemRowMenu_bEscapeWasHeld     = false;
    JonesItemRowMenu_bPadBWasHeld       = false;
    JonesItemRowMenu_bStickAwaitRelease = false;
    JonesItemRowMenu_bKeyLeftAwaitRelease  = false;
    JonesItemRowMenu_bKeyRightAwaitRelease = false;
    JonesItemRowMenu_bDpadLeftAwaitRelease = false;
    JonesItemRowMenu_bDpadRightAwaitRelease = false;
    JonesItemRowMenu_bDpadUpAwaitRelease   = false;
    JonesItemRowMenu_bDpadDownAwaitRelease = false;
    JonesItemRowMenu_bKeyUseAwaitRelease   = false;
    JonesItemRowMenu_bPadAAwaitRelease     = false;
    JonesItemRowMenu_bPadBAwaitRelease     = false;
    JonesItemRowMenu_bEscapeAwaitRelease   = false;
    JonesItemRowMenu_bFocusLatchPending    = false;
}

// Added: a held input waits for release once, then acts; a direction held from before does not
// affect the other directions or the other device.
static bool JonesItemRowMenu_ApplyLatch(bool bHeld, bool* pbAwaitRelease)
{
    if ( *pbAwaitRelease )
    {
        if ( !bHeld )
        {
            *pbAwaitRelease = false;
        }
        return false;
    }
    return bHeld;
}

// Added: latches everything held right now, as at opening or when the focus returns.
static void JonesItemRowMenu_LatchHeld(const JonesItemRowDeviceInput* pInput)
{
    JonesItemRowMenu_bKeyLeftAwaitRelease   = pInput->bKeyLeft;
    JonesItemRowMenu_bKeyRightAwaitRelease  = pInput->bKeyRight;
    JonesItemRowMenu_bDpadLeftAwaitRelease  = pInput->bDpadLeft;
    JonesItemRowMenu_bDpadRightAwaitRelease = pInput->bDpadRight;
    JonesItemRowMenu_bDpadUpAwaitRelease    = pInput->bDpadUp;
    JonesItemRowMenu_bDpadDownAwaitRelease  = pInput->bDpadDown;
    JonesItemRowMenu_bKeyUseAwaitRelease    = pInput->bKeyUse;
    JonesItemRowMenu_bPadAAwaitRelease      = pInput->bPadA;
    JonesItemRowMenu_bPadBAwaitRelease      = pInput->bPadB;
    JonesItemRowMenu_bEscapeAwaitRelease    = pInput->bKeyEscape;

    const float stickMagnitude = fabsf(pInput->stickX) > fabsf(pInput->stickY)
        ? fabsf(pInput->stickX) : fabsf(pInput->stickY);
    JonesItemRowMenu_bStickAwaitRelease = stickMagnitude >= JONESITEMROWMENU_STICK_THRESHOLD;

    JonesItemRowMenu_lastDir        = 0;
    JonesItemRowMenu_msecNextRepeat = 0u;
    JonesItemRowMenu_bUseWasHeld    = false;
    JonesItemRowMenu_bPadAWasHeld   = false;
    JonesItemRowMenu_bEscapeWasHeld = false;
    JonesItemRowMenu_bPadBWasHeld   = false;
}

static void JonesItemRowMenu_StartClose(uint32_t msecNow, bool bHaveStart)
{
    if ( JonesItemRowMenu_state != JONESITEMROWMENU_STATE_OPEN )
    {
        return;
    }

    JonesItemRowMenu_state = JONESITEMROWMENU_STATE_CLOSING;
    if ( bHaveStart )
    {
        JonesItemRowMenu_msecCloseStart = msecNow;
        JonesItemRowMenu_bCloseStartPending = false;
    }
    else
    {
        JonesItemRowMenu_msecCloseStart = 0u;
        JonesItemRowMenu_bCloseStartPending = true;
    }
    STDLOG_DEBUG("JonesItemRowMenu: closing\n");
}

static float JonesItemRowMenu_EaseOut(float t)
{
    if ( t <= 0.0f )
    {
        return 0.0f;
    }
    if ( t >= 1.0f )
    {
        return 1.0f;
    }
    const float u = 1.0f - t;
    return 1.0f - u * u * u;
}

// Added: advances the selection slide from its start offset to rest over the slide duration.
static void JonesItemRowMenu_UpdateSlide(uint32_t msecNow)
{
    if ( !JonesItemRowMenu_bSliding )
    {
        JonesItemRowMenu_slideOffset = 0.0f;
        return;
    }

    const uint32_t elapsed = msecNow - JonesItemRowMenu_msecSlideStart;
    if ( elapsed >= JONESITEMROWMENU_SLIDE_MS )
    {
        JonesItemRowMenu_slideOffset = 0.0f;
        JonesItemRowMenu_slideFrom   = 0.0f;
        JonesItemRowMenu_bSliding    = false;
        return;
    }

    const float t = (float)elapsed / (float)JONESITEMROWMENU_SLIDE_MS;
    JonesItemRowMenu_slideOffset =
        JonesItemRowMenu_slideFrom * (1.0f - JonesItemRowMenu_EaseOut(t));
}

void JonesItemRowMenu_Reset(void)
{
    // Added: the row's own tint no longer covers the scene, so the engine's pause fade returns.
    sithRender_SetPauseFadeEnabled(true);
    JonesItemRowMenu_state = JONESITEMROWMENU_STATE_NONE;
    JonesItemRowMenu_bCloseStartPending = false;
    JonesItemRowMenu_closeProgress      = 0.0f;
    JonesItemRowMenu_slideOffset        = 0.0f;
    JonesItemRowMenu_slideFrom          = 0.0f;
    JonesItemRowMenu_msecSlideStart     = 0u;
    JonesItemRowMenu_bSliding           = false;
    JonesItemRow_Clear(&JonesItemRowMenu_row);
    memset(&JonesItemRowMenu_header, 0, sizeof(JonesItemRowMenu_header));
    JonesItemRowMenu_ResetInputState();
    JonesItemRowDeviceInput_Reset();
}

void JonesItemRowMenu_Open(void)
{
    // Added: the row draws the wheel tint over an undarkened paused scene, never both.
    sithRender_SetPauseFadeEnabled(false);
    JonesItemRowGame_Fill(&JonesItemRowMenu_row, &JonesItemRowMenu_header);
    JonesItemRowMenu_state = JONESITEMROWMENU_STATE_OPEN;
    JonesItemRowMenu_bCloseStartPending = false;
    JonesItemRowMenu_closeProgress      = 0.0f;
    JonesItemRowMenu_slideOffset        = 0.0f;
    JonesItemRowMenu_slideFrom          = 0.0f;
    JonesItemRowMenu_msecSlideStart     = 0u;
    JonesItemRowMenu_bSliding           = false;
    JonesItemRowMenu_ResetInputState();
    JonesItemRowDeviceInput_Reset();
    JonesItemRowDeviceInput_SetPointerFree(true);

    // Added: everything held at opening waits for release once. A key or pad direction held from
    // before does not latch the other directions or the other device.
    JonesItemRowDeviceInput input;
    memset(&input, 0, sizeof(input));
    JonesItemRowDeviceInput_Read(&input);
    if ( input.bFocused )
    {
        JonesItemRowMenu_LatchHeld(&input);
    }
    else
    {
        JonesItemRowMenu_bFocusLatchPending = true;
    }

    STDLOG_DEBUG("JonesItemRowMenu: open items=%d selected=%d\n",
        JonesItemRowMenu_row.numItems, JonesItemRowMenu_row.selectedIndex);
}

bool JonesItemRowMenu_IsActive(void)
{
    return JonesItemRowMenu_state != JONESITEMROWMENU_STATE_NONE;
}

bool JonesItemRowMenu_IsOpen(void)
{
    return JonesItemRowMenu_state == JONESITEMROWMENU_STATE_OPEN;
}

bool JonesItemRowMenu_IsClosing(void)
{
    return JonesItemRowMenu_state == JONESITEMROWMENU_STATE_CLOSING;
}

float JonesItemRowMenu_GetCloseProgress(void)
{
    return JonesItemRowMenu_state == JONESITEMROWMENU_STATE_CLOSING
        ? JonesItemRowMenu_closeProgress : 0.0f;
}

float JonesItemRowMenu_GetSlideOffset(void)
{
    return JonesItemRowMenu_slideOffset;
}

void JonesItemRowMenu_RequestClose(void)
{
    JonesItemRowMenu_StartClose(0u, false);
}

const JonesItemRow* JonesItemRowMenu_GetRow(void)
{
    return &JonesItemRowMenu_row;
}

const JonesItemRowHeader* JonesItemRowMenu_GetHeader(void)
{
    return &JonesItemRowMenu_header;
}

static int JonesItemRowMenu_RepeatSteps(int dir, uint32_t msecNow)
{
    if ( dir == 0 )
    {
        JonesItemRowMenu_lastDir = 0;
        return 0;
    }

    if ( dir != JonesItemRowMenu_lastDir )
    {
        JonesItemRowMenu_lastDir        = dir;
        JonesItemRowMenu_msecNextRepeat = msecNow + JONESITEMROWMENU_REPEAT_DELAY_MS;
        return dir;
    }

    if ( (int32_t)(msecNow - JonesItemRowMenu_msecNextRepeat) < 0 )
    {
        return 0;
    }

    const uint32_t late = msecNow - JonesItemRowMenu_msecNextRepeat;
    int count = 1 + (int)(late / JONESITEMROWMENU_REPEAT_RATE_MS);
    if ( count > JONESITEMROW_MAX_ITEMS )
    {
        count = JONESITEMROW_MAX_ITEMS;
    }
    JonesItemRowMenu_msecNextRepeat += (uint32_t)count * JONESITEMROWMENU_REPEAT_RATE_MS;
    return dir * count;
}

static int JonesItemRowMenu_MoveDirection(const JonesItemRowDeviceInput* pInput,
    bool bModernKeyboard, bool bModernGamepad)
{
    int dir = 0;
    if ( bModernKeyboard )
    {
        dir += (pInput->bKeyRight ? 1 : 0) - (pInput->bKeyLeft ? 1 : 0);
    }

    if ( bModernGamepad )
    {
        int padDir = 0;
        if ( pInput->bDpadLeft || pInput->bDpadUp )
        {
            --padDir;
        }
        if ( pInput->bDpadRight || pInput->bDpadDown )
        {
            ++padDir;
        }

        const float stickX = pInput->stickX;
        const float stickY = pInput->stickY;
        const float magnitude = fabsf(stickX) > fabsf(stickY)
            ? fabsf(stickX) : fabsf(stickY);
        if ( JonesItemRowMenu_bStickAwaitRelease )
        {
            if ( magnitude < JONESITEMROWMENU_STICK_THRESHOLD )
            {
                JonesItemRowMenu_bStickAwaitRelease = false;
            }
        }
        else if ( magnitude >= JONESITEMROWMENU_STICK_THRESHOLD )
        {
            // Right or down is next, left or up previous; the larger axis wins.
            if ( fabsf(stickX) >= fabsf(stickY) )
            {
                padDir += stickX > 0.0f ? 1 : -1;
            }
            else
            {
                padDir += stickY > 0.0f ? 1 : -1;
            }
        }

        if ( padDir < -1 )
        {
            padDir = -1;
        }
        if ( padDir > 1 )
        {
            padDir = 1;
        }
        dir += padDir;
    }

    if ( dir < -1 )
    {
        dir = -1;
    }
    if ( dir > 1 )
    {
        dir = 1;
    }
    return dir;
}

void JonesItemRowMenu_UpdateFrame(void)
{
    if ( JonesItemRowMenu_state == JONESITEMROWMENU_STATE_NONE )
    {
        return;
    }

    JonesItemRowDeviceInput input;
    memset(&input, 0, sizeof(input));
    JonesItemRowDeviceInput_Read(&input);

    if ( JonesItemRowMenu_state == JONESITEMROWMENU_STATE_CLOSING )
    {
        if ( JonesItemRowMenu_bCloseStartPending )
        {
            JonesItemRowMenu_msecCloseStart     = input.msecNow;
            JonesItemRowMenu_bCloseStartPending = false;
        }

        const uint32_t elapsed = input.msecNow - JonesItemRowMenu_msecCloseStart;
        if ( elapsed < JONESITEMROWMENU_CLOSE_FADE_MS )
        {
            JonesItemRowMenu_closeProgress =
                (float)elapsed / (float)JONESITEMROWMENU_CLOSE_FADE_MS;
            return;
        }
        JonesItemRowMenu_closeProgress = 1.0f;

        JonesItemRowMenu_state = JONESITEMROWMENU_STATE_NONE;
        JonesItemRowMenu_closeProgress = 0.0f;
        JonesItemRow_Clear(&JonesItemRowMenu_row);
        // Added: the fade has ended and the row no longer draws its tint; restore the engine fade.
        sithRender_SetPauseFadeEnabled(true);
        JonesItemRowDeviceInput_SetPointerFree(false);
        JonesHud_FinishInventoryClose();
        STDLOG_DEBUG("JonesItemRowMenu: closed\n");
        return;
    }

    // Added: no input without focus; the close fade above keeps running. Held input waits for
    // release once when the focus returns.
    if ( !input.bFocused )
    {
        JonesItemRowMenu_UpdateSlide(input.msecNow);
        JonesItemRowMenu_bFocusLatchPending = true;
        JonesItemRowMenu_lastDir = 0;
        return;
    }
    if ( JonesItemRowMenu_bFocusLatchPending )
    {
        JonesItemRowMenu_LatchHeld(&input);
        JonesItemRowMenu_bFocusLatchPending = false;
    }

    JonesItemRowDeviceInput latched = input;
    latched.bKeyLeft   = JonesItemRowMenu_ApplyLatch(input.bKeyLeft,
        &JonesItemRowMenu_bKeyLeftAwaitRelease);
    latched.bKeyRight  = JonesItemRowMenu_ApplyLatch(input.bKeyRight,
        &JonesItemRowMenu_bKeyRightAwaitRelease);
    latched.bDpadLeft  = JonesItemRowMenu_ApplyLatch(input.bDpadLeft,
        &JonesItemRowMenu_bDpadLeftAwaitRelease);
    latched.bDpadRight = JonesItemRowMenu_ApplyLatch(input.bDpadRight,
        &JonesItemRowMenu_bDpadRightAwaitRelease);
    latched.bDpadUp    = JonesItemRowMenu_ApplyLatch(input.bDpadUp,
        &JonesItemRowMenu_bDpadUpAwaitRelease);
    latched.bDpadDown  = JonesItemRowMenu_ApplyLatch(input.bDpadDown,
        &JonesItemRowMenu_bDpadDownAwaitRelease);
    latched.bKeyUse    = JonesItemRowMenu_ApplyLatch(input.bKeyUse,
        &JonesItemRowMenu_bKeyUseAwaitRelease);
    latched.bPadA      = JonesItemRowMenu_ApplyLatch(input.bPadA,
        &JonesItemRowMenu_bPadAAwaitRelease);
    latched.bPadB      = JonesItemRowMenu_ApplyLatch(input.bPadB,
        &JonesItemRowMenu_bPadBAwaitRelease);
    latched.bKeyEscape = JonesItemRowMenu_ApplyLatch(input.bKeyEscape,
        &JonesItemRowMenu_bEscapeAwaitRelease);

    const bool bModernKeyboard = sithControl_IsModernKeyboardStyle();
    const bool bModernGamepad  = sithControl_IsModernGamepadStyle();

    const int dir = JonesItemRowMenu_MoveDirection(&latched, bModernKeyboard, bModernGamepad);
    int steps = JonesItemRowMenu_RepeatSteps(dir, input.msecNow);
    steps += input.wheelSteps;

    const bool bKeyUseHeld = bModernKeyboard && latched.bKeyUse;
    const bool bKeyUsePressed = bKeyUseHeld && !JonesItemRowMenu_bUseWasHeld;
    JonesItemRowMenu_bUseWasHeld = bKeyUseHeld;

    const bool bPadAHeld = bModernGamepad && latched.bPadA;
    const bool bPadAPressed = bPadAHeld && !JonesItemRowMenu_bPadAWasHeld;
    JonesItemRowMenu_bPadAWasHeld = bPadAHeld;

    const bool bEscapePressed = latched.bKeyEscape && !JonesItemRowMenu_bEscapeWasHeld;
    JonesItemRowMenu_bEscapeWasHeld = latched.bKeyEscape;

    const bool bPadBHeld = bModernGamepad && latched.bPadB;
    const bool bPadBPressed = bPadBHeld && !JonesItemRowMenu_bPadBWasHeld;
    JonesItemRowMenu_bPadBWasHeld = bPadBHeld;

    JonesItemRowMenu_UpdateSlide(input.msecNow);
    const int previousSelected = JonesItemRowMenu_row.selectedIndex;

    int clickedIndex = -1;
    if ( input.bMouseLeftPressed )
    {
        float canvasWidth  = input.canvasWidth;
        float canvasHeight = input.canvasHeight;
        if ( !(canvasWidth > 0.0f) )
        {
            canvasWidth = 640.0f;
        }
        if ( !(canvasHeight > 0.0f) )
        {
            canvasHeight = JONESITEMROWLAYOUT_CANVAS_HEIGHT;
        }
        clickedIndex = JonesItemRowLayout_HitTest(JonesItemRowMenu_row.numItems,
            JonesItemRowMenu_row.selectedIndex, JonesItemRowMenu_slideOffset, canvasWidth,
            canvasHeight, input.pointerX, input.pointerY);
    }

    JonesItemRowInput pureInput;
    memset(&pureInput, 0, sizeof(pureInput));
    pureInput.steps        = steps;
    pureInput.clickedIndex = clickedIndex;
    pureInput.bUse         = bKeyUsePressed || bPadAPressed;
    pureInput.bClose       = bEscapePressed || bPadBPressed || input.bMouseRightPressed;

    JonesItemRowOutput output;
    const JonesItemRowResult result = JonesItemRowGame_Update(&JonesItemRowMenu_row,
        &pureInput, &output);

    // Added: a changed selection starts the row sliding under the centred selected cell.
    if ( JonesItemRowMenu_row.numItems > 0
        && JonesItemRowMenu_row.selectedIndex != previousSelected
        && previousSelected >= 0 )
    {
        const float delta = (float)(JonesItemRowMenu_row.selectedIndex - previousSelected);
        JonesItemRowMenu_slideFrom      = JonesItemRowMenu_slideOffset + delta;
        JonesItemRowMenu_msecSlideStart = input.msecNow;
        JonesItemRowMenu_bSliding       = true;
        JonesItemRowMenu_UpdateSlide(input.msecNow);
    }

    switch ( result )
    {
        case JONESITEMROW_RESULT_MOVED:
            STDLOG_DEBUG("JonesItemRowMenu: selected %d\n", output.index);
            break;

        case JONESITEMROW_RESULT_USE:
            if ( output.index >= 0 && output.index < JonesItemRowMenu_row.numItems )
            {
                const JonesItemRowItem* pItem = &JonesItemRowMenu_row.aItems[output.index];
                STDLOG_DEBUG("JonesItemRowMenu: use menu=%d inventory=%d\n",
                    pItem->menuId, pItem->inventoryId);
                JonesHud_UseInventoryItem(pItem->menuId, pItem->inventoryId);
            }
            JonesItemRowMenu_StartClose(input.msecNow, true);
            break;

        case JONESITEMROW_RESULT_REFUSED:
            STDLOG_DEBUG("JonesItemRowMenu: blocked %d\n", output.index);
            JonesHud_PlayBlockedItemSound();
            break;

        case JONESITEMROW_RESULT_CLOSE:
            JonesItemRowMenu_StartClose(input.msecNow, true);
            break;

        default:
            break;
    }
}
