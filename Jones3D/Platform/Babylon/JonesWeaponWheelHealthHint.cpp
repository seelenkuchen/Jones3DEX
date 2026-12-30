// Added: the weapon wheel's two hint lines; see JonesWeaponWheelHealthHint.h. It shares the
// slot hint's geometry, button icon lookup and drawing through JonesWeaponWheelHint.h.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>

#include <sith/Gameplay/sithHealthChoice.h>

#include <std/General/stdControl.h>

#include <cstddef>

namespace
{
    JonesWeaponWheelHint::Binding g_healthBinding;
    JonesWeaponWheelHint::Binding g_lighterBinding;
    JonesWeaponWheelHint::Binding g_keyboardHealthBinding;
    JonesWeaponWheelHint::Binding g_rightButtonBinding;
    JonesWeaponWheelHint::Binding g_middleButtonBinding;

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

    bool JonesWeaponWheelHealthHint_PadBaseShown(void)
    {
        if ( !JonesWeaponWheelHint::OpenedByPad()
            || !JonesWeaponWheelGame_IsPadActive() )
        {
            return false;
        }

        const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
        return pState && pState->bOpen;
    }

    bool JonesWeaponWheelHealthHint_KeyboardBaseShown(void)
    {
        if ( !JonesWeaponWheelHint::OpenedByKeyboardKey()
            || !JonesWeaponWheelGame_IsActive() )
        {
            return false;
        }

        const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
        return pState && pState->bOpen;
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
        const bool bPad = JonesWeaponWheelHealthHint_PadBaseShown();
        const bool bKeyboard = JonesWeaponWheelHealthHint_KeyboardBaseShown();
        const bool bBase = bPad || bKeyboard;
        const bool bHealingPage = JonesWeaponWheelHealthHint_HealingPageShown();
        const JonesWeaponWheelHint::Binding& setBinding = bKeyboard
            ? g_rightButtonBinding : g_healthBinding;
        const JonesWeaponWheelHint::Binding& pageBinding = bKeyboard
            ? g_middleButtonBinding : g_lighterBinding;

        if ( bHealingPage )
        {
            bool bAlreadySet = false;
            const bool bMarkSets = JonesWeaponWheelHealthHint_MarkWouldSet(&bAlreadySet);
            const char* pSetText = JonesUiText_Get(bAlreadySet
                ? "Choose automatically" : "Set for quick healing");
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 0,
                setBinding, bBase && bMarkSets, pSetText, &pOut->aLines[0]);

            const char* pWeapons = JonesUiText_Get("Weapons");
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 1,
                pageBinding, bBase, pWeapons, &pOut->aLines[1]);
        }
        else
        {
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 0,
                setBinding, false, nullptr, &pOut->aLines[0]);

            const char* pHealing = JonesUiText_Get("Healing items");
            const JonesWeaponWheelHint::Binding& healingBinding = bKeyboard
                ? g_middleButtonBinding : g_healthBinding;
            JonesWeaponWheelHealthHint_BuildLine(painter, font, canvasWidth, 1,
                healingBinding, bBase, pHealing, &pOut->aLines[1]);
        }
    }
}

void JonesWeaponWheelHealthHint_Prepare(JonesHudWidgetFrame& frame)
{
    JonesWeaponWheelHint::LatchOpener();
    const JonesControlsScheme* pScheme = JonesWeaponWheelHint::ActiveScheme();
    const char* pSet = JonesWeaponWheelHint::PromptSet();
    JonesWeaponWheelHint::ResolveBinding(g_healthBinding, JONESCONTROL_ACTION_HEALTH,
        pScheme, JonesUiButtonLayoutDevice::Controller, pSet);
    JonesWeaponWheelHint::ResolveBinding(g_lighterBinding, JONESCONTROL_ACTION_TOGGLELIGHT,
        pScheme, JonesUiButtonLayoutDevice::Controller, pSet);
    JonesWeaponWheelHint::ResolveBinding(g_keyboardHealthBinding, JONESCONTROL_ACTION_HEALTH,
        pScheme, JonesUiButtonLayoutDevice::KeyboardMouse, pSet);
    JonesWeaponWheelHint::ResolveControl(g_rightButtonBinding,
        STDCONTROL_KID_MOUSE_RBUTTON, JonesUiButtonLayoutDevice::KeyboardMouse, pSet);
    JonesWeaponWheelHint::ResolveControl(g_middleButtonBinding,
        STDCONTROL_KID_MOUSE_MBUTTON, JonesUiButtonLayoutDevice::KeyboardMouse, pSet);

    if ( JonesWeaponWheelHint::OpenedByKeyboardKey() )
    {
        g_healthBinding.icon = 0;
        g_lighterBinding.icon = 0;
        JonesWeaponWheelHint::LoadIcon(frame, g_keyboardHealthBinding);
        JonesWeaponWheelHint::LoadIcon(frame, g_rightButtonBinding);
        JonesWeaponWheelHint::LoadIcon(frame, g_middleButtonBinding);
    }
    else
    {
        g_keyboardHealthBinding.icon = 0;
        g_rightButtonBinding.icon = 0;
        g_middleButtonBinding.icon = 0;
        JonesWeaponWheelHint::LoadIcon(frame, g_healthBinding);
        JonesWeaponWheelHint::LoadIcon(frame, g_lighterBinding);
    }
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
    g_keyboardHealthBinding = JonesWeaponWheelHint::Binding{};
    g_rightButtonBinding = JonesWeaponWheelHint::Binding{};
    g_middleButtonBinding = JonesWeaponWheelHint::Binding{};
    JonesWeaponWheelHint::ResetOpener();
}

babylon::ui::ImageId JonesWeaponWheelHealthHint_GetHealthIcon(void)
{
    if ( JonesWeaponWheelHint::OpenedByKeyboardKey() )
    {
        return g_keyboardHealthBinding.icon;
    }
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
