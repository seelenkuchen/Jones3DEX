// Added: the new inventory row's HUD widget; see JonesItemRowWidget.h. The game layer keeps the
// row state, slide offset and close progress; this file snaps the layout rectangles to whole
// pixels, makes the square frames and shaded item pictures ahead and draws the row with the
// weapon wheel's shared palette and hint helpers.
#include <Jones3D/Platform/Babylon/JonesItemRowWidget.h>

#include <Jones3D/Display/JonesHudIcons.h>
#include <Jones3D/Display/JonesItemRowBackdrop.h>
#include <Jones3D/Display/JonesItemRowLayout.h>
#include <Jones3D/Display/JonesItemRowMenu.h>
#include <Jones3D/Platform/Babylon/JonesHudItemNames.h>
#include <Jones3D/Platform/Babylon/JonesItemRowHint.h>
#include <Jones3D/Platform/Babylon/JonesItemRowShapes.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <babylon/image/Image.h>
#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace
{
    using namespace JonesWeaponWheelLayout;
    using namespace JonesWeaponWheelCanvas;

    constexpr float kCanvasHeight       = JONESITEMROWLAYOUT_CANVAS_HEIGHT;
    constexpr float kIconScale          = 0.62f;
    constexpr float kNameGapBelowFrame  = 8.0f;
    constexpr float kNameMaxWidth       = 280.0f;
    constexpr float kNameSideMargin     = 16.0f;
    constexpr float kEdgeFadeWidth      = 80.0f;
    constexpr float kFrameStroke        = 1.2f;
    constexpr float kFrameStrokeHot     = 2.4f;
    constexpr float kNormalFrameAlpha   = 0.85f;
    constexpr int   kImagesPerPrepare   = 2;

    struct RowIconSlot
    {
        int menuId = -1;
        IconCache icons[2];
    };

    struct RowCache
    {
        bool bValidScale = false;
        float pixelScale = 0.0f;
        bool bValidGeneration = false;
        std::uint32_t iconGeneration = 0;
        CachedShape frameNormal;
        CachedShape frameSelected;
        RowIconSlot icons[JONESITEMROW_MAX_ITEMS];
        CentreTextCache centreText;
    };

    RowCache g_cache;
    ImageStats g_stats;
    babylon::ui::ImageId g_backgroundId = 0;
    bool g_bBackgroundAttempted = false;
    bool g_bWasActive = false;
    std::uint32_t g_backgroundUploads = 0;
    std::uint32_t g_backgroundReleases = 0;

    struct RowGeometry
    {
        float canvasWidth = 640.0f;
        float pixelScale = 1.0f;
        float centerX = 320.0f;
    };

    RowGeometry MakeRowGeometry(float canvasWidth, float pixelScale)
    {
        RowGeometry geometry;
        geometry.pixelScale = NormalizeScale(pixelScale);
        geometry.canvasWidth = canvasWidth > 0.0f && std::isfinite(canvasWidth)
            ? canvasWidth : 640.0f;
        geometry.centerX = geometry.canvasWidth * 0.5f;
        return geometry;
    }

    babylon::ui::Rect SnapRect(const JonesItemRowRect& rect, float pixelScale)
    {
        const long x = std::lround(static_cast<double>(rect.x) * pixelScale);
        const long y = std::lround(static_cast<double>(rect.y) * pixelScale);
        const long w = std::max(1L, std::lround(static_cast<double>(rect.width) * pixelScale));
        const long h = std::max(1L, std::lround(static_cast<double>(rect.height) * pixelScale));
        return babylon::ui::Rect{
            static_cast<float>(x) / pixelScale,
            static_cast<float>(y) / pixelScale,
            static_cast<float>(w) / pixelScale,
            static_cast<float>(h) / pixelScale,
        };
    }

    bool CellRects(const JonesItemRow* pRow, int index, const RowGeometry& geometry,
        babylon::ui::Rect* pLayoutRect, babylon::ui::Rect* pRect)
    {
        JonesItemRowRect rect;
        if ( !pRow || !JonesItemRowLayout_GetRect(pRow->numItems, pRow->selectedIndex,
                JonesItemRowMenu_GetSlideOffset(), index, geometry.canvasWidth,
                kCanvasHeight, &rect) )
        {
            return false;
        }
        if ( pLayoutRect )
        {
            *pLayoutRect = babylon::ui::Rect{ rect.x, rect.y, rect.width, rect.height };
        }
        if ( pRect )
        {
            *pRect = SnapRect(rect, geometry.pixelScale);
        }
        return true;
    }

    float EdgeAlpha(const babylon::ui::Rect& rect, float canvasWidth)
    {
        // Added: the edge fade is measured in canvas units at every window scale.
        const float fade = kEdgeFadeWidth;
        if ( !(fade > 0.0f) )
        {
            return 1.0f;
        }
        const float centerX = rect.x + rect.width * 0.5f;
        const float distance = std::min(centerX, canvasWidth - centerX);
        return std::clamp(distance / fade, 0.0f, 1.0f);
    }

    bool SelectionRect(const JonesItemRow* pRow, const RowGeometry& geometry,
        babylon::ui::Rect* pRect)
    {
        if ( !pRow || pRow->numItems <= 0 || pRow->selectedIndex < 0
            || pRow->selectedIndex >= pRow->numItems )
        {
            return false;
        }
        JonesItemRowRect rect;
        if ( !JonesItemRowLayout_GetRect(pRow->numItems, pRow->selectedIndex, 0.0f,
                pRow->selectedIndex, geometry.canvasWidth, kCanvasHeight, &rect) )
        {
            return false;
        }
        if ( pRect )
        {
            *pRect = SnapRect(rect, geometry.pixelScale);
        }
        return true;
    }

    babylon::ui::Rect CellCountRect(const babylon::ui::Rect& cell)
    {
        const float margin = 4.0f;
        return babylon::ui::Rect{
            cell.x + cell.width * 0.5f,
            cell.y + cell.height * 0.5f,
            std::max(0.0f, cell.width * 0.5f - margin),
            std::max(0.0f, cell.height * 0.5f - margin),
        };
    }

    babylon::ui::Rect CellIconRect(const babylon::ui::Rect& cell, float pixelScale)
    {
        // Added: the picture follows the cell's current interpolated width instead of the two
        // fixed sizes, so it grows and shrinks with the cell during a slide.
        const float box = cell.width * kIconScale;
        const std::uint32_t pixels = PixelSize(box, pixelScale);
        return PixelRect(cell.x + cell.width * 0.5f, cell.y + cell.height * 0.5f,
            pixels, pixelScale);
    }

    std::string ResolveItemName(const JonesItemRowItem& item)
    {
        const char* pKey = item.pNameKey ? item.pNameKey
            : JonesHudItemNames_GetKey(item.inventoryId);
        if ( !pKey )
        {
            return std::string();
        }
        return JonesUiContext_ResolveString(pKey);
    }

    std::string ResolveNoUseText(void)
    {
        return JonesUiContext_ResolveString("JONES_STR_INV_NOUSE");
    }

    std::string FormatCount(int count)
    {
        if ( count <= 0 )
        {
            return std::string();
        }
        char aCount[16] = { 0 };
        std::snprintf(aCount, sizeof(aCount), "%d", count);
        return aCount;
    }

    void ReleaseAll(babylon::uirender::RenderPainter& painter)
    {
        ReleaseShape(painter, g_cache.frameNormal, g_stats);
        ReleaseShape(painter, g_cache.frameSelected, g_stats);
        for ( int slot = 0; slot < JONESITEMROW_MAX_ITEMS; ++slot )
        {
            for ( int kind = 0; kind < 2; ++kind )
            {
                ReleaseIcon(painter, g_cache.icons[slot].icons[kind], g_stats);
            }
            g_cache.icons[slot].menuId = -1;
        }
    }

    void ReleaseIcons(babylon::uirender::RenderPainter& painter)
    {
        for ( int slot = 0; slot < JONESITEMROW_MAX_ITEMS; ++slot )
        {
            for ( int kind = 0; kind < 2; ++kind )
            {
                ReleaseIcon(painter, g_cache.icons[slot].icons[kind], g_stats);
            }
            g_cache.icons[slot].menuId = -1;
        }
    }

    void EnsureCacheKeys(babylon::uirender::RenderPainter& painter, float pixelScale)
    {
        if ( !g_cache.bValidScale || g_cache.pixelScale != pixelScale )
        {
            ReleaseAll(painter);
            std::memset(&g_cache, 0, sizeof(g_cache));
            for ( int slot = 0; slot < JONESITEMROW_MAX_ITEMS; ++slot )
            {
                g_cache.icons[slot].menuId = -1;
            }
            g_cache.bValidScale = true;
            g_cache.pixelScale = pixelScale;
            g_cache.bValidGeneration = true;
            g_cache.iconGeneration = JonesHudIcons_GetGeneration();
            return;
        }

        const std::uint32_t generation = JonesHudIcons_GetGeneration();
        if ( !g_cache.bValidGeneration || g_cache.iconGeneration != generation )
        {
            ReleaseIcons(painter);
            g_cache.bValidGeneration = true;
            g_cache.iconGeneration = generation;
        }
    }

    RowIconSlot* FindIconSlot(int menuId, bool bCreate)
    {
        if ( menuId < 0 )
        {
            return nullptr;
        }
        RowIconSlot* pEmpty = nullptr;
        for ( int slot = 0; slot < JONESITEMROW_MAX_ITEMS; ++slot )
        {
            if ( g_cache.icons[slot].menuId == menuId )
            {
                return &g_cache.icons[slot];
            }
            if ( bCreate && pEmpty == nullptr && g_cache.icons[slot].menuId < 0 )
            {
                pEmpty = &g_cache.icons[slot];
            }
        }
        if ( bCreate && pEmpty )
        {
            pEmpty->menuId = menuId;
            pEmpty->icons[0].id = 0;
            pEmpty->icons[1].id = 0;
        }
        return pEmpty;
    }

    babylon::ui::ImageId CachedIconId(int menuId, bool bSelected)
    {
        const RowIconSlot* pSlot = FindIconSlot(menuId, false);
        return pSlot ? pSlot->icons[bSelected ? 1 : 0].id : 0;
    }

    void MakeFrameImage(babylon::uirender::RenderPainter& painter, bool bSelected,
        float pixelScale)
    {
        const float canvasSize = bSelected ? JONESITEMROWLAYOUT_SELECTED_SIZE
            : JONESITEMROWLAYOUT_CELL_SIZE;
        const std::uint32_t pixels = PixelSize(canvasSize, pixelScale);
        const float stroke = std::max(1.0f, std::floor(
            (bSelected ? kFrameStrokeHot : kFrameStroke) * pixelScale + 0.5f));
        const babylon::image::Image image = JonesItemRowShapes_MakeFrame(pixels, stroke);
        CachedShape& shape = bSelected ? g_cache.frameSelected : g_cache.frameNormal;
        shape.id = AddShape(painter, image, false, g_stats);
    }

    void MakeIconImage(babylon::uirender::RenderPainter& painter, const JonesItemRowItem& item,
        bool bSelected, float pixelScale)
    {
        RowIconSlot* pSlot = FindIconSlot(item.menuId, true);
        if ( !pSlot )
        {
            return;
        }
        IconCache& icon = pSlot->icons[bSelected ? 1 : 0];
        if ( icon.id != 0 )
        {
            return;
        }
        const JonesHudIconImage* pSource = JonesHudIcons_GetByMenuId(item.menuId);
        if ( !pSource )
        {
            return;
        }
        const float box = (bSelected ? JONESITEMROWLAYOUT_SELECTED_SIZE
            : JONESITEMROWLAYOUT_CELL_SIZE) * kIconScale;
        const std::uint32_t pixels = PixelSize(box, pixelScale);
        icon.id = AddShadedIcon(painter, pSource, pixels, g_stats);
    }

    void ReleaseBackground(babylon::uirender::RenderPainter* pPainter)
    {
        if ( g_backgroundId != 0 )
        {
            if ( pPainter )
            {
                pPainter->releaseImage(g_backgroundId);
            }
            g_backgroundId = 0;
            ++g_backgroundReleases;
        }
        g_bBackgroundAttempted = false;
        JonesItemRowBackdrop_Release();
    }

    void PrepareBackground(babylon::uirender::RenderPainter& painter)
    {
        if ( g_bBackgroundAttempted )
        {
            return;
        }
        g_bBackgroundAttempted = true;
        std::uint32_t width  = 0u;
        std::uint32_t height = 0u;
        const std::uint8_t* pPixels = JonesItemRowBackdrop_GetPixels(&width, &height);
        if ( !pPixels || width == 0u || height == 0u )
        {
            return;
        }
        babylon::image::Image image;
        image.width  = width;
        image.height = height;
        image.pixels.assign(pPixels,
            pPixels + static_cast<std::size_t>(width) * height * 4u);
        g_backgroundId = painter.addImage(image);
        if ( g_backgroundId != 0 )
        {
            ++g_backgroundUploads;
        }
    }

    bool IsActive(void)
    {
        return JonesItemRowMenu_IsActive();
    }

#ifdef J3D_TEST
    void DescribeCell(const JonesItemRow* pRow, int index, const RowGeometry& geometry,
        JonesItemRowCellForTest* pOut)
    {
        const JonesItemRowItem& item = pRow->aItems[index];
        babylon::ui::Rect layoutRect;
        babylon::ui::Rect rect;
        if ( !CellRects(pRow, index, geometry, &layoutRect, &rect) )
        {
            return;
        }
        pOut->index = index;
        pOut->rect = rect;
        pOut->bSelected = index == pRow->selectedIndex;
        pOut->bBlocked = item.bBlocked;
        pOut->count = item.count;
        pOut->edgeAlpha = EdgeAlpha(layoutRect, geometry.canvasWidth);
        pOut->iconAlpha = item.bBlocked ? kUnusableIconAlpha : kUsableIconAlpha;
        pOut->bLargeIcon = layoutRect.width > JONESITEMROWLAYOUT_CELL_SIZE + 0.001f;
        pOut->frameAlpha = kNormalFrameAlpha
            * (item.bBlocked ? kUnusableIconAlpha : 1.0f);
        pOut->countText = FormatCount(item.count);
        pOut->name = ResolveItemName(item);
        pOut->iconRect = CellIconRect(rect, geometry.pixelScale);
        pOut->countRect = CellCountRect(rect);
        pOut->bHasIconImage = CachedIconId(item.menuId, pOut->bLargeIcon) != 0;
        pOut->bHasFrameImage = g_cache.frameNormal.id != 0;
        if ( pOut->bSelected && item.bBlocked )
        {
            pOut->noUseText = ResolveNoUseText();
        }
    }
#endif
}

bool JonesItemRowWidget_WantsDraw(void)
{
    return IsActive();
}

bool JonesItemRowWidget_WantsPrepare(void)
{
    if ( IsActive() )
    {
        JonesHudIcons_Request();
        JonesHudIcons_RequestRow();
        return true;
    }
    if ( g_bWasActive || g_backgroundId != 0 )
    {
        return true;
    }
    std::uint32_t width = 0u;
    std::uint32_t height = 0u;
    return JonesItemRowBackdrop_GetPixels(&width, &height) != nullptr;
}

void JonesItemRowWidget_Prepare(JonesHudWidgetFrame& frame)
{
    const bool bActive = IsActive();
    const float pixelScale = NormalizeScale(frame.pixelScale);
    if ( !bActive )
    {
        if ( g_bWasActive || g_backgroundId != 0 )
        {
            ReleaseBackground(&frame.painter);
        }
        g_bWasActive = false;
        return;
    }

    if ( !g_bWasActive )
    {
        g_bWasActive = true;
        g_bBackgroundAttempted = false;
    }
    PrepareBackground(frame.painter);

    EnsureCacheKeys(frame.painter, pixelScale);
    const RowGeometry geometry = MakeRowGeometry(frame.canvasWidth, pixelScale);

    const JonesItemRow* pRow = JonesItemRowMenu_GetRow();
    std::string selectedName;
    if ( pRow && pRow->selectedIndex >= 0 && pRow->selectedIndex < pRow->numItems )
    {
        selectedName = ResolveItemName(pRow->aItems[pRow->selectedIndex]);
    }
    const float nameWidth = std::min(kNameMaxWidth,
        std::max(1.0f, geometry.canvasWidth - kNameSideMargin * 2.0f));
    PrepareCentreFonts(frame, g_cache.centreText,
        selectedName.empty() ? nullptr : selectedName.c_str(), nameWidth);
    JonesItemRowHeaderView_Prepare(frame);
    JonesItemRowHint_Prepare(frame);

    int added = 0;
    if ( g_cache.frameNormal.id == 0 && added < kImagesPerPrepare )
    {
        MakeFrameImage(frame.painter, false, pixelScale);
        ++added;
    }
    if ( g_cache.frameSelected.id == 0 && added < kImagesPerPrepare )
    {
        MakeFrameImage(frame.painter, true, pixelScale);
        ++added;
    }

    if ( pRow && pRow->selectedIndex >= 0 && pRow->selectedIndex < pRow->numItems )
    {
        // Added: the selected item's pictures are made first, then its neighbours outwards.
        const int selected = pRow->selectedIndex;
        for ( int distance = 0; distance < pRow->numItems && added < kImagesPerPrepare;
            ++distance )
        {
            const int aIndices[2] = { selected - distance, selected + distance };
            const int numIndices = distance == 0 ? 1 : 2;
            for ( int side = 0; side < numIndices && added < kImagesPerPrepare; ++side )
            {
                const int i = aIndices[side];
                if ( i < 0 || i >= pRow->numItems )
                {
                    continue;
                }
                for ( int kind = 0; kind < 2 && added < kImagesPerPrepare; ++kind )
                {
                    const bool bLarge = kind == 1;
                    RowIconSlot* pSlot = FindIconSlot(pRow->aItems[i].menuId, true);
                    if ( pSlot && pSlot->icons[kind].id != 0 )
                    {
                        continue;
                    }
                    const std::size_t before = g_stats.imagesMade;
                    MakeIconImage(frame.painter, pRow->aItems[i], bLarge, pixelScale);
                    if ( g_stats.imagesMade != before )
                    {
                        ++added;
                    }
                }
            }
        }
    }
}

void JonesItemRowWidget_Draw(JonesHudWidgetFrame& frame)
{
    if ( !IsActive() )
    {
        return;
    }
    const float fade = 1.0f - JonesItemRowMenu_GetCloseProgress();
    if ( !(fade > 0.0f) )
    {
        return;
    }

    const float pixelScale = NormalizeScale(frame.pixelScale);
    const RowGeometry geometry = MakeRowGeometry(frame.canvasWidth, pixelScale);
    babylon::uirender::RenderPainter& painter = frame.painter;
    const JonesItemRow* pRow = JonesItemRowMenu_GetRow();
    const JonesItemRowHeader* pHeader = JonesItemRowMenu_GetHeader();

    // The paused picture once stretched over the canvas, then the darkening layer.
    if ( g_backgroundId != 0 )
    {
        const babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f, fade };
        painter.drawImage(g_backgroundId,
            babylon::ui::Rect{ 0.0f, 0.0f, geometry.canvasWidth, kCanvasHeight }, tint);
    }
    babylon::ui::Color darken = JonesWeaponWheelHint::kBackdrop;
    darken.a = g_backgroundId != 0 ? 0.35f * fade : 0.55f * fade;
    painter.fillRect(babylon::ui::Rect{ 0.0f, 0.0f, geometry.canvasWidth, kCanvasHeight },
        darken);

    // Header: money and treasures on the left, health bar on the right.
    JonesItemRowHeaderView_Draw(frame, pHeader, geometry.canvasWidth, pixelScale, fade);

    const int numItems = pRow ? pRow->numItems : 0;
    if ( !pRow || numItems <= 0 )
    {
        const char* pEmpty = JonesUiText_Get("No items");
        const std::string emptyText = pEmpty ? pEmpty : "";
        const babylon::ui::Rect rect{ 0.0f,
            JONESITEMROWLAYOUT_ROW_CENTER_Y - 20.0f, geometry.canvasWidth, 40.0f };
        babylon::ui::FontId font = g_cache.centreText.nameFont != 0
            ? g_cache.centreText.nameFont : frame.font;
        JonesWeaponWheelHint::DrawText(painter, font, emptyText, rect,
            babylon::ui::TextAlign::Center, JonesWeaponWheelCanvas::kNameTint, fade);
        JonesItemRowHint_Draw(frame, fade);
        return;
    }

    const int selectedIndex = pRow->selectedIndex;
    const babylon::ui::FontId countFont = g_cache.centreText.countFont != 0
        ? g_cache.centreText.countFont : frame.font;

    // Every item is drawn at its interpolated rectangle with the normal frame; the bright
    // selected frame stays fixed at the middle on top.
    for ( int i = 0; i < numItems; ++i )
    {
        babylon::ui::Rect layoutRect;
        babylon::ui::Rect rect;
        if ( !CellRects(pRow, i, geometry, &layoutRect, &rect) )
        {
            continue;
        }
        if ( rect.x + rect.width <= 0.0f || rect.x >= geometry.canvasWidth )
        {
            continue;
        }

        const JonesItemRowItem& item = pRow->aItems[i];
        const float edge = EdgeAlpha(layoutRect, geometry.canvasWidth);
        const float alpha = fade * edge;
        if ( !(alpha > 0.0f) )
        {
            continue;
        }

        const float itemDim = item.bBlocked ? kUnusableIconAlpha : 1.0f;
        babylon::ui::Color fill = JonesWeaponWheelCanvas::kDiscTint;
        fill.a = JonesWeaponWheelCanvas::kDiscTint.a * alpha * itemDim;
        painter.fillRect(rect, fill);

        if ( g_cache.frameNormal.id != 0 )
        {
            babylon::ui::Color tint = JonesWeaponWheelCanvas::kOutlineTint;
            tint.a = kNormalFrameAlpha * alpha * itemDim;
            painter.drawImage(g_cache.frameNormal.id, rect, tint);
        }

        const bool bLarge = layoutRect.width > JONESITEMROWLAYOUT_CELL_SIZE + 0.001f;
        const babylon::ui::ImageId iconId = CachedIconId(item.menuId, bLarge);
        if ( iconId != 0 )
        {
            const babylon::ui::Rect iconRect = CellIconRect(rect, pixelScale);
            babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f,
                (item.bBlocked ? kUnusableIconAlpha : kUsableIconAlpha) * alpha };
            painter.drawImage(iconId, iconRect, tint);
        }

        if ( countFont != 0 && item.count > 0 )
        {
            const std::string countText = FormatCount(item.count);
            babylon::ui::Color tint = JonesWeaponWheelCanvas::kCountTint;
            tint.a *= alpha * (item.bBlocked ? kUnusableIconAlpha : 1.0f);
            painter.drawText(countFont, countText, CellCountRect(rect),
                babylon::ui::TextAlign::Right, tint);
        }
    }

    babylon::ui::Rect selectedRect;
    const bool bHasSelection = SelectionRect(pRow, geometry, &selectedRect);
    if ( bHasSelection )
    {
        const bool bSelectedBlocked = pRow->aItems[selectedIndex].bBlocked;
        const float selectionDim = bSelectedBlocked ? kUnusableIconAlpha : 1.0f;
        babylon::ui::Color fill = JonesWeaponWheelCanvas::kPointedFillTint;
        fill.a = 0.24f * fade * selectionDim;
        painter.fillRect(selectedRect, fill);
        if ( g_cache.frameSelected.id != 0 )
        {
            babylon::ui::Color tint = JonesWeaponWheelCanvas::kPointedFillTint;
            tint.a = fade * selectionDim;
            painter.drawImage(g_cache.frameSelected.id, selectedRect, tint);
        }
    }

    // Selected item's name below the fixed frame, with the game's no-use line when blocked.
    if ( selectedIndex >= 0 && selectedIndex < numItems && bHasSelection )
    {
        const JonesItemRowItem& selected = pRow->aItems[selectedIndex];
        const std::string name = ResolveItemName(selected);
        if ( !name.empty() )
        {
            const float nameWidth = std::min(kNameMaxWidth,
                std::max(1.0f, geometry.canvasWidth - kNameSideMargin * 2.0f));
            const float centerX = selectedRect.x + selectedRect.width * 0.5f;
            const float topY = selectedRect.y + selectedRect.height + kNameGapBelowFrame;
            const std::string noUse = selected.bBlocked ? ResolveNoUseText()
                : std::string();
            JonesItemRowNameView_Draw(frame, g_cache.centreText, name.c_str(),
                noUse.empty() ? nullptr : noUse.c_str(), selected.bBlocked, centerX, topY,
                nameWidth, fade);
        }
    }

    JonesItemRowHint_Draw(frame, fade);
}

void JonesItemRowWidget_Reset(void)
{
    // The host drops the painter with it, so only forget the ids and cache keys here.
    std::memset(&g_cache, 0, sizeof(g_cache));
    for ( int slot = 0; slot < JONESITEMROW_MAX_ITEMS; ++slot )
    {
        g_cache.icons[slot].menuId = -1;
    }
    g_stats.segmentBytes = 0;
    g_backgroundId = 0;
    g_bBackgroundAttempted = false;
    g_bWasActive = false;
    JonesItemRowBackdrop_Release();
    JonesItemRowHeaderView_Reset();
    JonesItemRowHint_Reset();
}

#ifdef J3D_TEST
float JonesItemRowWidget_GetOpacityForTest(void)
{
    return 1.0f - JonesItemRowMenu_GetCloseProgress();
}

std::size_t JonesItemRowWidget_DescribeForTest(float canvasWidth, float pixelScale,
    JonesItemRowCellForTest* pOut, std::size_t maxCells)
{
    if ( !pOut || maxCells == 0u )
    {
        return 0u;
    }
    const JonesItemRow* pRow = JonesItemRowMenu_GetRow();
    if ( !pRow || pRow->numItems <= 0 )
    {
        return 0u;
    }
    const RowGeometry geometry = MakeRowGeometry(canvasWidth, pixelScale);
    const int count = std::min(pRow->numItems, static_cast<int>(maxCells));
    for ( int i = 0; i < count; ++i )
    {
        DescribeCell(pRow, i, geometry, &pOut[i]);
    }
    return static_cast<std::size_t>(count);
}

bool JonesItemRowWidget_DescribeEmptyForTest(float canvasWidth, float pixelScale,
    std::string* pText, babylon::ui::Rect* pRect)
{
    const JonesItemRow* pRow = JonesItemRowMenu_GetRow();
    if ( pRow && pRow->numItems > 0 )
    {
        return false;
    }
    const RowGeometry geometry = MakeRowGeometry(canvasWidth, pixelScale);
    if ( pText )
    {
        const char* pEmpty = JonesUiText_Get("No items");
        *pText = pEmpty ? pEmpty : "";
    }
    if ( pRect )
    {
        *pRect = babylon::ui::Rect{ 0.0f, JONESITEMROWLAYOUT_ROW_CENTER_Y - 20.0f,
            geometry.canvasWidth, 40.0f };
    }
    return true;
}

bool JonesItemRowWidget_DescribeHighlightForTest(float canvasWidth, float pixelScale,
    babylon::ui::Rect* pRect, bool* pHasImage)
{
    const JonesItemRow* pRow = JonesItemRowMenu_GetRow();
    const RowGeometry geometry = MakeRowGeometry(canvasWidth, pixelScale);
    babylon::ui::Rect rect;
    if ( !SelectionRect(pRow, geometry, &rect) )
    {
        return false;
    }
    if ( pRect )
    {
        *pRect = rect;
    }
    if ( pHasImage )
    {
        *pHasImage = g_cache.frameSelected.id != 0;
    }
    return true;
}

JonesItemRowNameForTest JonesItemRowWidget_NameForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const char* pName, float centerX, float topY, float maxWidth)
{
    return JonesItemRowNameView_NameForTest(painter, font, pName, centerX, topY, maxWidth);
}

std::size_t JonesItemRowWidget_ImagesMadeForTest(void)
{
    return g_stats.imagesMade;
}

std::size_t JonesItemRowWidget_ImagesReleasedForTest(void)
{
    return g_stats.imagesReleased;
}

std::uint32_t JonesItemRowWidget_BackgroundUploadsForTest(void)
{
    return g_backgroundUploads;
}

std::uint32_t JonesItemRowWidget_BackgroundReleasesForTest(void)
{
    return g_backgroundReleases;
}

bool JonesItemRowWidget_HasBackgroundForTest(void)
{
    return g_backgroundId != 0;
}

void JonesItemRowWidget_ResetStatsForTest(void)
{
    g_stats.imagesMade = 0;
    g_stats.imagesReleased = 0;
    g_stats.segmentBytes = 0;
    g_backgroundUploads = 0;
    g_backgroundReleases = 0;
}
#endif
