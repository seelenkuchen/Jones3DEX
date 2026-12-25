// Added: the interaction prompt's HUD widget; see JonesHudPromptWidget.h. The HUD decides once per
// frame what a press would do; this widget only maps that to the active scheme's device binding
// and draws the Xelu icon and verb at the window's pixel scale (ADR-0035).
#include <Jones3D/Platform/Babylon/JonesHudPromptWidget.h>

#include <Jones3D/Display/JonesHudPrompt.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesHudPadIcons.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdBabylonEvents.h>

#include <babylon/input/InputState.h>
#include <babylon/render/CommandList.h>
#include <babylon/uirender/RenderPainter.h>

#include <cstdint>
#include <string>

namespace
{
    constexpr float kJonesHudPromptIconSize     = 20.0f;
    constexpr float kJonesHudPromptGap          = 6.0f;
    constexpr float kJonesHudPromptPadding      = 8.0f;
    constexpr float kJonesHudPromptLineHeight   = 20.0f;
    constexpr float kJonesHudPromptBottomMargin = 20.0f;

    const babylon::ui::Color kJonesHudPromptBackdrop{ 0.0f, 0.0f, 0.0f, 0.45f };
    const babylon::ui::Color kJonesHudPromptText{ 0.95f, 0.92f, 0.85f, 1.0f };

    const char* JonesHudPrompt_Verb(JonesHudInteractionPrompt prompt)
    {
        switch ( prompt )
        {
            case JONESHUD_INTERACTIONPROMPT_PICKUP:    return "Pick up";
            case JONESHUD_INTERACTIONPROMPT_USE:       return "Use";
            case JONESHUD_INTERACTIONPROMPT_DRIVE:     return "Drive";
            case JONESHUD_INTERACTIONPROMPT_PUSH:      return "Push";
            case JONESHUD_INTERACTIONPROMPT_PULL:      return "Pull";
            case JONESHUD_INTERACTIONPROMPT_PUSH_PULL: return "Push | Pull";
            case JONESHUD_INTERACTIONPROMPT_CLIMB_UP:  return "Climb up";
            case JONESHUD_INTERACTIONPROMPT_CLIMB:     return "Climb";
            case JONESHUD_INTERACTIONPROMPT_WHIP_SWING: return "Swing";
            case JONESHUD_INTERACTIONPROMPT_WHIP_CLIMB: return "Climb";
            default:                                   return nullptr;
        }
    }

    babylon::ui::ImageId JonesHudPrompt_BindingIcon(JonesHudWidgetFrame& frame)
    {
        const JonesControlsScheme* pScheme = JonesControlSchemes_GetActiveScheme();
        if ( !pScheme )
        {
            return 0;
        }

        const babylon::input::LastDevice device = stdBabylonEvents_InputState().lastDevice();
        const JonesUiButtonLayoutDevice uiDevice =
            device.device == babylon::input::DeviceClass::KeyboardMouse
            ? JonesUiButtonLayoutDevice::KeyboardMouse
            : JonesUiButtonLayoutDevice::Controller;

        // Added: quick whip's keyboard and pad presses read different rows, so the prompt keeps one
        // action per device. NONE means this device has no binding for the prompt (quick whip's pad
        // in the Classic style), so no icon is drawn.
        const JonesControlActions action =
            uiDevice == JonesUiButtonLayoutDevice::Controller
            ? JonesHudPrompt_GetControllerControl() : JonesHudPrompt_GetControl();
        if ( action == JONESHUD_PROMPTCONTROL_NONE )
        {
            return 0;
        }

        std::size_t controlId = 0;
        if ( !JonesUiButtonLayout_GetDeviceBinding(*pScheme, action, uiDevice, controlId) )
        {
            return 0;
        }

        const char* pSet = device.device == babylon::input::DeviceClass::KeyboardMouse
            ? nullptr
            : JonesHudPadIcons_GetSet(device);
        const std::string path =
            JonesUiButtonLayout_GetPromptIconPath(controlId, uiDevice, pSet);
        return frame.LoadIcon(path.c_str());
    }
}

bool JonesHudPromptWidget_WantsDraw(void)
{
    const JonesHudInteractionPrompt prompt = JonesHudPrompt_GetInteraction();
    // The verb follows the menu language (ADR-0045).
    return JonesUiText_Get(JonesHudPrompt_Verb(prompt)) != nullptr;
}

void JonesHudPromptWidget_Draw(JonesHudWidgetFrame& frame)
{
    const JonesHudInteractionPrompt prompt = JonesHudPrompt_GetInteraction();
    // The verb follows the menu language (ADR-0045).
    const char* pVerb = JonesUiText_Get(JonesHudPrompt_Verb(prompt));
    if ( !pVerb )
    {
        return;
    }

    babylon::uirender::RenderPainter& painter = frame.painter;
    const babylon::ui::ImageId icon = JonesHudPrompt_BindingIcon(frame);

    const float canvasHeight = frame.canvasHeight;
    const float canvasWidth  = frame.canvasWidth;
    const float textWidth    = painter.measureText(frame.font, pVerb).width;
    const float iconWidth    = icon != 0 ? kJonesHudPromptIconSize + kJonesHudPromptGap : 0.0f;
    const float contentWidth = iconWidth + textWidth;
    const float width        = contentWidth + kJonesHudPromptPadding * 2.0f;
    const float x            = (canvasWidth - width) * 0.5f;
    const float y            = canvasHeight - kJonesHudPromptBottomMargin - kJonesHudPromptLineHeight;

    painter.fillRect(babylon::ui::Rect{ x, y, width, kJonesHudPromptLineHeight },
        kJonesHudPromptBackdrop);

    float contentX = x + kJonesHudPromptPadding;
    if ( icon != 0 )
    {
        painter.drawImage(icon, babylon::ui::Rect{ contentX,
            y + (kJonesHudPromptLineHeight - kJonesHudPromptIconSize) * 0.5f,
            kJonesHudPromptIconSize, kJonesHudPromptIconSize });
        contentX += iconWidth;
    }

    painter.drawText(frame.font, pVerb,
        babylon::ui::Rect{ contentX, y, textWidth, kJonesHudPromptLineHeight },
        babylon::ui::TextAlign::Left, kJonesHudPromptText);
}
