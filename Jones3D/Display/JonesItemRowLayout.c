// Added: the new inventory item row's one-line layout; see JonesItemRowLayout.h.
#include "JonesItemRowLayout.h"

#include <math.h>
#include <stddef.h>

typedef struct sJonesItemRowMetrics
{
    float cellSize;
    float selectedSize;
    float gap;
    float centerY;
} JonesItemRowMetrics;

static bool JonesItemRowLayout_ComputeMetrics(float canvasWidth, float canvasHeight,
    JonesItemRowMetrics* pMetrics)
{
    if ( !pMetrics || !(canvasWidth > 0.0f) || !(canvasHeight > 0.0f)
        || !isfinite(canvasWidth) || !isfinite(canvasHeight) )
    {
        return false;
    }

    const float scale = canvasHeight / JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    pMetrics->cellSize     = JONESITEMROWLAYOUT_CELL_SIZE * scale;
    pMetrics->selectedSize = JONESITEMROWLAYOUT_SELECTED_SIZE * scale;
    pMetrics->gap          = JONESITEMROWLAYOUT_GAP * scale;
    pMetrics->centerY      = JONESITEMROWLAYOUT_ROW_CENTER_Y * scale;
    return true;
}

static bool JonesItemRowLayout_Validate(int itemCount, int selectedIndex, float slideOffset,
    float canvasWidth, float canvasHeight, JonesItemRowMetrics* pMetrics)
{
    if ( itemCount <= 0 || selectedIndex < 0 || selectedIndex >= itemCount
        || !isfinite(slideOffset)
        || !JonesItemRowLayout_ComputeMetrics(canvasWidth, canvasHeight, pMetrics) )
    {
        return false;
    }
    return true;
}

bool JonesItemRowLayout_GetRect(int itemCount, int selectedIndex, float slideOffset,
    int itemIndex, float canvasWidth, float canvasHeight, JonesItemRowRect* pRect)
{
    JonesItemRowMetrics metrics;
    if ( itemIndex < 0 || itemIndex >= itemCount
        || !JonesItemRowLayout_Validate(itemCount, selectedIndex, slideOffset, canvasWidth,
            canvasHeight, &metrics) )
    {
        return false;
    }

    const float centerX = canvasWidth * 0.5f
        + slideOffset * (metrics.cellSize + metrics.gap);
    const int relative = itemIndex - selectedIndex;
    const float size = relative == 0 ? metrics.selectedSize : metrics.cellSize;
    float x = centerX;

    if ( relative != 0 )
    {
        const int absRelative = relative > 0 ? relative : -relative;
        float distance = (metrics.selectedSize + metrics.cellSize) * 0.5f + metrics.gap;
        distance += (float)(absRelative - 1) * (metrics.cellSize + metrics.gap);
        x += relative > 0 ? distance : -distance;
    }

    if ( pRect )
    {
        pRect->x      = x - size * 0.5f;
        pRect->y      = metrics.centerY - size * 0.5f;
        pRect->width  = size;
        pRect->height = size;
    }
    return true;
}

int JonesItemRowLayout_HitTest(int itemCount, int selectedIndex, float slideOffset,
    float canvasWidth, float canvasHeight, float pointerX, float pointerY)
{
    JonesItemRowMetrics metrics;
    if ( !JonesItemRowLayout_Validate(itemCount, selectedIndex, slideOffset, canvasWidth,
            canvasHeight, &metrics)
        || !isfinite(pointerX) || !isfinite(pointerY)
        || pointerX < 0.0f || pointerX >= canvasWidth
        || pointerY < 0.0f || pointerY >= canvasHeight )
    {
        return -1;
    }

    for ( int i = 0; i < itemCount; ++i )
    {
        JonesItemRowRect rect;
        if ( !JonesItemRowLayout_GetRect(itemCount, selectedIndex, slideOffset, i,
                canvasWidth, canvasHeight, &rect) )
        {
            continue;
        }
        if ( pointerX >= rect.x && pointerX < rect.x + rect.width
            && pointerY >= rect.y && pointerY < rect.y + rect.height )
        {
            return i;
        }
    }
    return -1;
}
