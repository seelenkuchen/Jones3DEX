// Added: the new inventory row's header view; see JonesItemRowHeaderView.h.
#include <Jones3D/Platform/Babylon/JonesItemRowHeaderView.h>

#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelCanvas.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>

#include <babylon/ui/Painter.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace
{
    constexpr float kHeaderMarginX     = 14.0f;
    constexpr float kHeaderTop         = 10.0f;
    constexpr float kHeaderGap         = 12.0f;
    constexpr float kHealthHeight      = 14.0f;
    constexpr float kHealthMaxWidth    = 150.0f;
    constexpr float kFrameStroke       = 1.2f;

    babylon::ui::FontId g_font = 0;

    struct HeaderLayout
    {
        bool bHasText = false;
        std::string moneyText;
        std::string treasureText;
        bool bTreasureLabelShown = false;
        babylon::ui::Rect moneyRect;
        babylon::ui::Rect treasureRect;
        babylon::ui::Rect healthRect;
        babylon::ui::Rect healthFillRect;
        float healthRatio = 0.0f;
    };

    babylon::ui::Rect SnapRect(float x, float y, float width, float height,
        float pixelScale)
    {
        const long px = std::lround(static_cast<double>(x) * pixelScale);
        const long py = std::lround(static_cast<double>(y) * pixelScale);
        const long pw = std::max(1L,
            std::lround(static_cast<double>(width) * pixelScale));
        const long ph = std::max(1L,
            std::lround(static_cast<double>(height) * pixelScale));
        return babylon::ui::Rect{
            static_cast<float>(px) / pixelScale,
            static_cast<float>(py) / pixelScale,
            static_cast<float>(pw) / pixelScale,
            static_cast<float>(ph) / pixelScale,
        };
    }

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

    HeaderLayout BuildHeaderLayout(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, const JonesItemRowHeader* pHeader,
        float canvasWidth, float pixelScale)
    {
        HeaderLayout out;
        const JonesItemRowHeader header = pHeader ? *pHeader : JonesItemRowHeader{};
        const float scale = pixelScale > 0.0f && std::isfinite(pixelScale)
            ? pixelScale : 1.0f;
        const float width = canvasWidth > 0.0f && std::isfinite(canvasWidth)
            ? canvasWidth : 640.0f;

        const float healthWidth = std::min(kHealthMaxWidth, width * 0.28f);
        out.healthRect = SnapRect(width - kHeaderMarginX - healthWidth, kHeaderTop,
            std::max(1.0f, healthWidth), kHealthHeight, scale);
        if ( header.maxHealth > 0.0f && std::isfinite(header.health)
            && std::isfinite(header.maxHealth) )
        {
            out.healthRatio = std::clamp(header.health / header.maxHealth, 0.0f, 1.0f);
        }
        const long fillPixels = std::lround(
            static_cast<double>(out.healthRect.width) * scale * out.healthRatio);
        out.healthFillRect = babylon::ui::Rect{
            out.healthRect.x,
            out.healthRect.y,
            static_cast<float>(fillPixels) / scale,
            out.healthRect.height,
        };

        const int money = header.money > 0 ? header.money : 0;
        const int found = header.numFoundTreasures > 0 ? header.numFoundTreasures : 0;
        char aMoney[32] = { 0 };
        char aCount[32] = { 0 };
        std::snprintf(aMoney, sizeof(aMoney), "$%d", money);
        std::snprintf(aCount, sizeof(aCount), "%d", found);
        out.moneyText = aMoney;

        const std::string label = ResolveTreasureLabel();
        const std::string full = label.empty() ? std::string(aCount)
            : label + " " + aCount;
        const std::string shortText = aCount;

        if ( font != 0 )
        {
            const float lineHeight = std::max(1.0f,
                painter.measureText(font, out.moneyText).height);
            const float centerY = out.healthRect.y + out.healthRect.height * 0.5f;
            const float textY = centerY - lineHeight * 0.5f;
            const float margin = kHeaderMarginX;
            const float available = std::max(1.0f,
                out.healthRect.x - kHeaderGap - margin);
            const float moneyWidth = painter.measureText(font, out.moneyText).width;
            const float fullWidth = painter.measureText(font, full).width;
            const float shortWidth = painter.measureText(font, shortText).width;
            const float gap = kHeaderGap;

            const bool bFullFits = moneyWidth + gap + fullWidth <= available;
            out.treasureText = bFullFits ? full : shortText;
            out.bTreasureLabelShown = bFullFits;
            const float treasureWidth = painter.measureText(font, out.treasureText).width;

            float x = margin;
            const float moneyDrawn = std::min(moneyWidth, available);
            out.moneyRect = babylon::ui::Rect{ x, textY, moneyDrawn, lineHeight };
            x += moneyDrawn;
            const float remaining = std::max(0.0f, available - moneyDrawn - gap);
            x += gap;
            out.treasureRect = babylon::ui::Rect{ x, textY,
                std::min(treasureWidth, remaining), lineHeight };
            out.bHasText = true;
        }
        else
        {
            out.treasureText = full;
            out.bTreasureLabelShown = true;
        }
        return out;
    }

    babylon::ui::Color Faded(babylon::ui::Color color, float fade)
    {
        color.a *= fade;
        return color;
    }
}

void JonesItemRowHeaderView_Prepare(JonesHudWidgetFrame& frame)
{
    // The wheel's name font, 28, sits close to its count font (21) times 1.3 and reads at both
    // resolutions without a separate glyph bake.
    g_font = frame.LoadFont(static_cast<int>(JonesWeaponWheelLayout::kNameSize));
}

void JonesItemRowHeaderView_Draw(JonesHudWidgetFrame& frame,
    const JonesItemRowHeader* pHeader, float canvasWidth, float pixelScale, float fade)
{
    if ( !(fade > 0.0f) )
    {
        return;
    }
    const babylon::ui::FontId font = g_font != 0 ? g_font : frame.font;
    babylon::uirender::RenderPainter& painter = frame.painter;
    const HeaderLayout header = BuildHeaderLayout(painter, font, pHeader, canvasWidth,
        pixelScale);

    if ( header.bHasText && font != 0 )
    {
        JonesWeaponWheelHint::DrawText(painter, font, header.moneyText, header.moneyRect,
            babylon::ui::TextAlign::Left, JonesWeaponWheelCanvas::kNameTint, fade);
        JonesWeaponWheelHint::DrawText(painter, font, header.treasureText,
            header.treasureRect, babylon::ui::TextAlign::Left,
            JonesWeaponWheelCanvas::kNameTint, fade);
    }

    painter.fillRect(header.healthRect,
        Faded(JonesWeaponWheelCanvas::kDiscTint, fade));
    if ( header.healthFillRect.width > 0.0f )
    {
        painter.fillRect(header.healthFillRect,
            Faded(JonesWeaponWheelCanvas::kPointedFillTint, fade));
    }
    const float scale = pixelScale > 0.0f && std::isfinite(pixelScale) ? pixelScale : 1.0f;
    const float border = std::max(1.0f,
        std::floor(kFrameStroke * scale + 0.5f)) / scale;
    const babylon::ui::Color borderColor =
        Faded(JonesWeaponWheelCanvas::kOutlineTint, fade);
    painter.fillRect(babylon::ui::Rect{ header.healthRect.x, header.healthRect.y,
        header.healthRect.width, border }, borderColor);
    painter.fillRect(babylon::ui::Rect{ header.healthRect.x,
        header.healthRect.y + header.healthRect.height - border,
        header.healthRect.width, border }, borderColor);
    painter.fillRect(babylon::ui::Rect{ header.healthRect.x, header.healthRect.y,
        border, header.healthRect.height }, borderColor);
    painter.fillRect(babylon::ui::Rect{
        header.healthRect.x + header.healthRect.width - border, header.healthRect.y,
        border, header.healthRect.height }, borderColor);
}

void JonesItemRowHeaderView_Reset(void)
{
    g_font = 0;
}

#ifdef J3D_TEST
bool JonesItemRowHeaderView_DescribeForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, const JonesItemRowHeader* pHeader, float canvasWidth,
    float pixelScale, JonesItemRowHeaderForTest* pOut)
{
    if ( !pOut )
    {
        return false;
    }
    const HeaderLayout header = BuildHeaderLayout(painter, font, pHeader, canvasWidth,
        pixelScale);
    pOut->moneyText = header.moneyText;
    pOut->treasureText = header.treasureText;
    pOut->bTreasureLabelShown = header.bTreasureLabelShown;
    pOut->moneyRect = header.moneyRect;
    pOut->treasureRect = header.treasureRect;
    pOut->healthRect = header.healthRect;
    pOut->healthFillRect = header.healthFillRect;
    pOut->healthRatio = header.healthRatio;
    return true;
}
#endif
