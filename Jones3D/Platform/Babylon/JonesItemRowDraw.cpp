// Added: the new inventory row's cell layers; see JonesItemRowDraw.h.
#include <Jones3D/Platform/Babylon/JonesItemRowDraw.h>

#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>

#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>

#ifdef J3D_TEST
#include <vector>
#endif

namespace
{
    using namespace JonesWeaponWheelCanvas;

#ifdef J3D_TEST
    std::vector<JonesItemRowDrawCallForTest> g_drawLog;

    void RecordDraw(int kind, int index, const babylon::ui::Rect& rect)
    {
        g_drawLog.push_back(JonesItemRowDrawCallForTest{ kind, index, rect });
    }
#else
    void RecordDraw(int, int, const babylon::ui::Rect&)
    {
    }
#endif

    bool Overlaps(const babylon::ui::Rect& a, const babylon::ui::Rect& b)
    {
        return a.x < b.x + b.width && b.x < a.x + a.width
            && a.y < b.y + b.height && b.y < a.y + a.height;
    }

    // Added: calls fn for every rectangle of rect outside the fixed selected rect, so no dark
    // fill or frame is ever drawn underneath the gold while the row slides.
    template <typename Fn>
    void ForEachOutsidePiece(const babylon::ui::Rect& rect, const babylon::ui::Rect* pHole,
        Fn&& fn)
    {
        if ( !(rect.width > 0.0f) || !(rect.height > 0.0f) )
        {
            return;
        }
        if ( !pHole || !Overlaps(rect, *pHole) )
        {
            fn(rect);
            return;
        }
        const float x0 = rect.x;
        const float y0 = rect.y;
        const float x1 = rect.x + rect.width;
        const float y1 = rect.y + rect.height;
        const float hx0 = std::max(x0, pHole->x);
        const float hy0 = std::max(y0, pHole->y);
        const float hx1 = std::min(x1, pHole->x + pHole->width);
        const float hy1 = std::min(y1, pHole->y + pHole->height);
        const auto piece = [&](float x, float y, float width, float height)
        {
            if ( width > 0.0f && height > 0.0f )
            {
                fn(babylon::ui::Rect{ x, y, width, height });
            }
        };
        piece(x0, y0, x1 - x0, hy0 - y0);
        piece(x0, hy1, x1 - x0, y1 - hy1);
        piece(x0, hy0, hx0 - x0, hy1 - hy0);
        piece(hx1, hy0, x1 - hx1, hy1 - hy0);
    }
}

void JonesItemRowDraw_Cells(babylon::uirender::RenderPainter& painter,
    const JonesItemRowDrawCell* aCells, std::size_t numCells,
    const JonesItemRowDrawSelection& selection,
    babylon::ui::ImageId frameNormal, babylon::ui::ImageId frameSelected,
    babylon::ui::FontId countFont, float fade)
{
    if ( !aCells || numCells == 0u || !(fade > 0.0f) )
    {
        return;
    }

    const babylon::ui::Rect* pSelection = selection.bShown ? &selection.rect : nullptr;

    // Added: the fixed selected fill and frame sit at the middle first, under every picture.
    if ( pSelection )
    {
        float fillAlpha = 1.0f;
        float outlineAlpha = 1.0f;
        SegmentAlphas(true, !selection.bBlocked, fillAlpha, outlineAlpha);
        babylon::ui::Color fill = SegmentFillTint(true);
        fill.a = fillAlpha * fade;
        painter.fillRect(selection.rect, fill);
        RecordDraw(JONESITEMROWDRAW_SELECTED_FILL, selection.index, selection.rect);
        if ( frameSelected != 0 )
        {
            babylon::ui::Color tint = kOutlineTint;
            tint.a = outlineAlpha * fade;
            painter.drawImage(frameSelected, selection.rect, tint);
            RecordDraw(JONESITEMROWDRAW_SELECTED_FRAME, selection.index, selection.rect);
        }
    }

    // Added: every cell's dark fill and normal frame stay outside the fixed selected cell.
    for ( std::size_t i = 0; i < numCells; ++i )
    {
        const JonesItemRowDrawCell& cell = aCells[i];
        if ( !(cell.alpha > 0.0f) )
        {
            continue;
        }
        float fillAlpha = 1.0f;
        float outlineAlpha = 1.0f;
        SegmentAlphas(false, !cell.bBlocked, fillAlpha, outlineAlpha);
        babylon::ui::Color fill = SegmentFillTint(false);
        fill.a = fillAlpha * cell.alpha;
        ForEachOutsidePiece(cell.rect, pSelection, [&](const babylon::ui::Rect& clip)
        {
            painter.fillRect(clip, fill);
            RecordDraw(JONESITEMROWDRAW_CELL_FILL, cell.index, clip);
        });

        if ( frameNormal != 0 )
        {
            babylon::ui::Color tint = kOutlineTint;
            tint.a = outlineAlpha * cell.alpha;
            ForEachOutsidePiece(cell.rect, pSelection, [&](const babylon::ui::Rect& clip)
            {
                painter.pushClip(clip);
                painter.drawImage(frameNormal, cell.rect, tint);
                painter.popClip();
                RecordDraw(JONESITEMROWDRAW_CELL_FRAME, cell.index, clip);
            });
        }
    }

    // Added: every moving picture and count is on top of the fills, outlines and fixed gold.
    for ( std::size_t i = 0; i < numCells; ++i )
    {
        const JonesItemRowDrawCell& cell = aCells[i];
        if ( !(cell.alpha > 0.0f) )
        {
            continue;
        }
        if ( cell.iconId != 0 )
        {
            babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f,
                (cell.bBlocked ? kUnusableIconAlpha : kUsableIconAlpha) * cell.alpha };
            painter.drawImage(cell.iconId, cell.iconRect, tint);
            RecordDraw(JONESITEMROWDRAW_CELL_ICON, cell.index, cell.iconRect);
        }
        if ( countFont != 0 && !cell.countText.empty() )
        {
            babylon::ui::Color tint = cell.index == selection.index && !cell.bBlocked
                ? kNameTint : kCountTint;
            tint.a *= cell.alpha * (cell.bBlocked ? kUnusableIconAlpha : 1.0f);
            painter.drawText(countFont, cell.countText, cell.countRect,
                babylon::ui::TextAlign::Right, tint);
            RecordDraw(JONESITEMROWDRAW_CELL_COUNT, cell.index, cell.countRect);
        }
    }
}

#ifdef J3D_TEST
void JonesItemRowDraw_ResetLogForTest(void)
{
    g_drawLog.clear();
}

std::size_t JonesItemRowDraw_GetLogForTest(JonesItemRowDrawCallForTest* pOut,
    std::size_t maxCalls)
{
    const std::size_t count = std::min(std::size_t(g_drawLog.size()), maxCalls);
    if ( pOut )
    {
        for ( std::size_t i = 0; i < count; ++i )
        {
            pOut[i] = g_drawLog[i];
        }
    }
    return g_drawLog.size();
}
#endif
