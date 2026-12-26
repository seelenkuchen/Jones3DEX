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
static int sithHealthChoice_request;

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
    sithHealthChoice_item    = sithHealthChoice_IsValidItem(itemId) ? itemId : 0;
    sithHealthChoice_request = 0;
}

void sithHealthChoice_Reset(void)
{
    sithHealthChoice_item    = 0;
    sithHealthChoice_request = 0;
}

// Added: stores the chosen item, with an invalid id becoming automatic.
void sithHealthChoice_Set(int itemId)
{
    sithHealthChoice_item = sithHealthChoice_IsValidItem(itemId) ? itemId : 0;
}

void sithHealthChoice_SetActive(bool bActive)
{
    sithHealthChoice_bActive = bActive;
    if ( !bActive )
    {
        sithHealthChoice_request = 0;
    }
}

bool sithHealthChoice_IsActive(void)
{
    return sithHealthChoice_bActive;
}

// Added: one-shot use request, ignored while inactive or invalid.
void sithHealthChoice_RequestUse(int itemId)
{
    if ( !sithHealthChoice_bActive || !sithHealthChoice_IsValidItem(itemId) )
    {
        return;
    }

    sithHealthChoice_request = itemId;
}

// Added: returns and clears the use request.
int sithHealthChoice_TakeUseRequest(void)
{
    const int itemId = sithHealthChoice_request;
    sithHealthChoice_request = 0;
    return itemId;
}
