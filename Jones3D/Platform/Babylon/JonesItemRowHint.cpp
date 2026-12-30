// Added: the new inventory row's bottom hint line; see JonesItemRowHint.h. It resolves the
// fixed move, use and close controls of the last used device through the shared wheel hint
// helpers and draws the loaded icons with the shared backdrop and text drawing.
#include <Jones3D/Platform/Babylon/JonesItemRowHint.h>

#include <Jones3D/Display/JonesItemRowMenu.h>
#include <Jones3D/Platform/Babylon/JonesItemRowTreasureView.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHint.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>

#include <babylon/input/InputState.h>
#include <babylon/uirender/RenderPainter.h>

#include <algorithm>

namespace
{
    using JonesWeaponWheelHint::Binding;

    // Added: the wheels' normal hint centre; the lower centre clears the treasure panel.
    constexpr float kBottomY      = 450.0f;
    constexpr float kLowerBottomY = 458.0f;
    constexpr float kGroupGap     = 18.0f;
    constexpr int   kNumParts = 3;

    Binding g_moveLeft;
    Binding g_moveRight;
    Binding g_use;
    Binding g_close;
    bool g_bPad = false;

    struct PartLayout
    {
        std::string text;
        std::string aIconPaths[2];
        int numIcons = 0;
        babylon::ui::Rect aIconRects[2];
        babylon::ui::Rect textRect;
    };

    struct LineLayout
    {
        bool bShown = false;
        bool bPad = false;
        babylon::ui::Rect backdrop;
        PartLayout aParts[kNumParts];
    };

    const Binding* PartBindings(int part, int* pNumIcons)
    {
        if ( part == 0 )
        {
            *pNumIcons = 2;
            return &g_moveLeft;
        }
        if ( part == 1 )
        {
            *pNumIcons = 1;
            return &g_use;
        }
        *pNumIcons = 1;
        return &g_close;
    }

    bool SelectedItemInHand(void)
    {
        const JonesItemRow* pRow = JonesItemRowMenu_GetRow();
        return pRow && pRow->selectedIndex >= 0 && pRow->selectedIndex < pRow->numItems
            && pRow->aItems[pRow->selectedIndex].bInHand;
    }

    const char* PartText(int part, bool bSelectedInHand)
    {
        switch ( part )
        {
            case 0: return JonesUiText_Get("Move");
            case 1: return JonesUiText_Get(bSelectedInHand ? "Put away" : "Use");
            default: return JonesUiText_Get("Close");
        }
    }

    void BuildLayout(const babylon::ui::Painter& painter, babylon::ui::FontId font,
        float canvasWidth, bool bPad, const babylon::ui::Rect* pPanelRect, LineLayout* pOut)
    {
        pOut->bShown = true;
        pOut->bPad = bPad;
        const bool bSelectedInHand = SelectedItemInHand();

        float widths[kNumParts] = { 0.0f, 0.0f, 0.0f };
        for ( int part = 0; part < kNumParts; ++part )
        {
            PartLayout& out = pOut->aParts[part];
            out.text = PartText(part, bSelectedInHand);
            const float textWidth = painter.measureText(font, out.text).width;
            int numIcons = 0;
            const Binding* pFirst = PartBindings(part, &numIcons);
            out.numIcons = part == 0 ? 2 : 1;
            const Binding* aBindings[2] = { pFirst, part == 0 ? &g_moveRight : nullptr };
            float content = textWidth;
            if ( part == 1 )
            {
                // Added: decide the width and lower position with the longer of Use and Put away,
                // so changing the selected item never moves the hint line vertically.
                const float useWidth = painter.measureText(font, PartText(1, false)).width;
                const float putAwayWidth = painter.measureText(font, PartText(1, true)).width;
                content = std::max(useWidth, putAwayWidth);
            }
            for ( int i = 0; i < out.numIcons; ++i )
            {
                out.aIconPaths[i] = aBindings[i] ? aBindings[i]->path : std::string();
                content += (i == 0 ? JonesWeaponWheelHint::kGap : 2.0f)
                    + JonesWeaponWheelHint::kIconSize;
            }
            widths[part] = content;
        }

        const float contentWidth = widths[0] + widths[1] + widths[2] + kGroupGap * 2.0f;
        const float width = contentWidth + JonesWeaponWheelHint::kPadding * 2.0f;
        const float left = (canvasWidth - width) * 0.5f;
        float bottomY = kBottomY;
        if ( pPanelRect )
        {
            // Added: only a line whose measured x range meets the panel drops below it; a
            // narrower aspect ratio is never assumed.
            const bool bOverlapsX = pPanelRect->x < left + width
                && left < pPanelRect->x + pPanelRect->width;
            if ( bOverlapsX )
            {
                bottomY = kLowerBottomY;
            }
        }
        const float top = bottomY - JonesWeaponWheelHint::kLineHeight * 0.5f;
        pOut->backdrop = babylon::ui::Rect{ left, top, width,
            JonesWeaponWheelHint::kLineHeight };

        float x = left + JonesWeaponWheelHint::kPadding;
        for ( int part = 0; part < kNumParts; ++part )
        {
            PartLayout& out = pOut->aParts[part];
            const float textWidth = painter.measureText(font, out.text).width;
            out.textRect = babylon::ui::Rect{ x, top, textWidth,
                JonesWeaponWheelHint::kLineHeight };
            x += textWidth;
            const float iconY = bottomY - JonesWeaponWheelHint::kIconSize * 0.5f;
            for ( int i = 0; i < out.numIcons; ++i )
            {
                x += i == 0 ? JonesWeaponWheelHint::kGap : 2.0f;
                out.aIconRects[i] = babylon::ui::Rect{ x, iconY,
                    JonesWeaponWheelHint::kIconSize, JonesWeaponWheelHint::kIconSize };
                x += JonesWeaponWheelHint::kIconSize;
            }
            x += kGroupGap;
        }
    }

    bool LastDeviceIsPad(void)
    {
        const babylon::input::LastDevice& device =
            stdBabylonEvents_InputState().lastDevice();
        return device.device != babylon::input::DeviceClass::KeyboardMouse;
    }
}

void JonesItemRowHint_Prepare(JonesHudWidgetFrame& frame)
{
    g_bPad = LastDeviceIsPad();
    const char* pSet = JonesWeaponWheelHint::PromptSet();
    if ( g_bPad )
    {
        JonesWeaponWheelHint::ResolveControl(g_moveLeft, STDCONTROL_JOYSTICK_GETPOVLEFT(0, 0),
            JonesUiButtonLayoutDevice::Controller, pSet);
        JonesWeaponWheelHint::ResolveControl(g_moveRight,
            STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0),
            JonesUiButtonLayoutDevice::Controller, pSet);
        JonesWeaponWheelHint::ResolveControl(g_use, STDCONTROL_JOYSTICK_GETBUTTON(0, 0),
            JonesUiButtonLayoutDevice::Controller, pSet);
        JonesWeaponWheelHint::ResolveControl(g_close, STDCONTROL_JOYSTICK_GETBUTTON(0, 1),
            JonesUiButtonLayoutDevice::Controller, pSet);
    }
    else
    {
        JonesWeaponWheelHint::ResolveControl(g_moveLeft, STDKEY_LEFT,
            JonesUiButtonLayoutDevice::KeyboardMouse, pSet);
        JonesWeaponWheelHint::ResolveControl(g_moveRight, STDKEY_RIGHT,
            JonesUiButtonLayoutDevice::KeyboardMouse, pSet);
        JonesWeaponWheelHint::ResolveControl(g_use, STDKEY_RETURN,
            JonesUiButtonLayoutDevice::KeyboardMouse, pSet);
        JonesWeaponWheelHint::ResolveControl(g_close, STDKEY_ESCAPE,
            JonesUiButtonLayoutDevice::KeyboardMouse, pSet);
    }

    JonesWeaponWheelHint::LoadIcon(frame, g_moveLeft);
    JonesWeaponWheelHint::LoadIcon(frame, g_moveRight);
    JonesWeaponWheelHint::LoadIcon(frame, g_use);
    JonesWeaponWheelHint::LoadIcon(frame, g_close);
}

void JonesItemRowHint_Draw(JonesHudWidgetFrame& frame, float fade)
{
    LineLayout layout;
    const babylon::ui::Rect panelRect = JonesItemRowTreasureView_GetPanelRect(
        frame.painter, JonesItemRowTreasureView_GetFont(frame),
        JonesItemRowMenu_GetHeader(), frame.canvasWidth);
    BuildLayout(frame.painter, frame.font, frame.canvasWidth, g_bPad, &panelRect, &layout);
    if ( !layout.bShown )
    {
        return;
    }

    babylon::uirender::RenderPainter& painter = frame.painter;
    JonesWeaponWheelHint::DrawBackdrop(painter, layout.backdrop, fade);
    const Binding* aBindings[kNumParts][2] = {
        { &g_moveLeft, &g_moveRight },
        { &g_use, nullptr },
        { &g_close, nullptr },
    };
    for ( int part = 0; part < kNumParts; ++part )
    {
        const PartLayout& out = layout.aParts[part];
        for ( int i = 0; i < out.numIcons; ++i )
        {
            const babylon::ui::ImageId icon = aBindings[part][i]
                ? aBindings[part][i]->icon : 0;
            JonesWeaponWheelHint::DrawIcon(painter, icon, out.aIconRects[i], fade);
        }
        JonesWeaponWheelHint::DrawText(painter, frame.font, out.text, out.textRect,
            babylon::ui::TextAlign::Left, JonesWeaponWheelHint::TextColor(false), fade);
    }
}

void JonesItemRowHint_Reset(void)
{
    g_moveLeft = Binding{};
    g_moveRight = Binding{};
    g_use = Binding{};
    g_close = Binding{};
    g_bPad = false;
}

#ifdef J3D_TEST
JonesItemRowHintForTest JonesItemRowHint_DescribeForTest(const babylon::ui::Painter& painter,
    babylon::ui::FontId font, float canvasWidth, bool bPad)
{
    g_bPad = bPad;
    const babylon::ui::Rect panelRect = JonesItemRowTreasureView_GetPanelRect(
        painter, font, JonesItemRowMenu_GetHeader(), canvasWidth);
    LineLayout layout;
    BuildLayout(painter, font, canvasWidth, bPad, &panelRect, &layout);

    JonesItemRowHintForTest out;
    out.bShown = layout.bShown;
    out.bPad = layout.bPad;
    out.backdrop = layout.backdrop;
    for ( int part = 0; part < kNumParts; ++part )
    {
        const PartLayout& src = layout.aParts[part];
        JonesItemRowHintPartForTest& dst = out.aParts[part];
        dst.text = src.text;
        dst.numIcons = src.numIcons;
        dst.textRect = src.textRect;
        for ( int i = 0; i < src.numIcons && i < 2; ++i )
        {
            dst.aIconPaths[i] = src.aIconPaths[i];
            dst.aIconRects[i] = src.aIconRects[i];
        }
        dst.bHasIcons = src.numIcons > 0;
    }
    return out;
}
#endif
