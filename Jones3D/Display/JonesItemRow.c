// Added: the pure inventory item row state; see JonesItemRow.h. It changes no game state and
// reads only its input struct.
#include "JonesItemRow.h"

#include <stddef.h>

static void JonesItemRow_SetOutput(JonesItemRowOutput* pOutput,
    JonesItemRowResult result, int index)
{
    if ( pOutput )
    {
        pOutput->result = result;
        pOutput->index  = index;
    }
}

static JonesItemRowResult JonesItemRow_UseSelected(JonesItemRow* pRow,
    JonesItemRowOutput* pOutput)
{
    const JonesItemRowItem* pItem = &pRow->aItems[pRow->selectedIndex];
    const JonesItemRowResult result = pItem->bBlocked
        ? JONESITEMROW_RESULT_REFUSED
        : JONESITEMROW_RESULT_USE;
    JonesItemRow_SetOutput(pOutput, result, pRow->selectedIndex);
    return result;
}

void JonesItemRow_Clear(JonesItemRow* pRow)
{
    if ( !pRow )
    {
        return;
    }

    pRow->numItems      = 0;
    pRow->selectedIndex = -1;
}

JonesItemRowResult JonesItemRow_Update(JonesItemRow* pRow,
    const JonesItemRowInput* pInput, JonesItemRowOutput* pOutput)
{
    if ( pOutput )
    {
        pOutput->result = JONESITEMROW_RESULT_NONE;
        pOutput->index  = -1;
    }

    if ( !pRow )
    {
        return JONESITEMROW_RESULT_NONE;
    }

    if ( pRow->numItems > JONESITEMROW_MAX_ITEMS )
    {
        pRow->numItems = JONESITEMROW_MAX_ITEMS;
    }
    if ( pRow->numItems <= 0 )
    {
        pRow->numItems      = 0;
        pRow->selectedIndex = -1;
        if ( pInput && pInput->bClose )
        {
            JonesItemRow_SetOutput(pOutput, JONESITEMROW_RESULT_CLOSE, -1);
            return JONESITEMROW_RESULT_CLOSE;
        }
        return JONESITEMROW_RESULT_NONE;
    }

    if ( pRow->selectedIndex < 0 || pRow->selectedIndex >= pRow->numItems )
    {
        pRow->selectedIndex = 0;
    }

    if ( !pInput )
    {
        return JONESITEMROW_RESULT_NONE;
    }

    if ( pInput->bClose )
    {
        JonesItemRow_SetOutput(pOutput, JONESITEMROW_RESULT_CLOSE, -1);
        return JONESITEMROW_RESULT_CLOSE;
    }

    if ( pInput->clickedIndex >= 0 && pInput->clickedIndex < pRow->numItems )
    {
        if ( pInput->clickedIndex != pRow->selectedIndex )
        {
            pRow->selectedIndex = pInput->clickedIndex;
            JonesItemRow_SetOutput(pOutput, JONESITEMROW_RESULT_MOVED,
                pRow->selectedIndex);
            return JONESITEMROW_RESULT_MOVED;
        }

        return JonesItemRow_UseSelected(pRow, pOutput);
    }

    if ( pInput->bUse )
    {
        return JonesItemRow_UseSelected(pRow, pOutput);
    }

    if ( pInput->steps != 0 )
    {
        int target = pRow->selectedIndex + pInput->steps;
        if ( target < 0 )
        {
            target = 0;
        }
        if ( target >= pRow->numItems )
        {
            target = pRow->numItems - 1;
        }

        if ( target != pRow->selectedIndex )
        {
            pRow->selectedIndex = target;
            JonesItemRow_SetOutput(pOutput, JONESITEMROW_RESULT_MOVED, target);
            return JONESITEMROW_RESULT_MOVED;
        }
    }

    return JONESITEMROW_RESULT_NONE;
}
