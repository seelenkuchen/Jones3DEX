// Added: the weapon wheel's healing item choice; see sithHealthChoice.h. It holds no game
// state and validates every id, so a damaged save can never leave an invalid choice.
#include "sithHealthChoice.h"

const int sithHealthChoice_aItems[SITHHEALTHCHOICE_NUMITEMS] =
{
    39, // Herbs small
    49, // Health pack small
    38, // Herbs big
    48, // Health pack big
    SITHHEALTHCHOICE_POISONKIT, // Poison kit
};

static int sithHealthChoice_item;
static bool sithHealthChoice_bActive;

bool sithHealthChoice_IsValidItem(int itemId)
{
    for ( size_t i = 0u; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        if ( sithHealthChoice_aItems[i] == itemId )
        {
            return true;
        }
    }
    return false;
}

int sithHealthChoice_Get(void)
{
    return sithHealthChoice_IsValidItem(sithHealthChoice_item) ? sithHealthChoice_item : 0;
}

void sithHealthChoice_Restore(int itemId)
{
    sithHealthChoice_item = sithHealthChoice_IsValidItem(itemId) ? itemId : 0;
}

void sithHealthChoice_Reset(void)
{
    sithHealthChoice_item = 0;
}

void sithHealthChoice_SetActive(bool bActive)
{
    sithHealthChoice_bActive = bActive;
}

bool sithHealthChoice_IsActive(void)
{
    return sithHealthChoice_bActive;
}

int sithHealthChoice_GetNext(const bool* pabOwned)
{
    const int current = sithHealthChoice_Get();
    size_t start = 0u;
    if ( current != 0 )
    {
        for ( size_t i = 0u; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
        {
            if ( sithHealthChoice_aItems[i] == current )
            {
                start = i + 1u;
                break;
            }
        }
    }

    if ( pabOwned )
    {
        for ( size_t i = start; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
        {
            if ( pabOwned[i] )
            {
                return sithHealthChoice_aItems[i];
            }
        }
    }

    return 0;
}

void sithHealthChoice_Step(const bool* pabOwned)
{
    sithHealthChoice_item = sithHealthChoice_GetNext(pabOwned);
}
