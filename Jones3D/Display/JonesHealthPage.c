// Added: the pure healing page state; see JonesHealthPage.h. It changes no game state and reads
// only its input struct, so the tests drive every press, point and release directly.
#include "JonesHealthPage.h"

#include <stddef.h>

static void JonesHealthPage_Close(JonesHealthPage* pPage)
{
    pPage->bShown = false;
    pPage->bSuppressUse = false;
    JonesWheelPointing_Begin(&pPage->pointing, 0.0f, 0.0f, -1);
}

static void JonesHealthPage_SetOutput(JonesHealthPageOutput* pOutput,
    JonesHealthPageResult result, int itemId)
{
    if ( pOutput )
    {
        pOutput->result = result;
        pOutput->itemId = itemId;
    }
}

int JonesHealthPage_GetItem(int place)
{
    if ( place < 0 || place >= JONESHEALTHPAGE_NUMPLACES )
    {
        return 0;
    }

    return sithHealthChoice_aItems[place];
}

void JonesHealthPage_Reset(JonesHealthPage* pPage)
{
    if ( !pPage )
    {
        return;
    }

    JonesHealthPage_Close(pPage);
}

JonesHealthPageResult JonesHealthPage_Update(JonesHealthPage* pPage,
    const JonesHealthPageInput* pInput, JonesHealthPageOutput* pOutput)
{
    if ( pOutput )
    {
        pOutput->result = JONESHEALTHPAGE_RESULT_NONE;
        pOutput->itemId = 0;
    }

    if ( !pPage )
    {
        return JONESHEALTHPAGE_RESULT_NONE;
    }

    if ( !pInput || !pInput->bWheelOpen )
    {
        // The wheel closing or being refused closes the page without an action.
        JonesHealthPage_Close(pPage);
        return JONESHEALTHPAGE_RESULT_NONE;
    }

    const bool bShowPressed = pInput->bHealthPressed || pInput->bShowPressed;
    const bool bSetPressed  = pInput->bHealthPressed || pInput->bSetPressed;
    const bool bBackPressed = pInput->bLighterPressed || pInput->bBackPressed;

    if ( !pPage->bShown )
    {
        if ( bShowPressed )
        {
            // Opening the page marks nothing; the opening press does not also set.
            pPage->bShown = true;
            pPage->bSuppressUse = false;
            JonesWheelPointing_Begin(&pPage->pointing, pInput->stickX, pInput->stickY, -1);
        }

        return JONESHEALTHPAGE_RESULT_NONE;
    }

    if ( bSetPressed )
    {
        // Setting wins over going back in the same frame.
        const int place = pPage->pointing.pointedPlace;
        const bool bMarked = pPage->pointing.bHasPointed
            && place >= 0 && place < JONESHEALTHPAGE_NUMPLACES;
        if ( bMarked )
        {
            const int itemId = sithHealthChoice_aItems[place];
            if ( itemId == pInput->setItem )
            {
                // The already set item goes back to automatic, also when it is used up.
                pPage->bSuppressUse = true;
                JonesHealthPage_SetOutput(pOutput, JONESHEALTHPAGE_RESULT_SET, 0);
                return JONESHEALTHPAGE_RESULT_SET;
            }

            if ( pInput->aPlaces[place].bCarried )
            {
                pPage->bSuppressUse = true;
                JonesHealthPage_SetOutput(pOutput, JONESHEALTHPAGE_RESULT_SET, itemId);
                return JONESHEALTHPAGE_RESULT_SET;
            }
        }

        return JONESHEALTHPAGE_RESULT_NONE;
    }

    if ( bBackPressed )
    {
        // Back to the weapon page; the next visit starts fresh.
        JonesHealthPage_Close(pPage);
        return JONESHEALTHPAGE_RESULT_NONE;
    }

    if ( pInput->bReleasedOnPage )
    {
        JonesHealthPageResult result = JONESHEALTHPAGE_RESULT_NONE;
        const int place = pPage->pointing.pointedPlace;
        if ( pPage->pointing.bHasPointed
            && place >= 0 && place < JONESHEALTHPAGE_NUMPLACES
            && pInput->aPlaces[place].bUsable
            && !pPage->bSuppressUse )
        {
            const int itemId = sithHealthChoice_aItems[place];
            result = JONESHEALTHPAGE_RESULT_USE;
            JonesHealthPage_SetOutput(pOutput, result, itemId);
        }

        JonesHealthPage_Close(pPage);
        return result;
    }

    const int previousPlace = pPage->pointing.pointedPlace;
    const bool bHadPointed = pPage->pointing.bHasPointed;
    JonesWheelPointing_Update(&pPage->pointing, pInput->stickX, pInput->stickY,
        JONESHEALTHPAGE_NUMPLACES);
    if ( pPage->pointing.bHasPointed
        && (!bHadPointed || pPage->pointing.pointedPlace != previousPlace) )
    {
        // The mark moved to another place: a set before that no longer blocks using it.
        pPage->bSuppressUse = false;
    }

    return JONESHEALTHPAGE_RESULT_NONE;
}
