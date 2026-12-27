// Added: the drawing and layout helpers of the Button Layout screen.
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayoutCallouts.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiAssets.h>
#include <Jones3D/Platform/Babylon/JonesUiContext.h>
#include <Jones3D/Platform/Babylon/JonesUiModal.h>
#include <Jones3D/Platform/Babylon/JonesUiPrompts.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>

#include <sith/Devices/sithControl.h>

#include <babylon/files/FileSystem.h>
#include <babylon/platform/Keys.h>
#include <babylon/input/InputState.h>
#include <babylon/ui/Binding.h>
#include <babylon/ui/Screen.h>
#include <babylon/ui/UiEvent.h>
#include <babylon/ui/Widget.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayoutInternal.h>

using namespace JonesUiButtonLayoutInternal;

namespace
{
    constexpr float kCanvasHeight = 480.0f;
    constexpr float kMargin       = 24.0f;
    constexpr float kHeaderRuleY  = 76.0f;
    constexpr float kListTop      = 94.0f;
    constexpr float kListGap      = 6.0f;
    constexpr float kListRowHeight = 34.0f;
    constexpr float kResetRowHeight = 28.0f;
    constexpr float kIconSize      = 24.0f;
    constexpr float kScrollWidth   = 4.0f;
    constexpr float kListWidthFraction = 0.40f;

    constexpr const char* kCategoryController = "CONTROLLER";          // TODO: [COMPAT]
    constexpr const char* kCategoryKeyboard   = "KEYBOARD & MOUSE";    // TODO: [COMPAT]

    constexpr const char* kPressPadText       = "Press a button...";   // TODO: [COMPAT]
    constexpr const char* kPressKeyText       = "Press a key...";      // TODO: [COMPAT]
    constexpr const char* kUnboundText        = "Not bound";           // TODO: [COMPAT]

    constexpr babylon::ui::Color kRowFill      = { 0.03f, 0.03f, 0.05f, 0.72f };
    constexpr babylon::ui::Color kRowBorder    = { 0.80f, 0.76f, 0.66f, 0.35f };
    constexpr babylon::ui::Color kFocusBorder  = { 1.00f, 0.88f, 0.60f, 0.95f };
    constexpr babylon::ui::Color kAccent       = { 1.00f, 0.82f, 0.45f, 1.00f };
    constexpr babylon::ui::Color kWarmGrey     = { 0.78f, 0.74f, 0.66f, 0.85f };
    constexpr babylon::ui::Color kRule         = { 0.80f, 0.76f, 0.66f, 0.40f };
    constexpr babylon::ui::Color kGlowOuter    = { 1.00f, 0.72f, 0.32f, 0.08f };
    constexpr babylon::ui::Color kGlowInner    = { 1.00f, 0.80f, 0.45f, 0.16f };
    constexpr babylon::ui::Color kScrollTrack  = { 1.00f, 1.00f, 1.00f, 0.10f };
    constexpr babylon::ui::Color kScrollThumb  = { 1.00f, 0.88f, 0.60f, 0.65f };

    void DrawBorder(babylon::ui::Painter& painter, const babylon::ui::Rect& rect,
        const babylon::ui::Color& color, float width)
    {
        painter.fillRect(babylon::ui::Rect{ rect.x, rect.y, rect.width, width }, color);
        painter.fillRect(babylon::ui::Rect{ rect.x, rect.y + rect.height - width,
            rect.width, width }, color);
        painter.fillRect(babylon::ui::Rect{ rect.x, rect.y, width, rect.height }, color);
        painter.fillRect(babylon::ui::Rect{ rect.x + rect.width - width, rect.y,
            width, rect.height }, color);
    }

    void DrawPadlock(babylon::ui::Painter& painter, float x, float y,
        const babylon::ui::Color& color)
    {
        // A 10 x 12 padlock: a filled body with a thin three-piece shackle.
        painter.fillRect(babylon::ui::Rect{ x + 2.0f, y, 1.0f, 5.0f }, color);
        painter.fillRect(babylon::ui::Rect{ x + 8.0f, y, 1.0f, 5.0f }, color);
        painter.fillRect(babylon::ui::Rect{ x + 2.0f, y, 7.0f, 1.0f }, color);
        painter.fillRect(babylon::ui::Rect{ x, y + 5.0f, 10.0f, 7.0f }, color);
    }

    float ListWidth(const babylon::ui::Size& canvas)
    {
        return std::max(220.0f, canvas.width * kListWidthFraction);
    }

    void DrawScrollbar(const JonesUiButtonLayoutModel& model, babylon::ui::Painter& painter,
        const babylon::ui::Size& canvas)
    {
        if ( model.rows.size() <= kJonesUiButtonLayoutVisibleRows )
        {
            return;
        }

        const float listHeight = kJonesUiButtonLayoutVisibleRows * kListRowHeight
            + (kJonesUiButtonLayoutVisibleRows - 1) * kListGap;
        const float x = kMargin + ListWidth(canvas) + 10.0f;
        painter.fillRect(babylon::ui::Rect{ x, kListTop, kScrollWidth, listHeight },
            kScrollTrack);

        const float thumbHeight = std::max(24.0f, listHeight
            * (float)kJonesUiButtonLayoutVisibleRows / (float)model.rows.size());
        const std::size_t maxScroll = model.rows.size() - kJonesUiButtonLayoutVisibleRows;
        const float thumbY = maxScroll == 0 ? kListTop
            : kListTop + (listHeight - thumbHeight) * (float)model.scroll / (float)maxScroll;
        painter.fillRect(babylon::ui::Rect{ x, thumbY, kScrollWidth, thumbHeight },
            kScrollThumb);
    }
}

namespace JonesUiButtonLayoutInternal
{
    JonesUiButtonLayoutAssets LoadAssets(babylon::uirender::RenderPainter& painter,
        babylon::files::FileSystem& files, const JonesControlsScheme& scheme,
        JonesUiButtonLayoutDevice device, const char* pSet)
    {
        JonesUiButtonLayoutAssets assets;
        if ( device == JonesUiButtonLayoutDevice::Controller )
        {
            assets.diagram = JonesUiAssets_LoadPng(painter, files,
                "prompts/xbox/XboxSeriesX_Diagram_Simple.png");
        }
        else
        {
            assets.mouse = JonesUiAssets_LoadPng(painter, files,
                "prompts/keyboard/Mouse_Simple_Key_Dark.png");
        }

        const auto load = [&](std::size_t controlId)
        {
            if ( controlId == kJonesUiButtonLayoutNoControl || assets.icons.count(controlId) )
            {
                return;
            }
            const std::string path = device == JonesUiButtonLayoutDevice::Controller
                ? ControllerIconPath(controlId, pSet) : KeyboardIconPath(controlId);
            if ( !path.empty() )
            {
                assets.icons[controlId] = JonesUiAssets_LoadPng(painter, files, path.c_str());
            }
        };

        for ( std::size_t action = 0; action < JONESCONTROL_ACTION_NUMACTIONS; ++action )
        {
            std::size_t controlId = 0;
            if ( JonesUiButtonLayout_GetDeviceBinding(scheme, (JonesControlActions)action,
                    device, controlId) )
            {
                load(controlId);
            }

            if ( device == JonesUiButtonLayoutDevice::Controller )
            {
                const JonesUiStickOwnership ownership =
                    JonesUiControls_GetModernStickOwnership((JonesControlActions)action);
                if ( ownership == JonesUiStickOwnership::Left )
                {
                    load(JONESCONFIG_JOYAXISKID_UP);
                }
                else if ( ownership == JonesUiStickOwnership::Right )
                {
                    load(JONESCONTROLSCHEMES_JOYAXIS_RX_POS);
                }
            }
        }

        return assets;
    }

    babylon::ui::Rect RowRect(const babylon::ui::Size& canvas, std::size_t visualRow)
    {
        return babylon::ui::Rect{ kMargin,
            kListTop + (float)visualRow * (kListRowHeight + kListGap),
            ListWidth(canvas), kListRowHeight };
    }

    // Added: the visible Reset row under the action list. The prompt bar starts below it.
    babylon::ui::Rect ResetRowRect(const babylon::ui::Size& canvas)
    {
        return babylon::ui::Rect{ kMargin,
            kListTop + (float)kJonesUiButtonLayoutVisibleRows * (kListRowHeight + kListGap),
            ListWidth(canvas), kResetRowHeight };
    }
}

void JonesUiButtonLayout_Draw(const JonesUiButtonLayoutModel& model,
    babylon::ui::Painter& painter, const babylon::ui::Size& canvas,
    const babylon::ui::Skin& skin, const JonesUiButtonLayoutAssets& assets)
{
    using babylon::ui::Rect;
    using babylon::ui::TextAlign;

    const babylon::ui::FontId titleFont = skin.titleFont;
    const babylon::ui::FontId rowFont = skin.textFont;

    const char* pCategory = JonesUiText_Get(model.device == JonesUiButtonLayoutDevice::Controller
        ? kCategoryController : kCategoryKeyboard);
    painter.drawText(rowFont, pCategory, Rect{ kMargin, 16.0f, canvas.width - 2.0f * kMargin, 14.0f },
        TextAlign::Left, kWarmGrey);
    painter.drawText(titleFont, JonesUiText_Get(kTitleText),
        Rect{ kMargin, 32.0f, canvas.width - 2.0f * kMargin, 34.0f }, TextAlign::Left,
        skin.title);
    painter.fillRect(Rect{ kMargin, kHeaderRuleY, canvas.width - 2.0f * kMargin, 1.0f }, kRule);

    const float listWidth = ListWidth(canvas);
    const float listHeight = kJonesUiButtonLayoutVisibleRows * kListRowHeight
        + (kJonesUiButtonLayoutVisibleRows - 1) * kListGap;

    painter.pushClip(Rect{ kMargin - 16.0f, kListTop - 4.0f, listWidth + 36.0f,
        listHeight + 8.0f });
    for ( std::size_t visual = 0; visual < kJonesUiButtonLayoutVisibleRows; ++visual )
    {
        const std::size_t index = model.scroll + visual;
        if ( index >= model.rows.size() )
        {
            break;
        }

        const JonesUiButtonLayoutRow& row = model.rows[index];
        const Rect rect = RowRect(canvas, visual);
        const bool bFocused = index == model.focus;

        if ( bFocused )
        {
            painter.fillRect(Rect{ rect.x - 8.0f, rect.y - 5.0f, rect.width + 16.0f,
                rect.height + 10.0f }, kGlowOuter);
            painter.fillRect(Rect{ rect.x - 4.0f, rect.y - 2.0f, rect.width + 8.0f,
                rect.height + 4.0f }, kGlowInner);
        }

        painter.fillRect(rect, kRowFill);
        DrawBorder(painter, rect, bFocused ? kFocusBorder : kRowBorder, 1.0f);

        if ( bFocused && !skin.focusMarker.empty() )
        {
            painter.drawText(rowFont, skin.focusMarker,
                Rect{ kMargin - 18.0f, rect.y, 14.0f, rect.height }, TextAlign::Left,
                kAccent);
        }

        std::string label = row.name;
        if ( bFocused && model.capturing )
        {
            label = JonesUiText_Get(model.device == JonesUiButtonLayoutDevice::Controller
                ? kPressPadText : kPressKeyText);
        }
        const float iconSpace = kIconSize + 16.0f;
        const float lockSpace = row.stickOwnership != JonesUiStickOwnership::None ? 18.0f : 0.0f;
        babylon::ui::Color labelColor = bFocused ? skin.textFocused : skin.text;
        if ( row.stickOwnership != JonesUiStickOwnership::None )
        {
            labelColor.a *= 0.7f;
        }
        painter.drawText(rowFont, label,
            Rect{ rect.x + 12.0f, rect.y,
                rect.width - 24.0f - iconSpace - lockSpace, rect.height },
            TextAlign::Left, labelColor);

        if ( row.stickOwnership != JonesUiStickOwnership::None )
        {
            const auto icon = assets.icons.find(row.controlId);
            const float iconX = rect.x + rect.width - 12.0f - kIconSize;
            const Rect iconRect{ iconX, rect.y + (rect.height - kIconSize) * 0.5f,
                kIconSize, kIconSize };
            if ( icon != assets.icons.end() && icon->second != 0 )
            {
                painter.drawImage(icon->second, iconRect);
                painter.fillRect(iconRect, babylon::ui::Color{ 0.0f, 0.0f, 0.0f, 0.30f });
            }

            babylon::ui::Color lockColor = kWarmGrey;
            lockColor.a *= 0.80f;
            DrawPadlock(painter, iconX - 18.0f, rect.y + (rect.height - 12.0f) * 0.5f,
                lockColor);
        }
        else if ( row.controlId != kJonesUiButtonLayoutNoControl )
        {
            const auto icon = assets.icons.find(row.controlId);
            if ( icon != assets.icons.end() && icon->second != 0 )
            {
                painter.drawImage(icon->second,
                    Rect{ rect.x + rect.width - 12.0f - kIconSize,
                        rect.y + (rect.height - kIconSize) * 0.5f, kIconSize, kIconSize });
            }
            else
            {
                const float textWidth = painter.measureText(rowFont, row.binding).width;
                const float capWidth = std::max(30.0f, textWidth + 12.0f);
                const Rect cap{ rect.x + rect.width - 12.0f - capWidth,
                    rect.y + (rect.height - 24.0f) * 0.5f, capWidth, 24.0f };
                if ( model.device == JonesUiButtonLayoutDevice::KeyboardMouse )
                {
                    painter.fillRect(cap, kRowFill);
                    DrawBorder(painter, cap, bFocused ? kFocusBorder : kRowBorder, 1.0f);
                }
                painter.drawText(rowFont, row.binding, cap, TextAlign::Center,
                    bFocused ? skin.textFocused : skin.text);
            }
        }
        else
        {
            painter.drawText(rowFont, JonesUiText_Get(kUnboundText),
                Rect{ rect.x + rect.width - 12.0f - 100.0f, rect.y, 100.0f, rect.height },
                TextAlign::Right, bFocused ? skin.textFocused : skin.textDisabled);
        }
    }
    painter.popClip();

    // Added: the visible Reset button under the list, so the action is not only a hidden shortcut.
    const Rect resetRect = ResetRowRect(canvas);
    painter.fillRect(resetRect, kRowFill);
    DrawBorder(painter, resetRect, kRowBorder, 1.0f);
    painter.drawText(rowFont, JonesUiText_Get(kResetText),
        Rect{ resetRect.x + 12.0f, resetRect.y, resetRect.width - 24.0f, resetRect.height },
        TextAlign::Left, skin.text);

    DrawScrollbar(model, painter, canvas);

    JonesUiButtonLayout_DrawCallouts(model, painter, canvas, skin, assets);
}

#ifdef J3D_TEST
babylon::ui::Rect JonesUiButtonLayout_ResetRowRectForTest(const babylon::ui::Size& canvas)
{
    return ResetRowRect(canvas);
}
#endif
