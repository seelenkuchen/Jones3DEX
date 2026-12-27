// Added: the right side of the Button Layout screen: the pad diagram with its callouts and the
// mouse diagram with the mouse button callouts.
#include <Jones3D/Platform/Babylon/JonesUiButtonLayoutCallouts.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiAssets.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>

#include <sith/Devices/sithControl.h>

#include <babylon/ui/Painter.h>
#include <babylon/ui/Skin.h>
#include <babylon/ui/Types.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <Jones3D/Platform/Babylon/JonesUiButtonLayoutInternal.h>

using namespace JonesUiButtonLayoutInternal;

namespace
{
    constexpr float kMargin       = 24.0f;
    constexpr float kListWidthFraction = 0.40f;

    constexpr babylon::ui::Color kRowFill      = { 0.03f, 0.03f, 0.05f, 0.72f };
    constexpr babylon::ui::Color kRowBorder    = { 0.80f, 0.76f, 0.66f, 0.35f };
    constexpr babylon::ui::Color kAccent       = { 1.00f, 0.82f, 0.45f, 1.00f };
    constexpr babylon::ui::Color kCallout      = { 0.86f, 0.82f, 0.74f, 0.90f };

    constexpr float kCalloutLineHeight = 18.0f;
    constexpr float kControllerGap     = 26.0f;
    constexpr float kLabelTop          = 100.0f;
    constexpr float kLabelBottom       = 428.0f;

    enum class CalloutSide
    {
        Left,
        Right,
    };

    struct CalloutAnchor
    {
        std::size_t controlId;
        std::vector<std::size_t> controls;
        float x;
        float y;
        bool bHasVia;
        float via;
        CalloutSide side;
    };

    const std::vector<CalloutAnchor>& Anchors()
    {
        using babylon::platform::GamepadButton;
        static const std::vector<CalloutAnchor> anchors = {
            { AxisControlId(babylon::platform::GamepadAxis::LeftTrigger, 1),
              { AxisControlId(babylon::platform::GamepadAxis::LeftTrigger, 1) },
              0.21f, 0.09f, false, 0.09f, CalloutSide::Left },
            { ControllerControlId(GamepadButton::LeftShoulder), { ControllerControlId(GamepadButton::LeftShoulder) },
              0.17f, 0.205f, false, 0.205f, CalloutSide::Left },
            { ControllerControlId(GamepadButton::Back), { ControllerControlId(GamepadButton::Back) },
              0.433f, 0.405f, true, 0.335f, CalloutSide::Left },
            { JONESCONFIG_JOYAXISKID_UP,
              { JONESCONFIG_JOYAXISKID_UP, JONESCONFIG_JOYAXISKID_DOWN,
                JONESCONFIG_JOYAXISKID_LEFT, JONESCONFIG_JOYAXISKID_RIGHT },
              0.20f, 0.43f, false, 0.43f, CalloutSide::Left },
            { ControllerControlId(GamepadButton::LeftStick), { ControllerControlId(GamepadButton::LeftStick) },
              0.21f, 0.49f, false, 0.49f, CalloutSide::Left },
            { ControllerControlId(GamepadButton::DpadLeft),
              { ControllerControlId(GamepadButton::DpadLeft),
                ControllerControlId(GamepadButton::DpadRight),
                ControllerControlId(GamepadButton::DpadUp),
                ControllerControlId(GamepadButton::DpadDown) },
              0.30f, 0.655f, false, 0.655f, CalloutSide::Left },
            { AxisControlId(babylon::platform::GamepadAxis::RightTrigger, 1),
              { AxisControlId(babylon::platform::GamepadAxis::RightTrigger, 1) },
              0.79f, 0.09f, false, 0.09f, CalloutSide::Right },
            { ControllerControlId(GamepadButton::RightShoulder), { ControllerControlId(GamepadButton::RightShoulder) },
              0.83f, 0.205f, false, 0.205f, CalloutSide::Right },
            { ControllerControlId(GamepadButton::North), { ControllerControlId(GamepadButton::North) },
              0.783f, 0.338f, false, 0.338f, CalloutSide::Right },
            { ControllerControlId(GamepadButton::Start), { ControllerControlId(GamepadButton::Start) },
              0.572f, 0.405f, true, 0.385f, CalloutSide::Right },
            { ControllerControlId(GamepadButton::East), { ControllerControlId(GamepadButton::East) },
              0.848f, 0.427f, false, 0.427f, CalloutSide::Right },
            { ControllerControlId(GamepadButton::West), { ControllerControlId(GamepadButton::West) },
              0.70f, 0.476f, false, 0.476f, CalloutSide::Right },
            { ControllerControlId(GamepadButton::South), { ControllerControlId(GamepadButton::South) },
              0.78f, 0.53f, false, 0.53f, CalloutSide::Right },
            { JONESCONTROLSCHEMES_JOYAXIS_RX_POS,
              { JONESCONTROLSCHEMES_JOYAXIS_RX_NEG, JONESCONTROLSCHEMES_JOYAXIS_RX_POS,
                JONESCONTROLSCHEMES_JOYAXIS_RY_NEG, JONESCONTROLSCHEMES_JOYAXIS_RY_POS },
              0.687f, 0.63f, false, 0.63f, CalloutSide::Right },
            { ControllerControlId(GamepadButton::RightStick), { ControllerControlId(GamepadButton::RightStick) },
              0.68f, 0.715f, false, 0.715f, CalloutSide::Right },
        };
        return anchors;
    }
    struct Segment
    {
        float x0;
        float y0;
        float x1;
        float y1;
    };

    struct Callout
    {
        std::size_t controlId = 0;
        std::vector<std::size_t> controls;
        std::string text;
        std::vector<std::string> lines;
        float anchorX = 0.0f;
        float anchorY = 0.0f;
        float viaY = 0.0f;
        bool bHasVia = false;
        bool bFocused = false;
        CalloutSide side = CalloutSide::Left;
        float channelX = 0.0f;
        float labelTop = 0.0f;
        float labelMiddle = 0.0f;
        float totalHeight = 0.0f;
        float columnX = 0.0f;
        float columnWidth = 0.0f;
        float textX = 0.0f;
        float textWidth = 0.0f;
        bool bHasIcon = false;
        babylon::ui::ImageId iconId = 0;
        babylon::ui::Rect labelRect;
        std::vector<Segment> segments;
    };

    struct ControllerLayout
    {
        babylon::ui::Rect image;
        float rightX = 0.0f;
        float rightWidth = 0.0f;
        std::vector<Callout> left;
        std::vector<Callout> right;
    };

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
    std::string Ellipsize(const babylon::ui::Painter& painter, babylon::ui::FontId font,
        const std::string& text, float width)
    {
        if ( painter.measureText(font, text).width <= width )
        {
            return text;
        }
        const std::string ellipsis = "...";
        if ( painter.measureText(font, ellipsis).width > width )
        {
            return std::string();
        }
        std::string cut = text;
        while ( !cut.empty() )
        {
            cut.pop_back();
            if ( painter.measureText(font, cut + ellipsis).width <= width )
            {
                break;
            }
        }
        return cut + ellipsis;
    }
    // Greedily wraps text into at most maxLines lines. When words remain after the last line,
    // they are appended to it and the line is ellipsized, so a label never runs past its column.
    std::vector<std::string> WrapLines(const babylon::ui::Painter& painter,
        babylon::ui::FontId font, const std::string& text, float width, std::size_t maxLines)
    {
        std::vector<std::string> lines;
        std::size_t pos = 0;
        while ( pos < text.size() && lines.size() < maxLines )
        {
            while ( pos < text.size() && text[pos] == ' ' )
            {
                ++pos;
            }
            if ( pos >= text.size() )
            {
                break;
            }
            const std::size_t end = text.find(' ', pos);
            const std::string word = text.substr(pos, end == std::string::npos
                ? std::string::npos : end - pos);
            std::string candidate = lines.empty() || !lines.back().empty()
                ? (lines.empty() ? word : lines.back() + " " + word) : word;

            if ( lines.empty() || painter.measureText(font, candidate).width <= width )
            {
                if ( lines.empty() )
                {
                    lines.push_back(word);
                }
                else
                {
                    lines.back() = candidate;
                }
            }
            else
            {
                lines.push_back(word);
            }
            pos = end == std::string::npos ? text.size() : end;
        }
        while ( pos < text.size() )
        {
            while ( pos < text.size() && text[pos] == ' ' )
            {
                ++pos;
            }
            if ( pos >= text.size() )
            {
                break;
            }
            const std::size_t end = text.find(' ', pos);
            const std::string word = text.substr(pos, end == std::string::npos
                ? std::string::npos : end - pos);
            lines.back() += " " + word;
            pos = end == std::string::npos ? text.size() : end;
        }
        for ( std::string& line : lines )
        {
            line = Ellipsize(painter, font, line, width);
        }
        return lines;
    }
    float ListWidth(const babylon::ui::Size& canvas)
    {
        return std::max(220.0f, canvas.width * kListWidthFraction);
    }
    const JonesControlsScheme* FindScheme(const JonesUiButtonLayoutModel& model)
    {
        if ( model.pConfig && model.schemeIndex < model.pConfig->numSchemes )
        {
            return &model.pConfig->aSchemes[model.schemeIndex];
        }
        return nullptr;
    }
    std::size_t FocusedControl(const JonesUiButtonLayoutModel& model)
    {
        return model.focus < model.rows.size()
            ? model.rows[model.focus].controlId : kJonesUiButtonLayoutNoControl;
    }
    bool CollectCallout(const JonesUiButtonLayoutModel& model,
        const JonesControlsScheme* pScheme, const babylon::ui::Painter& painter,
        babylon::ui::FontId rowFont, std::size_t focusedControl, std::size_t controlId,
        const std::vector<std::size_t>& controls, float normalizedX, float normalizedY,
        bool bHasVia, float viaNormalized, CalloutSide side, const babylon::ui::Rect& image,
        float textWidth, const char* pOverrideText, Callout& callout)
    {
        std::vector<JonesControlActions> actions;
        std::vector<std::string> names;
        if ( pScheme )
        {
            for ( std::size_t action = 0; action < JONESCONTROL_ACTION_NUMACTIONS; ++action )
            {
                const std::size_t count = JonesControlSchemes_GetNumBindings(pScheme,
                    (JonesControlActions)action);
                for ( std::size_t index = 0; index < count; ++index )
                {
                    std::size_t bound = 0;
                    if ( JonesControlSchemes_GetBinding(pScheme, (JonesControlActions)action,
                            index, &bound)
                        && JonesUiButtonLayout_IsDeviceControl(bound, model.device)
                        && std::find(controls.begin(), controls.end(), bound) != controls.end() )
                    {
                        actions.push_back((JonesControlActions)action);
                        names.push_back(action < model.rows.size()
                            ? model.rows[action].name : CapActionName((JonesControlActions)action));
                        break;
                    }
                }
            }
        }
        if ( names.empty() && !pOverrideText )
        {
            return false;
        }
        std::string text;
        const bool bStickMove = controls.size() == 4
            && std::find(controls.begin(), controls.end(), JONESCONFIG_JOYAXISKID_UP)
                != controls.end()
            && actions.size() == 4
            && std::find(actions.begin(), actions.end(), JONESCONTROL_ACTION_WALKFORWARD)
                != actions.end()
            && std::find(actions.begin(), actions.end(), JONESCONTROL_ACTION_WALKBACK)
                != actions.end()
            && std::find(actions.begin(), actions.end(), JONESCONTROL_ACTION_TURNLEFT)
                != actions.end()
            && std::find(actions.begin(), actions.end(), JONESCONTROL_ACTION_TURNRIGHT)
                != actions.end();
        if ( pOverrideText )
        {
            text = pOverrideText;
        }
        else if ( bStickMove )
        {
            text = JonesUiText_Get("Move");
        }
        else
        {
            for ( std::size_t cur = 0; cur < names.size(); ++cur )
            {
                if ( cur > 0 )
                {
                    text += " | ";
                }
                text += names[cur];
            }
        }
        callout.controlId = controlId;
        callout.controls = controls;
        callout.text = text;
        callout.lines = WrapLines(painter, rowFont, text, textWidth, 2);
        callout.anchorX = image.x + image.width * normalizedX;
        callout.anchorY = image.y + image.height * normalizedY;
        callout.bHasVia = bHasVia;
        callout.viaY = image.y + image.height * (bHasVia ? viaNormalized : normalizedY);
        callout.side = side;
        callout.bFocused = focusedControl != kJonesUiButtonLayoutNoControl
            && std::find(controls.begin(), controls.end(), focusedControl) != controls.end();
        return true;
    }
    void AddSegment(Callout& callout, float x0, float y0, float x1, float y1)
    {
        if ( std::fabs(x1 - x0) < 0.0001f && std::fabs(y1 - y0) < 0.0001f )
        {
            return;
        }
        callout.segments.push_back(Segment{ x0, y0, x1, y1 });
    }
    ControllerLayout BuildControllerLayout(const JonesUiButtonLayoutModel& model,
        const babylon::ui::Painter& painter, const babylon::ui::Size& canvas,
        const babylon::ui::Skin& skin, const JonesUiButtonLayoutAssets& assets)
    {
        ControllerLayout layout;
        const babylon::ui::FontId rowFont = skin.textFont;
        const float listWidth = ListWidth(canvas);
        layout.rightX = kMargin + listWidth + 34.0f;
        layout.rightWidth = std::max(0.0f, canvas.width - layout.rightX - kMargin);
        const float labelWidth = std::min(180.0f,
            std::max(82.0f, layout.rightWidth * 0.22f));
        const float imageWidth = std::min(330.0f, std::max(80.0f, layout.rightWidth
            - 2.0f * (labelWidth + kControllerGap) - 8.0f));
        const float imageHeight = imageWidth * 940.0f / 1452.0f;
        const float labelTop = kLabelTop;
        const float labelHeight = kLabelBottom - kLabelTop;
        const float imageX = layout.rightX + (layout.rightWidth - imageWidth) * 0.5f;
        const float imageY = labelTop + (labelHeight - imageHeight) * 0.5f;
        layout.image = babylon::ui::Rect{ imageX, imageY, imageWidth, imageHeight };

        const std::size_t focusedControl = FocusedControl(model);
        const JonesControlsScheme* pScheme = FindScheme(model);
        const float leftColumnWidth = std::max(1.0f, imageX - kControllerGap
            - layout.rightX);
        const float rightColumnWidth = std::max(1.0f, layout.rightX + layout.rightWidth
            - (imageX + imageWidth + kControllerGap));

        for ( const CalloutAnchor& anchor : Anchors() )
        {
            const float columnWidth = anchor.side == CalloutSide::Left
                ? leftColumnWidth : rightColumnWidth;
            const auto icon = assets.icons.find(anchor.controlId);
            const bool bHasIcon = icon != assets.icons.end() && icon->second != 0;
            const char* pOverrideText = nullptr;
            if ( sithControl_IsModernGamepadStyle() )
            {
                if ( std::find(anchor.controls.begin(), anchor.controls.end(),
                        JONESCONFIG_JOYAXISKID_UP) != anchor.controls.end() )
                {
                    pOverrideText = JonesUiText_Get("Move");
                }
                else if ( std::find(anchor.controls.begin(), anchor.controls.end(),
                        JONESCONTROLSCHEMES_JOYAXIS_RX_POS) != anchor.controls.end() )
                {
                    pOverrideText = JonesUiText_Get("Camera");
                }
            }
            Callout callout;
            if ( !CollectCallout(model, pScheme, painter, rowFont, focusedControl,
                    anchor.controlId, anchor.controls, anchor.x, anchor.y, anchor.bHasVia,
                    anchor.via, anchor.side, layout.image,
                    columnWidth - (bHasIcon ? 20.0f : 0.0f), pOverrideText, callout) )
            {
                continue;
            }
            callout.bHasIcon = bHasIcon;
            if ( bHasIcon )
            {
                callout.iconId = icon->second;
            }
            callout.columnX = anchor.side == CalloutSide::Left
                ? layout.rightX : imageX + imageWidth + kControllerGap;
            callout.columnWidth = columnWidth;
            callout.textX = callout.columnX + (bHasIcon ? 20.0f : 0.0f);
            callout.textWidth = std::max(1.0f, columnWidth - (bHasIcon ? 20.0f : 0.0f));
            (anchor.side == CalloutSide::Left ? layout.left : layout.right)
                .push_back(std::move(callout));
        }
        const auto layoutSide = [&](std::vector<Callout>& callouts, CalloutSide side)
        {
            std::stable_sort(callouts.begin(), callouts.end(),
                [](const Callout& a, const Callout& b) { return a.viaY < b.viaY; });
            if ( callouts.empty() )
            {
                return;
            }
            const float slot = labelHeight / (float)callouts.size();
            for ( std::size_t index = 0; index < callouts.size(); ++index )
            {
                Callout& callout = callouts[index];
                callout.totalHeight = kCalloutLineHeight * (float)callout.lines.size();
                callout.labelMiddle = labelTop + slot * ((float)index + 0.5f);
                callout.labelTop = callout.labelMiddle - callout.totalHeight * 0.5f;
                callout.labelRect = babylon::ui::Rect{ callout.columnX, callout.labelTop,
                    callout.columnWidth, callout.totalHeight };
            }
            std::vector<std::size_t> above;
            std::vector<std::size_t> below;
            for ( std::size_t index = 0; index < callouts.size(); ++index )
            {
                if ( callouts[index].labelMiddle < callouts[index].viaY )
                {
                    above.push_back(index);
                }
                else
                {
                    below.push_back(index);
                }
            }
            std::vector<std::size_t> ranks(callouts.size(), 0);
            for ( std::size_t cur = 0; cur < above.size(); ++cur )
            {
                ranks[above[cur]] = cur;
            }
            for ( std::size_t cur = 0; cur < below.size(); ++cur )
            {
                ranks[below[below.size() - 1 - cur]] = cur;
            }
            const std::size_t needed = std::max(above.size(), below.size());
            const float span = kControllerGap - 8.0f;
            const std::size_t fit = 1 + (std::size_t)std::floor(span / 4.0f + 0.0001f);
            const float spacing = needed <= fit ? 4.0f : span / (float)(needed - 1);
            const float startX = side == CalloutSide::Left
                ? layout.image.x - kControllerGap + 4.0f
                : layout.image.x + layout.image.width + kControllerGap - 4.0f;

            for ( std::size_t index = 0; index < callouts.size(); ++index )
            {
                Callout& callout = callouts[index];
                const float distance = 4.0f + (float)ranks[index] * spacing;
                callout.channelX = side == CalloutSide::Left
                    ? layout.image.x - distance
                    : layout.image.x + layout.image.width + distance;
                AddSegment(callout, startX, callout.labelMiddle,
                    callout.channelX, callout.labelMiddle);
                AddSegment(callout, callout.channelX, callout.labelMiddle,
                    callout.channelX, callout.viaY);
                AddSegment(callout, callout.channelX, callout.viaY,
                    callout.anchorX, callout.viaY);
                if ( callout.bHasVia )
                {
                    AddSegment(callout, callout.anchorX, callout.viaY,
                        callout.anchorX, callout.anchorY);
                }
            }
        };

        layoutSide(layout.left, CalloutSide::Left);
        layoutSide(layout.right, CalloutSide::Right);
        return layout;
    }
    void DrawSegment(babylon::ui::Painter& painter, const Segment& segment,
        const babylon::ui::Color& color)
    {
        const float dx = std::fabs(segment.x1 - segment.x0);
        const float dy = std::fabs(segment.y1 - segment.y0);
        if ( dx >= dy )
        {
            painter.fillRect(babylon::ui::Rect{ std::min(segment.x0, segment.x1), segment.y0,
                dx, 1.0f }, color);
        }
        else
        {
            painter.fillRect(babylon::ui::Rect{ segment.x0,
                std::min(segment.y0, segment.y1), 1.0f, dy }, color);
        }
    }
    void DrawControllerCallout(babylon::ui::Painter& painter, babylon::ui::FontId rowFont,
        const Callout& callout)
    {
        const babylon::ui::Color color = callout.bFocused ? kAccent : kCallout;
        if ( callout.bHasIcon )
        {
            painter.drawImage(callout.iconId,
                babylon::ui::Rect{ callout.columnX,
                    callout.labelTop + (callout.totalHeight - 16.0f) * 0.5f,
                    16.0f, 16.0f });
        }
        for ( std::size_t line = 0; line < callout.lines.size(); ++line )
        {
            painter.drawText(rowFont, callout.lines[line],
                babylon::ui::Rect{ callout.textX,
                    callout.labelTop + kCalloutLineHeight * (float)line, callout.textWidth,
                    kCalloutLineHeight },
                callout.side == CalloutSide::Left
                    ? babylon::ui::TextAlign::Right : babylon::ui::TextAlign::Left,
                color);
        }
        for ( const Segment& segment : callout.segments )
        {
            DrawSegment(painter, segment, color);
        }
        painter.fillRect(babylon::ui::Rect{ callout.anchorX - 1.5f, callout.anchorY - 1.5f,
            3.0f, 3.0f }, color);
    }
    void DrawControllerCallouts(const JonesUiButtonLayoutModel& model,
        babylon::ui::Painter& painter, const babylon::ui::Size& canvas,
        const babylon::ui::Skin& skin, const JonesUiButtonLayoutAssets& assets)
    {
        const ControllerLayout layout = BuildControllerLayout(model, painter, canvas, skin,
            assets);
        if ( assets.diagram != 0 )
        {
            painter.drawImage(assets.diagram, layout.image);
        }
        for ( const Callout& callout : layout.left )
        {
            if ( !callout.bFocused )
            {
                DrawControllerCallout(painter, skin.textFont, callout);
            }
        }
        for ( const Callout& callout : layout.right )
        {
            if ( !callout.bFocused )
            {
                DrawControllerCallout(painter, skin.textFont, callout);
            }
        }
        for ( const Callout& callout : layout.left )
        {
            if ( callout.bFocused )
            {
                DrawControllerCallout(painter, skin.textFont, callout);
            }
        }
        for ( const Callout& callout : layout.right )
        {
            if ( callout.bFocused )
            {
                DrawControllerCallout(painter, skin.textFont, callout);
            }
        }
    }
    void DrawKeyboardMouseCallouts(const JonesUiButtonLayoutModel& model,
        babylon::ui::Painter& painter, const babylon::ui::Size& canvas,
        const babylon::ui::Skin& skin, const JonesUiButtonLayoutAssets& assets)
    {
        const babylon::ui::FontId rowFont = skin.textFont;
        const float listWidth = ListWidth(canvas);
        const float rightX = kMargin + listWidth + 34.0f;
        const float rightWidth = std::max(0.0f, canvas.width - rightX - kMargin);
        const float labelWidth = std::min(180.0f, std::max(82.0f, rightWidth * 0.22f));
        const float labelGap = 14.0f;

        const std::size_t focusedControl = FocusedControl(model);
        const JonesControlsScheme* pScheme = FindScheme(model);
        std::vector<Callout> leftCallouts;
        std::vector<Callout> rightCallouts;

        const float mouseSize = std::min(260.0f, std::max(80.0f, rightWidth
            - 2.0f * (labelWidth + labelGap) - 8.0f));
        const babylon::ui::Rect image{ rightX + (rightWidth - mouseSize) * 0.5f, 108.0f,
            mouseSize, mouseSize };
        if ( assets.mouse != 0 )
        {
            painter.drawImage(assets.mouse, image);
        }
        const std::size_t aMouse[] = {
            STDCONTROL_KID_MOUSE_LBUTTON, STDCONTROL_KID_MOUSE_RBUTTON,
            STDCONTROL_KID_MOUSE_MBUTTON,
        };
        const float aX[] = { 0.34f, 0.66f, 0.50f };
        const float aY[] = { 0.32f, 0.32f, 0.22f };
        for ( std::size_t cur = 0; cur < std::size(aMouse); ++cur )
        {
            const CalloutSide side = aX[cur] < 0.5f
                ? CalloutSide::Left : CalloutSide::Right;
            const float columnWidth = side == CalloutSide::Left
                ? std::max(1.0f, image.x - labelGap - rightX)
                : std::max(1.0f, rightX + rightWidth - (image.x + image.width + labelGap));
            const bool bHasIcon = assets.icons.find(aMouse[cur]) != assets.icons.end()
                && assets.icons.at(aMouse[cur]) != 0;
            Callout callout;
            if ( CollectCallout(model, pScheme, painter, rowFont, focusedControl, aMouse[cur],
                    { aMouse[cur] }, aX[cur], aY[cur], false, aY[cur], side, image,
                    columnWidth - (bHasIcon ? 20.0f : 0.0f), nullptr, callout) )
            {
                (side == CalloutSide::Left ? leftCallouts : rightCallouts)
                    .push_back(std::move(callout));
            }
        }
        const auto drawCallouts = [&](std::vector<Callout>& callouts, bool bLeft)
        {
            std::sort(callouts.begin(), callouts.end(),
                [](const Callout& a, const Callout& b) { return a.anchorY < b.anchorY; });

            const float columnX = bLeft ? rightX : image.x + image.width + labelGap;
            const float columnWidth = bLeft
                ? std::max(1.0f, image.x - labelGap - rightX)
                : std::max(1.0f, rightX + rightWidth - (image.x + image.width + labelGap));
            const float columnTop = image.y;
            const float columnHeight = image.height;

            for ( std::size_t index = 0; index < callouts.size(); ++index )
            {
                Callout& callout = callouts[index];
                const float slot = columnHeight / (float)callouts.size();
                const float totalHeight = kCalloutLineHeight * (float)callout.lines.size();
                const float y = columnTop + slot * ((float)index + 0.5f) - totalHeight * 0.5f;
                const babylon::ui::Color color = callout.bFocused ? kAccent : kCallout;

                const auto icon = assets.icons.find(callout.controlId);
                const bool bHasIcon = icon != assets.icons.end() && icon->second != 0;
                if ( bHasIcon )
                {
                    painter.drawImage(icon->second,
                        babylon::ui::Rect{ columnX, y + (totalHeight - 16.0f) * 0.5f,
                            16.0f, 16.0f });
                }
                const float textX = columnX + (bHasIcon ? 20.0f : 0.0f);
                const float textWidth = std::max(1.0f, columnWidth - (bHasIcon ? 20.0f : 0.0f));
                for ( std::size_t line = 0; line < callout.lines.size(); ++line )
                {
                    painter.drawText(rowFont, callout.lines[line],
                        babylon::ui::Rect{ textX, y + kCalloutLineHeight * (float)line,
                            textWidth, kCalloutLineHeight },
                        bLeft ? babylon::ui::TextAlign::Right : babylon::ui::TextAlign::Left,
                        color);
                }
                const float lineY = y + totalHeight * 0.5f;
                const float innerX = bLeft
                    ? image.x - labelGap : image.x + image.width + labelGap;
                painter.fillRect(babylon::ui::Rect{ std::min(innerX, callout.anchorX), lineY,
                    std::fabs(callout.anchorX - innerX), 1.0f }, color);
                if ( std::fabs(callout.anchorY - lineY) > 0.5f )
                {
                    painter.fillRect(babylon::ui::Rect{ callout.anchorX,
                        std::min(lineY, callout.anchorY), 1.0f,
                        std::fabs(callout.anchorY - lineY) }, color);
                }
            }
        };

        drawCallouts(leftCallouts, true);
        drawCallouts(rightCallouts, false);

        // The focused key in a clear band below the mouse and its callouts.
        const float largeIcon = 56.0f;
        const float textWidth = std::max(1.0f, rightWidth - largeIcon - 80.0f);
        std::string text = JonesUiText_Get("Not bound");
        std::size_t controlId = kJonesUiButtonLayoutNoControl;
        if ( model.focus < model.rows.size() )
        {
            const JonesUiButtonLayoutRow& row = model.rows[model.focus];
            controlId = row.controlId;
            if ( controlId != kJonesUiButtonLayoutNoControl )
            {
                text = row.binding + " - " + row.name;
            }
        }
        const float measured = painter.measureText(rowFont, text).width;
        const float panelWidth = largeIcon + 16.0f + std::min(measured, textWidth);
        const float x = rightX + (rightWidth - panelWidth) * 0.5f;
        const float y = image.y + image.height + 40.0f;

        const auto icon = assets.icons.find(controlId);
        if ( icon != assets.icons.end() && icon->second != 0 )
        {
            painter.drawImage(icon->second,
                babylon::ui::Rect{ x, y, largeIcon, largeIcon });
        }
        else if ( controlId != kJonesUiButtonLayoutNoControl )
        {
            const babylon::ui::Rect cap{ x, y, largeIcon, largeIcon };
            painter.fillRect(cap, kRowFill);
            DrawBorder(painter, cap, kRowBorder, 1.0f);
            painter.drawText(rowFont, model.rows[model.focus].binding, cap,
                babylon::ui::TextAlign::Center, skin.textFocused);
        }
        painter.drawText(rowFont, Ellipsize(painter, rowFont, text, textWidth),
            babylon::ui::Rect{ x + largeIcon + 16.0f, y, textWidth, largeIcon },
            babylon::ui::TextAlign::Left, skin.textFocused);
    }
}

void JonesUiButtonLayout_DrawCallouts(const JonesUiButtonLayoutModel& model,
    babylon::ui::Painter& painter, const babylon::ui::Size& canvas,
    const babylon::ui::Skin& skin, const JonesUiButtonLayoutAssets& assets)
{
    if ( model.device == JonesUiButtonLayoutDevice::Controller )
    {
        DrawControllerCallouts(model, painter, canvas, skin, assets);
    }
    else
    {
        DrawKeyboardMouseCallouts(model, painter, canvas, skin, assets);
    }
}

#ifdef J3D_TEST
JonesUiButtonLayoutGeometry JonesUiButtonLayout_CalloutLayoutForTest(
    const JonesUiButtonLayoutModel& model, const babylon::ui::Painter& painter,
    const babylon::ui::Size& canvas, const babylon::ui::Skin& skin,
    const JonesUiButtonLayoutAssets& assets)
{
    JonesUiButtonLayoutGeometry geometry;
    if ( model.device != JonesUiButtonLayoutDevice::Controller )
    {
        return geometry;
    }
    const ControllerLayout layout = BuildControllerLayout(model, painter, canvas, skin, assets);
    geometry.drawing = layout.image;
    const auto append = [&](const Callout& callout)
    {
        JonesUiButtonLayoutCalloutGeometry entry;
        entry.controlId = callout.controlId;
        entry.text = callout.text;
        entry.labelRect = callout.labelRect;
        entry.anchor = babylon::ui::Point{ callout.anchorX, callout.anchorY };
        entry.bFocused = callout.bFocused;
        for ( const Segment& segment : callout.segments )
        {
            entry.segments.push_back(JonesUiButtonLayoutSegment{
                babylon::ui::Point{ segment.x0, segment.y0 },
                babylon::ui::Point{ segment.x1, segment.y1 } });
        }
        geometry.callouts.push_back(std::move(entry));
    };
    for ( const Callout& callout : layout.left )
    {
        if ( !callout.bFocused )
        {
            append(callout);
        }
    }
    for ( const Callout& callout : layout.right )
    {
        if ( !callout.bFocused )
        {
            append(callout);
        }
    }
    for ( const Callout& callout : layout.left )
    {
        if ( callout.bFocused )
        {
            append(callout);
        }
    }
    for ( const Callout& callout : layout.right )
    {
        if ( callout.bFocused )
        {
            append(callout);
        }
    }
    return geometry;
}
#endif
