// Added: the weapon wheel's two hint lines; see JonesWeaponWheelHealthHint.h. It shares the
// slot hint's geometry, button icon lookup and drawing through JonesWeaponWheelHint.h.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>

#include <sith/Gameplay/sithHealthChoice.h>

#include <cstddef>

namespace
{
    JonesWeaponWheelHint::Binding g_healthBinding;
    JonesWeaponWheelHint::Binding g_lighterBinding;

    struct HintLineLayout
    {
        bool bShown = false;
        bool bBound = false;
        bool bHasIcon = false;
        std::string text;
        std::string path;
        babylon::ui::Rect backdrop;
        babylon::ui::Rect iconRect;
        babylon::ui::Rect textRect;
        babylon::ui::Color textColor;
        babylon::ui::ImageId icon = 0;
    };

    struct HintLayout
    {
        HintLineLayout aLines[2];
    };

    bool JonesWeaponWheelHealthHint_BaseShown(void)
    {
        if ( !JonesWeaponWheelGame_IsPadActive() )
        {
            return false;
        }

        const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
        return pState && pState->bOpen && JonesWeaponWheelGame_IsOpenedByPad();
    }

    bool JonesWeaponWheelHealthHint_HealingPageShown(void)
    {
        const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
        return pSnapshot && pSnapshot->bValid && pSnapshot->bPageShown;
    }

    bool JonesWeaponWheelHealthHint_MarkWouldSet(bool* pbAlreadySet)
    {
        *pbAlreadySet = false;
        const JonesHealthChoiceSnapshot* pSnapshot = JonesHealthChoiceGame_GetSnapshot();
        if ( !pSnapshot || !pSnapshot->bValid || !pSnapshot->bPageShown
            || !pSnapshot->bHasPointed )
        {
            return false;
        }

        const int place = pSnapshot->pointedPlace;
        if ( place < 0 || place >= SITHHEALTHCHOICE_NUMITEMS )
        {
            return false;
        }

        const int itemId = sithHealthChoice_aItems[place];
        *pbAlreadySet = itemId == pSnapshot->setItem;
        return *pbAlreadySet || pSnapshot->aPlaces[place].bCarried;
    }

    void JonesWeaponWheelHealthHint_BuildLine(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, float canvasWidth, int lineIndex,
        const JonesWeaponWheelHint::Binding& binding, bool bShown, const char* pText,
        HintLineLayout* pOut)
    {
        pOut->bBound = binding.bBound;
        pOut->bHasIcon = binding.icon != 0;
        pOut->path = binding.path;
        pOut->icon = binding.icon;
        pOut->bShown = bShown && binding.bBound;
        if ( !pOut->bShown )
        {
            return;
        }

        pOut->text = pText ? pText : "";
        pOut->textColor = JonesWeaponWheelHint::TextColor(false);

        const float textWidth = painter.measureText(font, pOut->text).width;
        const float contentWidth = JonesWeaponWheelHint::kIconSize
            + JonesWeaponWheelHint::kGap + textWidth;
        const float width = contentWidth + JonesWeaponWheelHint::kPadding * 2.0f;
        const float left = (canvasWidth - width) * 0.5f;
        const float centerY = JonesWeaponWheelHint::kCenterY
            + JonesWeaponWheelHint::kLineHeight * static_cast<float>(lineIndex);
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

    void JonesWeaponWheelHealthHint_BuildLayout(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, float canvasWidth, HintLayout* pOut)
    {
        const bool bBase = JonesWeaponWheelHealthHint_BaseShown();
        const bool bHealingPage = JonesWeaponWheelHealthHint_HealingPageShown();

        if ( bHealingPage )
        {
            bool bAlreadySet = false;
            const bool bMarkSets = JonesWeaponWheelHealthHint_MarkWouldSet(&bAlreadySet);
            const char* pSetText = JonesUiText_Get(bAlreadySet
                ? "Choose automatically" : "Set for quick healing");
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 0,
                g_healthBinding, bBase && bMarkSets, pSetText, &pOut->aLines[0]);

            const char* pWeapons = JonesUiText_Get("Weapons");
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 1,
                g_lighterBinding, bBase, pWeapons, &pOut->aLines[1]);
        }
        else
        {
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 0,
                g_healthBinding, false, nullptr, &pOut->aLines[0]);

            const char* pHealing = JonesUiText_Get("Healing items");
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 1,
                g_healthBinding, bBase, pHealing, &pOut->aLines[1]);
        }
    }
}

void JonesWeaponWheelHealthHint_Prepare(JonesHudWidgetFrame& frame)
{
    const JonesControlsScheme* pScheme = JonesWeaponWheelHint::ActiveScheme();
    const char* pSet = JonesWeaponWheelHint::PromptSet();
    JonesWeaponWheelHint::ResolveBinding(g_healthBinding, JONESCONTROL_ACTION_HEALTH,
        pScheme, pSet);
    JonesWeaponWheelHint::ResolveBinding(g_lighterBinding, JONESCONTROL_ACTION_TOGGLELIGHT,
        pScheme, pSet);
    JonesWeaponWheelHint::LoadIcon(frame, g_healthBinding);
    JonesWeaponWheelHint::LoadIcon(frame, g_lighterBinding);
}

void JonesWeaponWheelHealthHint_Draw(JonesHudWidgetFrame& frame, float fade)
{
    HintLayout layout;
    JonesWeaponWheelHealthHint_BuildLayout(frame.painter, frame.font, frame.canvasWidth,
        &layout);

    babylon::uirender::RenderPainter& painter = frame.painter;
    for ( int i = 0; i < 2; ++i )
    {
        const HintLineLayout& line = layout.aLines[i];
        if ( !line.bShown )
        {
            continue;
        }
        JonesWeaponWheelHint::DrawBackdrop(painter, line.backdrop, fade);
        JonesWeaponWheelHint::DrawIcon(painter, line.icon, line.iconRect, fade);
        JonesWeaponWheelHint::DrawText(painter, frame.font, line.text, line.textRect,
            babylon::ui::TextAlign::Left, line.textColor, fade);
    }
}

void JonesWeaponWheelHealthHint_Reset(void)
{
    g_healthBinding = JonesWeaponWheelHint::Binding{};
    g_lighterBinding = JonesWeaponWheelHint::Binding{};
}

babylon::ui::ImageId JonesWeaponWheelHealthHint_GetHealthIcon(void)
{
    return g_healthBinding.icon;
}

#ifdef J3D_TEST
void JonesWeaponWheelHealthHint_SetSchemeForTest(const JonesControlsScheme* pScheme)
{
    JonesWeaponWheelHint::SetSchemeForTest(pScheme);
}

JonesWeaponWheelHealthHintLayoutForTest JonesWeaponWheelHealthHint_DescribeForTest(
    const babylon::ui::Painter& painter, babylon::ui::FontId font, float canvasWidth)
{
    HintLayout layout;
    JonesWeaponWheelHealthHint_BuildLayout(painter, font, canvasWidth, &layout);

    JonesWeaponWheelHealthHintLayoutForTest out;
    for ( int i = 0; i < 2; ++i )
    {
        const HintLineLayout& line = layout.aLines[i];
        JonesWeaponWheelHealthHintLineForTest& dst = out.aLines[i];
        dst.bShown = line.bShown;
        dst.bBound = line.bBound;
        dst.bHasIcon = line.bHasIcon;
        dst.text = line.text;
        dst.path = line.path;
        dst.backdrop = line.backdrop;
        dst.iconRect = line.iconRect;
        dst.textRect = line.textRect;
        dst.textColor = line.textColor;
    }
    return out;
}
#endif
