// Added: the shared fixture, stubs and helpers of the new inventory row's widget tests; see
// JonesItemRowWidgetTestSupport.h.
#include "JonesItemRowWidgetTestSupport.h"

namespace ItemRowWidgetTest
{
    TestItem g_items[JONESITEMROW_MAX_ITEMS];
    int g_numItems = 0;
    int g_startSelected = 0;
    JonesItemRowHeader g_header{};
    JonesItemRowDeviceInput g_input{};
    int g_numUseCalls = 0;
    int g_numFinishClose = 0;

    void ResetItems(int count)
    {
        g_numItems = count;
        g_startSelected = 0;
        g_header = JonesItemRowHeader{};
        for ( int i = 0; i < JONESITEMROW_MAX_ITEMS; ++i )
        {
            TestItem item;
            item.menuId = 40 + i;
            item.inventoryId = 140 + i;
            item.pNameKey = "JONES_STR_INV_CHALK";
            g_items[i] = item;
        }
        memset(&g_input, 0, sizeof(g_input));
        g_input.bFocused = true;
        g_input.canvasWidth = 640.0f;
        g_input.canvasHeight = 480.0f;
        g_input.msecNow = 1000u;
    }

    ui::ImageId LoadPathIcon(void* pUser, const char* pPath)
    {
        IconPathLoad* pLoad = static_cast<IconPathLoad*>(pUser);
        pLoad->paths.emplace_back(pPath ? pPath : "");
        return static_cast<ui::ImageId>(50 + pLoad->paths.size());
    }
}

using namespace ItemRowWidgetTest;

extern "C" void JonesItemRowDeviceInput_Read(JonesItemRowDeviceInput* pOut)
{
    if ( pOut )
    {
        *pOut = g_input;
    }
}

extern "C" void JonesItemRowDeviceInput_Reset(void)
{
}

extern "C" void JonesItemRowDeviceInput_SetPointerFree(bool bFree)
{
    (void)bFree;
}

extern "C" void JonesItemRowGame_Fill(JonesItemRow* pRow, JonesItemRowHeader* pHeader)
{
    JonesItemRow_Clear(pRow);
    if ( pHeader )
    {
        *pHeader = g_header;
    }
    if ( !pRow )
    {
        return;
    }
    pRow->numItems = g_numItems;
    for ( int i = 0; i < g_numItems; ++i )
    {
        JonesItemRowItem& item = pRow->aItems[i];
        item.menuId        = g_items[i].menuId;
        item.inventoryId   = g_items[i].inventoryId;
        item.pNameKey      = g_items[i].pNameKey;
        item.count         = g_items[i].count;
        item.bBlocked      = g_items[i].bBlocked;
        item.bIsWeaponItem = false;
        item.bInHand       = g_items[i].bInHand;
    }
    pRow->selectedIndex = g_numItems > 0 ? g_startSelected : -1;
}

extern "C" JonesItemRowResult JonesItemRowGame_Update(JonesItemRow* pRow,
    const JonesItemRowInput* pInput, JonesItemRowOutput* pOutput)
{
    return JonesItemRow_Update(pRow, pInput, pOutput);
}

extern "C" void JonesHud_UseInventoryItem(int menuId, int inventoryID)
{
    (void)menuId;
    (void)inventoryID;
    ++g_numUseCalls;
}

extern "C" void JonesHud_PlayBlockedItemSound(void)
{
}

extern "C" void JonesHud_FinishInventoryClose(void)
{
    ++g_numFinishClose;
}
