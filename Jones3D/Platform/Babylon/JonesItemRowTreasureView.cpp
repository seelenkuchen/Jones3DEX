// Added: the new inventory row's treasure and money panel; see JonesItemRowTreasureView.h.
#include <Jones3D/Platform/Babylon/JonesItemRowTreasureView.h>

#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>

#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace
{
    constexpr float kRightMargin = 14.0f;
    constexpr float kCenterY     = 426.0f;
    constexpr float kPadX        = 8.0f;
    constexpr float kPadY        = 6.0f;
    constexpr float kChestGap    = 8.0f;
    constexpr float kLineGap     = 2.0f;
    constexpr float kLineHeight  = 13.0f;

    babylon::ui::FontId g_font = 0;

    struct TreasureLayout
    {
        std::string treasureText;
        std::string moneyText;
        babylon::ui::Rect panelRect;
        babylon::ui::Rect chestRect;
        babylon::ui::Rect treasureRect;
        babylon::ui::Rect moneyRect;
        float lineHeight = 1.0f;
    };

    std::string ResolveTreasureLabel(void)
    {
        const char* pKey = "JONES_STR_INV_TREASURE";
        std::string label = JonesUiContext_ResolveString(pKey);
        if ( label.empty() || label == pKey )
        {
            label = JonesUiText_Get("Treasure");
        }
        return label;
    }

    TreasureLayout BuildTreasureLayout(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, const JonesItemRowHeader* pHeader,
        float canvasWidth)
    {
        TreasureLayout out;
        const JonesItemRowHeader header = pHeader ? *pHeader : JonesItemRowHeader{};
        const int money = header.money > 0 ? header.money : 0;
        const int found = header.numFoundTreasures > 0 ? header.numFoundTreasures : 0;

        char aMoney[32] = { 0 };
        char aCount[32] = { 0 };
        std::snprintf(aMoney, sizeof(aMoney), "$%d", money);
        std::snprintf(aCount, sizeof(aCount), "%d", found);
        out.moneyText = aMoney;
        const std::string label = ResolveTreasureLabel();
        out.treasureText = label.empty() ? std::string(aCount) : label + " " + aCount;

        const float width = canvasWidth > 0.0f && std::isfinite(canvasWidth)
            ? canvasWidth : 640.0f;
        const float line1Height = kLineHeight;
        const float line2Height = kLineHeight;
        float maxTextWidth = 0.0f;
        if ( font != 0 )
        {
            maxTextWidth = std::max(
                painter.measureText(font, out.treasureText).width,
                painter.measureText(font, out.moneyText).width);
        }
        out.lineHeight = kLineHeight;

        const float contentHeight = line1Height + kLineGap + line2Height;
        const float panelHeight = contentHeight + kPadY * 2.0f;
        const float panelWidth = kPadX + kJonesItemRowTreasureChestSize + kChestGap
            + maxTextWidth + kPadX;
        const float right = width - kRightMargin;
        const float left = right - panelWidth;
        const float top = kCenterY - panelHeight * 0.5f;
        out.panelRect = babylon::ui::Rect{ left, top, panelWidth, panelHeight };

        const float chestSize = kJonesItemRowTreasureChestSize;
        const float chestX = left + kPadX;
        const float chestY = top + (panelHeight - chestSize) * 0.5f;
        out.chestRect = babylon::ui::Rect{ chestX, chestY, chestSize, chestSize };

        const float textX = chestX + chestSize + kChestGap;
        const float textY = top + kPadY;
        out.treasureRect = babylon::ui::Rect{ textX, textY, maxTextWidth, line1Height };
        out.moneyRect = babylon::ui::Rect{ textX, textY + line1Height + kLineGap,
            maxTextWidth, line2Height };
        return out;
    }
}

void JonesItemRowTreasureView_Prepare(JonesHudWidgetFrame& frame)
{
    g_font = frame.LoadFont(static_cast<int>(kJonesItemRowTreasureFontSize));
}

babylon::ui::FontId JonesItemRowTreasureView_GetFont(const JonesHudWidgetFrame& frame)
{
    return g_font != 0 ? g_font : frame.font;
}

babylon::ui::Rect JonesItemRowTreasureView_GetPanelRect(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const JonesItemRowHeader* pHeader, float canvasWidth)
{
    return BuildTreasureLayout(painter, font, pHeader, canvasWidth).panelRect;
}

void JonesItemRowTreasureView_Draw(JonesHudWidgetFrame& frame,
    const JonesItemRowHeader* pHeader, float canvasWidth, float pixelScale, float fade,
    babylon::ui::ImageId chestIcon)
{
    if ( !(fade > 0.0f) )
    {
        return;
    }
    const babylon::ui::FontId font = JonesItemRowTreasureView_GetFont(frame);
    babylon::uirender::RenderPainter& painter = frame.painter;
    const TreasureLayout layout = BuildTreasureLayout(painter, font, pHeader, canvasWidth);
    const float scale = pixelScale > 0.0f && std::isfinite(pixelScale)
        ? pixelScale : 1.0f;

    // Added: the panel uses an unselected cell's fill and thin outline instead of the hint plate.
    float fillAlpha = 1.0f;
    float outlineAlpha = 1.0f;
    JonesWeaponWheelCanvas::SegmentAlphas(false, true, fillAlpha, outlineAlpha);
    babylon::ui::Color fill = JonesWeaponWheelCanvas::SegmentFillTint(false);
    fill.a = fillAlpha * fade;
    painter.fillRect(layout.panelRect, fill);
    const float border = std::max(1.0f,
        std::floor(JonesWeaponWheelCanvas::kOutlineWidth * scale + 0.5f)) / scale;
    babylon::ui::Color outline = JonesWeaponWheelCanvas::kOutlineTint;
    outline.a = outlineAlpha * fade;
    painter.fillRect(babylon::ui::Rect{ layout.panelRect.x, layout.panelRect.y,
        layout.panelRect.width, border }, outline);
    painter.fillRect(babylon::ui::Rect{ layout.panelRect.x,
        layout.panelRect.y + layout.panelRect.height - border,
        layout.panelRect.width, border }, outline);
    const float sideHeight = std::max(0.0f,
        layout.panelRect.height - border * 2.0f);
    painter.fillRect(babylon::ui::Rect{ layout.panelRect.x,
        layout.panelRect.y + border, border, sideHeight }, outline);
    painter.fillRect(babylon::ui::Rect{
        layout.panelRect.x + layout.panelRect.width - border,
        layout.panelRect.y + border, border, sideHeight }, outline);

    if ( chestIcon != 0 )
    {
        JonesWeaponWheelHint::DrawIcon(painter, chestIcon, layout.chestRect, fade);
    }
    if ( font != 0 )
    {
        JonesWeaponWheelHint::DrawText(painter, font, layout.treasureText,
            layout.treasureRect, babylon::ui::TextAlign::Left,
            JonesWeaponWheelCanvas::kNameTint, fade);
        JonesWeaponWheelHint::DrawText(painter, font, layout.moneyText, layout.moneyRect,
            babylon::ui::TextAlign::Left, JonesWeaponWheelCanvas::kCountTint, fade);
    }
}

void JonesItemRowTreasureView_Reset(void)
{
    g_font = 0;
}

#ifdef J3D_TEST
bool JonesItemRowTreasureView_DescribeForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const JonesItemRowHeader* pHeader, float canvasWidth,
    float pixelScale, bool bHasChest, JonesItemRowTreasureForTest* pOut)
{
    (void)pixelScale;
    if ( !pOut )
    {
        return false;
    }
    const TreasureLayout layout = BuildTreasureLayout(painter, font, pHeader, canvasWidth);
    pOut->treasureText = layout.treasureText;
    pOut->moneyText = layout.moneyText;
    pOut->bHasChest = bHasChest;
    pOut->panelRect = layout.panelRect;
    pOut->chestRect = layout.chestRect;
    pOut->treasureRect = layout.treasureRect;
    pOut->moneyRect = layout.moneyRect;
    return true;
}
#endif
