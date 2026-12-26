// Added: the weapon wheel's healing line; see JonesWeaponWheelHealthHint.h. It shares the slot
// hint's geometry, button icon lookup and drawing through JonesWeaponWheelHint.h. The item name
// comes from the game's string table first and falls back to the translated readable name.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>

#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesHudItemNames.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>

#include <sith/Gameplay/sithHealthChoice.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithQuickSelect.h>

#include <cstddef>

namespace
{
    JonesWeaponWheelHint::Binding g_healthBinding;

    bool JonesWeaponWheelHealthHint_ShouldShow(void)
    {
        if ( !JonesWeaponWheelGame_IsPadActive() )
        {
            return false;
        }

        const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
        if ( !pState || !pState->bOpen || !JonesWeaponWheelGame_IsOpenedByPad() )
        {
            return false;
        }

        return g_healthBinding.bBound;
    }

    const char* JonesWeaponWheelHealthHint_FallbackKey(int itemId)
    {
        switch ( itemId )
        {
            case 39: return "Small herbs";
            case 49: return "Small health pack";
            case 38: return "Big herbs";
            case 48: return "Big health pack";
            case 46: return "Poison kit";
            default: return nullptr;
        }
    }

    std::string JonesWeaponWheelHealthHint_NameForChoice(int choice)
    {
        if ( choice == 0 )
        {
            const char* pAuto = JonesUiText_Get("Automatic");
            return pAuto ? pAuto : "";
        }

        const char* pKey = JonesHudItemNames_GetKey(choice);
        std::string name = pKey ? JonesUiContext_ResolveString(pKey) : std::string();
        if ( pKey && !name.empty() && name != pKey )
        {
            return name;
        }

        const char* pFallbackKey = JonesWeaponWheelHealthHint_FallbackKey(choice);
        const char* pFallback = pFallbackKey ? JonesUiText_Get(pFallbackKey) : nullptr;
        return pFallback ? pFallback : "";
    }

    std::string JonesWeaponWheelHealthHint_Format(const std::string& name)
    {
        const char* pFormat = JonesUiText_Get("Healing: %s");
        std::string text = pFormat ? pFormat : "%s";
        const std::size_t pos = text.find("%s");
        if ( pos != std::string::npos )
        {
            text.replace(pos, 2u, name);
        }
        return text;
    }

    struct HealthHintLayout
    {
        bool bShown = false;
        bool bBound = false;
        bool bHasIcon = false;
        bool bDimmed = false;
        std::string text;
        std::string path;
        babylon::ui::Rect backdrop;
        babylon::ui::Rect iconRect;
        babylon::ui::Rect textRect;
        babylon::ui::Color textColor;
    };

    void JonesWeaponWheelHealthHint_BuildLayout(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, float canvasWidth, HealthHintLayout* pOut)
    {
        pOut->bBound = g_healthBinding.bBound;
        pOut->bHasIcon = g_healthBinding.icon != 0;
        pOut->path = g_healthBinding.path;
        pOut->bShown = JonesWeaponWheelHealthHint_ShouldShow();
        if ( !pOut->bShown )
        {
            return;
        }

        const int choice = sithHealthChoice_Get();
        pOut->bDimmed = choice != 0
            && !sithQuickSelect_CarriesHealthItem(sithPlayer_g_pLocalPlayerThing, choice);
        pOut->text = JonesWeaponWheelHealthHint_Format(
            JonesWeaponWheelHealthHint_NameForChoice(choice));
        pOut->textColor = JonesWeaponWheelHint::TextColor(pOut->bDimmed);

        const float textWidth = painter.measureText(font, pOut->text).width;
        const float contentWidth = JonesWeaponWheelHint::kIconSize
            + JonesWeaponWheelHint::kGap + textWidth;
        const float width = contentWidth + JonesWeaponWheelHint::kPadding * 2.0f;
        const float left = (canvasWidth - width) * 0.5f;
        const float centerY = JonesWeaponWheelHint::kCenterY
            + JonesWeaponWheelHint::kLineHeight;
        const float top = centerY - JonesWeaponWheelHint::kLineHeight * 0.5f;
        const float iconY = centerY - JonesWeaponWheelHint::kIconSize * 0.5f;

        pOut->backdrop = babylon::ui::Rect{ left, top, width,
            JonesWeaponWheelHint::kLineHeight };
        pOut->iconRect = babylon::ui::Rect{ left + JonesWeaponWheelHint::kPadding, iconY,
            JonesWeaponWheelHint::kIconSize, JonesWeaponWheelHint::kIconSize };
        pOut->textRect = babylon::ui::Rect{
            left + JonesWeaponWheelHint::kPadding + JonesWeaponWheelHint::kIconSize
                + JonesWeaponWheelHint::kGap,
            top, textWidth, JonesWeaponWheelHint::kLineHeight,
        };
    }
}

void JonesWeaponWheelHealthHint_Prepare(JonesHudWidgetFrame& frame)
{
    const JonesControlsScheme* pScheme = JonesWeaponWheelHint::ActiveScheme();
    const char* pSet = JonesWeaponWheelHint::PromptSet();
    JonesWeaponWheelHint::ResolveBinding(g_healthBinding, JONESCONTROL_ACTION_HEALTH,
        pScheme, pSet);
    JonesWeaponWheelHint::LoadIcon(frame, g_healthBinding);
}

void JonesWeaponWheelHealthHint_Draw(JonesHudWidgetFrame& frame, float fade)
{
    HealthHintLayout layout;
    JonesWeaponWheelHealthHint_BuildLayout(frame.painter, frame.font, frame.canvasWidth,
        &layout);
    if ( !layout.bShown )
    {
        return;
    }

    babylon::uirender::RenderPainter& painter = frame.painter;
    JonesWeaponWheelHint::DrawBackdrop(painter, layout.backdrop, fade);
    JonesWeaponWheelHint::DrawIcon(painter, g_healthBinding.icon, layout.iconRect, fade);
    JonesWeaponWheelHint::DrawText(painter, frame.font, layout.text, layout.textRect,
        babylon::ui::TextAlign::Left, layout.textColor, fade);
}

void JonesWeaponWheelHealthHint_Reset(void)
{
    g_healthBinding = JonesWeaponWheelHint::Binding{};
}

#ifdef J3D_TEST
void JonesWeaponWheelHealthHint_SetSchemeForTest(const JonesControlsScheme* pScheme)
{
    JonesWeaponWheelHint::SetSchemeForTest(pScheme);
}

JonesWeaponWheelHealthHintLayoutForTest JonesWeaponWheelHealthHint_DescribeForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth)
{
    HealthHintLayout layout;
    JonesWeaponWheelHealthHint_BuildLayout(painter, font, canvasWidth, &layout);

    JonesWeaponWheelHealthHintLayoutForTest out;
    out.bShown = layout.bShown;
    out.bBound = layout.bBound;
    out.bHasIcon = layout.bHasIcon;
    out.bDimmed = layout.bDimmed;
    out.text = layout.text;
    out.path = layout.path;
    out.backdrop = layout.backdrop;
    out.iconRect = layout.iconRect;
    out.textRect = layout.textRect;
    out.textColor = layout.textColor;
    return out;
}
#endif
