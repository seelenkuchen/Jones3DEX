// Added: the item icon maker's carried row-item bookkeeping; see JonesHudIconsRow.h.
#include "JonesHudIconsRow.h"

#include <string.h>

static bool JonesHudIconsRow_HasImage(const JonesHudIconsRowEntry* pEntry)
{
    return pEntry && pEntry->image.pPixels && pEntry->image.width > 0u
        && pEntry->image.height > 0u;
}

void JonesHudIconsRow_Clear(JonesHudIconsRowSet* pSet)
{
    if ( !pSet )
    {
        return;
    }

    for ( size_t i = 0; i < pSet->numEntries; ++i )
    {
        JonesHudIconImage_Free(&pSet->aEntries[i].image);
    }
    memset(pSet, 0, sizeof(*pSet));
}

bool JonesHudIconsRow_Sync(JonesHudIconsRowSet* pSet,
    const JonesItemRowItem* aCarried, size_t numCarried)
{
    if ( !pSet )
    {
        return false;
    }

    JonesHudIconsRowEntry aNew[JONESHUDICONSROW_MAX_ENTRIES];
    memset(aNew, 0, sizeof(aNew));
    bool aUsed[JONESHUDICONSROW_MAX_ENTRIES];
    memset(aUsed, 0, sizeof(aUsed));
    size_t newCount = 0;
    bool bImageRemoved = false;

    for ( size_t i = 0; i < numCarried && aCarried && newCount < JONESHUDICONSROW_MAX_ENTRIES; ++i )
    {
        size_t oldIndex = pSet->numEntries;
        for ( size_t j = 0; j < pSet->numEntries; ++j )
        {
            if ( !aUsed[j]
                && pSet->aEntries[j].menuId == aCarried[i].menuId
                && pSet->aEntries[j].inventoryId == aCarried[i].inventoryId )
            {
                oldIndex = j;
                break;
            }
        }

        if ( oldIndex < pSet->numEntries )
        {
            aUsed[oldIndex] = true;
            aNew[newCount++] = pSet->aEntries[oldIndex];
            memset(&pSet->aEntries[oldIndex], 0, sizeof(pSet->aEntries[oldIndex]));
        }
        else
        {
            aNew[newCount].menuId      = aCarried[i].menuId;
            aNew[newCount].inventoryId = aCarried[i].inventoryId;
            ++newCount;
        }
    }

    for ( size_t j = 0; j < pSet->numEntries; ++j )
    {
        if ( aUsed[j] )
        {
            continue;
        }
        if ( JonesHudIconsRow_HasImage(&pSet->aEntries[j]) )
        {
            bImageRemoved = true;
        }
        JonesHudIconImage_Free(&pSet->aEntries[j].image);
    }

    memset(pSet, 0, sizeof(*pSet));
    for ( size_t i = 0; i < newCount; ++i )
    {
        pSet->aEntries[i] = aNew[i];
    }
    pSet->numEntries = newCount;
    return bImageRemoved;
}

size_t JonesHudIconsRow_SelectPending(const JonesHudIconsRowSet* pSet,
    size_t* pOutIndices, size_t maxIndices)
{
    if ( !pSet || !pOutIndices || maxIndices == 0 )
    {
        return 0;
    }

    size_t count = 0;
    for ( size_t i = 0; i < pSet->numEntries && count < maxIndices; ++i )
    {
        const JonesHudIconsRowEntry* pEntry = &pSet->aEntries[i];
        if ( !JonesHudIconsRow_HasImage(pEntry) && !pEntry->bOmitted )
        {
            pOutIndices[count++] = i;
        }
    }
    return count;
}

JonesHudIconsRowEntry* JonesHudIconsRow_Get(JonesHudIconsRowSet* pSet, size_t index)
{
    if ( !pSet || index >= pSet->numEntries )
    {
        return NULL;
    }
    return &pSet->aEntries[index];
}

void JonesHudIconsRow_SetImage(JonesHudIconsRowSet* pSet, size_t index,
    JonesHudIconImage* pImage)
{
    JonesHudIconsRowEntry* pEntry = JonesHudIconsRow_Get(pSet, index);
    if ( !pEntry || !pImage )
    {
        return;
    }

    JonesHudIconImage_Free(&pEntry->image);
    pEntry->image    = *pImage;
    pEntry->bOmitted = false;
    memset(pImage, 0, sizeof(*pImage));
}

void JonesHudIconsRow_MarkOmitted(JonesHudIconsRowSet* pSet, size_t index)
{
    JonesHudIconsRowEntry* pEntry = JonesHudIconsRow_Get(pSet, index);
    if ( pEntry )
    {
        pEntry->bOmitted = true;
    }
}

const JonesHudIconImage* JonesHudIconsRow_GetImageByMenu(const JonesHudIconsRowSet* pSet,
    int menuId)
{
    if ( !pSet )
    {
        return NULL;
    }

    for ( size_t i = 0; i < pSet->numEntries; ++i )
    {
        const JonesHudIconsRowEntry* pEntry = &pSet->aEntries[i];
        if ( pEntry->menuId == menuId && JonesHudIconsRow_HasImage(pEntry) )
        {
            return &pEntry->image;
        }
    }
    return NULL;
}

const JonesHudIconImage* JonesHudIconsRow_GetImageByInventory(const JonesHudIconsRowSet* pSet,
    int inventoryId)
{
    if ( !pSet )
    {
        return NULL;
    }

    for ( size_t i = 0; i < pSet->numEntries; ++i )
    {
        const JonesHudIconsRowEntry* pEntry = &pSet->aEntries[i];
        if ( pEntry->inventoryId == inventoryId && JonesHudIconsRow_HasImage(pEntry) )
        {
            return &pEntry->image;
        }
    }
    return NULL;
}
