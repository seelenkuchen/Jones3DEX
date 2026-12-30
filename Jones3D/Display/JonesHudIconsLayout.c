// Added: the fixed 6 x 3 HUD icon pass layout; see JonesHudIconsLayout.h.
#include "JonesHudIconsLayout.h"

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <math.h>
#include <stddef.h>
#include <string.h>

#define JONESHUDICONS_ATTEMPTS 64
#define JONESHUDICONS_RADIUS_ATTEMPTS 32u

// Added: the trial grid at 4:3: scale factor 2.6 over a 0.02 unit cell gives the 6 x 3 layout
// around the HUD camera's view. Cells are projected from their plane corners so they tile, and
// one model radius, shrunk from 0.95 of the cell half-size until every model cube projects
// inside its own cell, scales all the models.
static const float JonesHudIcons_kLayoutScale = 2.6f;
static const float JonesHudIcons_kBaseSpacing = 0.02f;
static const float JonesHudIcons_kBaseX       = -0.05f;
static const float JonesHudIcons_kBaseY       = 0.01f;
static const float JonesHudIcons_kBaseZ       = 0.03f;

// Added: projects the four corners of a cell in the plane y = centerY and gives its half-open
// pixel rectangle. The plane rectangles tile on the screen; false when a corner is behind the
// HUD camera or off the screen.
static bool JonesHudIcons_ProjectCell(const rdCamera* pHudCamera, float centerX, float centerY,
    float centerZ, float halfSize, uint32_t width, uint32_t height, uint32_t aRect[4])
{
    float minX = 0.0f;
    float maxX = 0.0f;
    float minY = 0.0f;
    float maxY = 0.0f;
    bool bFirst = true;

    for ( size_t corner = 0; corner < 4u; ++corner )
    {
        rdVector3 point;
        point.x = centerX + ((corner & 1u) ? halfSize : -halfSize);
        point.y = centerY;
        point.z = centerZ + ((corner & 2u) ? halfSize : -halfSize);

        rdVector3 view;
        rdMatrix_TransformPoint34(&view, &point, &pHudCamera->viewMatrix);
        if ( view.y <= 0.0f )
        {
            return false;
        }

        rdVector3 screen;
        pHudCamera->pfProject(&screen, &view);
        if ( screen.x < 0.0f || screen.y < 0.0f
            || screen.x > (float)width || screen.y > (float)height )
        {
            return false;
        }

        if ( bFirst )
        {
            minX = maxX = screen.x;
            minY = maxY = screen.y;
            bFirst = false;
        }
        else
        {
            if ( screen.x < minX )
            {
                minX = screen.x;
            }
            if ( screen.x > maxX )
            {
                maxX = screen.x;
            }
            if ( screen.y < minY )
            {
                minY = screen.y;
            }
            if ( screen.y > maxY )
            {
                maxY = screen.y;
            }
        }
    }

    if ( bFirst )
    {
        return false;
    }

    // Half-open pixel rectangles with floor boundaries; the tiling plane cells share no pixel.
    const int32_t x0 = (int32_t)floorf(minX);
    const int32_t y0 = (int32_t)floorf(minY);
    const int32_t x1 = (int32_t)floorf(maxX);
    const int32_t y1 = (int32_t)floorf(maxY);
    if ( x0 < 0 || y0 < 0 || x1 <= x0 || y1 <= y0
        || x1 > (int32_t)width || y1 > (int32_t)height )
    {
        return false;
    }

    aRect[0] = (uint32_t)x0;
    aRect[1] = (uint32_t)y0;
    aRect[2] = (uint32_t)(x1 - x0);
    aRect[3] = (uint32_t)(y1 - y0);
    return true;
}

// Added: true when every cube of this half-size around each cell's centre is in front of the HUD
// camera and projects inside that cell's pixel rectangle.
static bool JonesHudIcons_CubeFits(const rdCamera* pHudCamera,
    const float aCenters[JONESHUDICONS_NUM][3], const uint32_t aRects[JONESHUDICONS_NUM][4],
    float halfSize)
{
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        float minX = 0.0f;
        float maxX = 0.0f;
        float minY = 0.0f;
        float maxY = 0.0f;
        bool bFirst = true;
        for ( size_t corner = 0; corner < 8u; ++corner )
        {
            rdVector3 point;
            point.x = aCenters[i][0] + ((corner & 1u) ? halfSize : -halfSize);
            point.y = aCenters[i][1] + ((corner & 2u) ? halfSize : -halfSize);
            point.z = aCenters[i][2] + ((corner & 4u) ? halfSize : -halfSize);

            rdVector3 view;
            rdMatrix_TransformPoint34(&view, &point, &pHudCamera->viewMatrix);
            if ( view.y <= 0.0f )
            {
                return false;
            }

            rdVector3 screen;
            pHudCamera->pfProject(&screen, &view);
            if ( bFirst )
            {
                minX = maxX = screen.x;
                minY = maxY = screen.y;
                bFirst = false;
            }
            else
            {
                if ( screen.x < minX )
                {
                    minX = screen.x;
                }
                if ( screen.x > maxX )
                {
                    maxX = screen.x;
                }
                if ( screen.y < minY )
                {
                    minY = screen.y;
                }
                if ( screen.y > maxY )
                {
                    maxY = screen.y;
                }
            }
        }

        if ( bFirst )
        {
            return false;
        }

        const float left   = (float)aRects[i][0];
        const float top    = (float)aRects[i][1];
        const float right  = left + (float)aRects[i][2];
        const float bottom = top + (float)aRects[i][3];
        if ( minX < left || maxX > right || minY < top || maxY > bottom )
        {
            return false;
        }
    }

    return true;
}

bool JonesHudIconsLayout_Compute(const rdCamera* pHudCamera, uint32_t width, uint32_t height,
    float aCenters[JONESHUDICONS_NUM][3], uint32_t aRects[JONESHUDICONS_NUM][4],
    float* pOutRadius)
{
    const float spacing     = JonesHudIcons_kBaseSpacing * JonesHudIcons_kLayoutScale;
    const float startX      = JonesHudIcons_kBaseX * JonesHudIcons_kLayoutScale;
    const float startZ      = JonesHudIcons_kBaseZ * JonesHudIcons_kLayoutScale;
    const float minBaseX    = startX;
    const float maxBaseX    = startX + spacing * (float)(JONESHUDICONS_COLUMNS - 1u);
    const float minBaseZ    = startZ - spacing * (float)(JONESHUDICONS_ROWS - 1u);
    const float maxBaseZ    = startZ;
    const float centerX     = 0.5f * (minBaseX + maxBaseX);
    const float centerZ     = 0.5f * (minBaseZ + maxBaseZ);
    const float centerY     = JonesHudIcons_kBaseY;

    float shrink  = 1.0f;
    float halfSize = 0.0f;
    bool bCellsFit = false;
    for ( size_t attempt = 0; attempt < JONESHUDICONS_ATTEMPTS; ++attempt )
    {
        halfSize = 0.5f * spacing * shrink;
        bool bFit = true;
        for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
        {
            const uint32_t column = (uint32_t)i % JONESHUDICONS_COLUMNS;
            const uint32_t row    = (uint32_t)i / JONESHUDICONS_COLUMNS;
            const float baseX = startX + spacing * (float)column;
            const float baseZ = startZ - spacing * (float)row;
            const float x     = centerX + shrink * (baseX - centerX);
            const float z     = centerZ + shrink * (baseZ - centerZ);

            if ( !JonesHudIcons_ProjectCell(pHudCamera, x, centerY, z, halfSize, width, height,
                    aRects[i]) )
            {
                bFit = false;
                break;
            }

            aCenters[i][0] = x;
            aCenters[i][1] = centerY;
            aCenters[i][2] = z;
        }

        if ( bFit )
        {
            bCellsFit = true;
            break;
        }

        shrink *= 0.9f;
    }

    if ( !bCellsFit )
    {
        return false;
    }

    float radius = 0.95f * halfSize;
    for ( size_t attempt = 0; attempt < JONESHUDICONS_RADIUS_ATTEMPTS; ++attempt )
    {
        if ( radius <= 0.0f )
        {
            return false;
        }
        if ( JonesHudIcons_CubeFits(pHudCamera, aCenters, aRects, radius) )
        {
            *pOutRadius = radius;
            return true;
        }
        radius *= 0.95f;
    }

    return false;
}

