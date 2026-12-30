// Added: the selected item's name block below the new inventory row's bright frame; see
// JonesItemRowNameView.h.
#include <Jones3D/Platform/Babylon/JonesItemRowNameView.h>

#include <Jones3D/Platform/Babylon/JonesUiSkin.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <string>

namespace
{
    using namespace JonesWeaponWheelLayout;
    using namespace JonesWeaponWheelCanvas;

    struct NameBlock
    {
        int numLines = 0;
        bool bShrunk = false;
        float pixelHeight = 0.0f;
        babylon::ui::FontId nameFont = 0;
        float lineHeight = 0.0f;
        babylon::ui::Rect aRects[2];
        std::string aLines[2];
    };

    NameBlock BuildNameBlock(const babylon::ui::Painter& painter,
        const CentreTextCache* pCache, babylon::ui::FontId fallbackFont,
        const char* pName, float centerX, float topY, float maxWidth)
    {
        NameBlock out;
        if ( !pName || pName[0] == '\0' )
        {
            return out;
        }
        const babylon::ui::FontId baseFont = pCache && pCache->nameFont != 0
            ? pCache->nameFont : fallbackFont;
        if ( baseFont == 0 )
        {
            return out;
        }
        const NameLayout layout = MakeNameLayoutWidth(painter, baseFont, pName, maxWidth,
            kJonesItemRowNameFontSize);
        if ( layout.numLines <= 0 )
        {
            return out;
        }
        out.numLines = layout.numLines;
        out.bShrunk = layout.bShrunk;
        out.pixelHeight = layout.pixelHeight;
        out.nameFont = baseFont;
        if ( layout.bShrunk && pCache && pCache->shrunkFont != 0
            && pCache->shrunkHeight == static_cast<int>(layout.pixelHeight) )
        {
            out.nameFont = pCache->shrunkFont;
        }
        out.lineHeight = std::max(1.0f,
            painter.measureText(out.nameFont, layout.aLines[0]).height);
        for ( int i = 0; i < layout.numLines; ++i )
        {
            out.aLines[i] = layout.aLines[i];
            out.aRects[i] = babylon::ui::Rect{
                centerX - maxWidth * 0.5f,
                topY + static_cast<float>(i) * (out.lineHeight + kNameGap),
                maxWidth,
                out.lineHeight,
            };
        }
        return out;
    }
}

void JonesItemRowNameView_Draw(JonesHudWidgetFrame& frame,
    const CentreTextCache& cache, const char* pName, const char* pNoUse, bool bBlocked,
    float centerX, float topY, float maxWidth, float fade)
{
    if ( !pName || pName[0] == '\0' )
    {
        return;
    }
    babylon::uirender::RenderPainter& painter = frame.painter;
    const NameBlock block = BuildNameBlock(painter, &cache, frame.font, pName, centerX,
        topY, maxWidth);
    for ( int line = 0; line < block.numLines; ++line )
    {
        // Added: the menu text shadow keeps the name readable on the bare scene, as the wheel
        // uses its disc instead.
        babylon::ui::Rect shadowRect = block.aRects[line];
        shadowRect.x += kJonesUiTextShadowOffset;
        shadowRect.y += kJonesUiTextShadowOffset;
        JonesWeaponWheelHint::DrawText(painter, block.nameFont, block.aLines[line],
            shadowRect, babylon::ui::TextAlign::Center, kJonesUiTextShadow, fade);
        JonesWeaponWheelHint::DrawText(painter, block.nameFont, block.aLines[line],
            block.aRects[line], babylon::ui::TextAlign::Center, kNameTint, fade);
    }
    if ( block.numLines <= 0 || !bBlocked || !pNoUse || pNoUse[0] == '\0' )
    {
        return;
    }
    const babylon::ui::FontId countFont = cache.countFont != 0 ? cache.countFont
        : frame.font;
    if ( countFont == 0 )
    {
        return;
    }
    const float lineHeight = std::max(1.0f,
        painter.measureText(countFont, pNoUse).height);
    const float y = block.aRects[block.numLines - 1].y
        + block.aRects[block.numLines - 1].height + kNameGap;
    const babylon::ui::Rect rect{ centerX - maxWidth * 0.5f, y, maxWidth, lineHeight };
    babylon::ui::Rect shadowRect = rect;
    shadowRect.x += kJonesUiTextShadowOffset;
    shadowRect.y += kJonesUiTextShadowOffset;
    JonesWeaponWheelHint::DrawText(painter, countFont, pNoUse, shadowRect,
        babylon::ui::TextAlign::Center, kJonesUiTextShadow, fade);
    JonesWeaponWheelHint::DrawText(painter, countFont, pNoUse, rect,
        babylon::ui::TextAlign::Center, kCountTint, fade);
}

#ifdef J3D_TEST
JonesItemRowNameForTest JonesItemRowNameView_NameForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const char* pName, float centerX, float topY, float maxWidth)
{
    const NameBlock block = BuildNameBlock(painter, nullptr, font, pName, centerX, topY,
        maxWidth);
    JonesItemRowNameForTest out;
    out.numLines = block.numLines;
    out.bShrunk = block.bShrunk;
    out.pixelHeight = block.pixelHeight;
    for ( int i = 0; i < block.numLines && i < 2; ++i )
    {
        out.aLines[i].text = block.aLines[i];
        out.aLines[i].rect = block.aRects[i];
    }
    return out;
}
#endif
