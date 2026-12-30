// Added: the small internal helpers shared by the weapon wheel's hint lines: the line geometry,
// the pad or keyboard/mouse button icon lookup, the opener latched through the closing fade and
// the backdrop, text and icon drawing with the wheel's fade. Both hint files include this
// instead of copying them.
#ifndef JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHINT_H
#define JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHINT_H
#ifndef __cplusplus
#error "JonesWeaponWheelHint.h is C++ only: it names babylon::ui and control types."
#endif

#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesHudPadIcons.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>

#include <std/Babylon/stdBabylonEvents.h>

#include <babylon/input/InputState.h>
#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>
#include <babylon/uirender/RenderPainter.h>

#include <cstddef>
#include <string>

namespace JonesWeaponWheelHint
{
    inline constexpr float kCenterY           = 432.0f;
    inline constexpr float kLineHeight        = 20.0f;
    inline constexpr float kIconSize          = 16.0f;
    inline constexpr float kPadding           = 8.0f;
    inline constexpr float kGap               = 6.0f;
    // The wheel's dimmed alpha for an unavailable place's icon.
    inline constexpr float kUnavailableAlpha  = 0.35f;

    inline constexpr babylon::ui::Color kBackdrop{ 0.0f, 0.0f, 0.0f, 0.45f };
    inline constexpr babylon::ui::Color kText{ 0.95f, 0.92f, 0.85f, 1.0f };

    struct Binding
    {
        bool bBound = false;
        std::string path;
        babylon::ui::ImageId icon = 0;
    };

#ifdef J3D_TEST
    inline const JonesControlsScheme* g_pSchemeForTest = nullptr;
#endif

    inline const JonesControlsScheme* ActiveScheme(void)
    {
#ifdef J3D_TEST
        if ( g_pSchemeForTest )
        {
            return g_pSchemeForTest;
        }
#endif
        return JonesControlSchemes_GetActiveScheme();
    }

#ifdef J3D_TEST
    inline void SetSchemeForTest(const JonesControlsScheme* pScheme)
    {
        g_pSchemeForTest = pScheme;
    }
#endif

    inline const char* PromptSet(void)
    {
        return JonesHudPadIcons_GetSet(stdBabylonEvents_InputState().lastDevice());
    }

    inline void ResolveBinding(Binding& binding, JonesControlActions action,
        const JonesControlsScheme* pScheme, JonesUiButtonLayoutDevice device, const char* pSet)
    {
        binding.bBound = false;
        binding.path.clear();

        std::size_t controlId = 0;
        if ( !pScheme
            || !JonesUiButtonLayout_GetDeviceBinding(*pScheme, action, device, controlId) )
        {
            return;
        }

        binding.bBound = true;
        binding.path = JonesUiButtonLayout_GetPromptIconPath(controlId, device, pSet);
    }

    // Added: resolves a fixed control (Q or a mouse button) on one device.
    inline void ResolveControl(Binding& binding, std::size_t controlId,
        JonesUiButtonLayoutDevice device, const char* pSet)
    {
        binding.bBound = true;
        binding.path = JonesUiButtonLayout_GetPromptIconPath(controlId, device, pSet);
    }

    // Added: the opener of the last open wheel, kept while it fades out, so switching the
    // opener then does not swap the icons during the fade.
    inline bool g_bOpenerLatched = false;
    inline bool g_bLatchedOpenedByPad = false;

    inline void LatchOpener(void)
    {
        const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
        if ( pState && pState->bOpen )
        {
            g_bOpenerLatched = true;
            g_bLatchedOpenedByPad = JonesWeaponWheelGame_IsOpenedByPad();
        }
    }

    inline void ResetOpener(void)
    {
        g_bOpenerLatched = false;
        g_bLatchedOpenedByPad = false;
    }

    inline bool OpenedByPad(void)
    {
        return g_bOpenerLatched && g_bLatchedOpenedByPad;
    }

    inline bool OpenedByKeyboardKey(void)
    {
        return g_bOpenerLatched && !g_bLatchedOpenedByPad;
    }

    inline void LoadIcon(JonesHudWidgetFrame& frame, Binding& binding)
    {
        binding.icon = binding.bBound && !binding.path.empty()
            ? frame.LoadIcon(binding.path.c_str()) : 0;
    }

    inline babylon::ui::Color TextColor(bool bDimmed)
    {
        babylon::ui::Color color = kText;
        if ( bDimmed )
        {
            color.a *= kUnavailableAlpha;
        }
        return color;
    }

    inline void DrawBackdrop(babylon::uirender::RenderPainter& painter,
        const babylon::ui::Rect& rect, float fade)
    {
        babylon::ui::Color backdrop = kBackdrop;
        backdrop.a *= fade;
        painter.fillRect(rect, backdrop);
    }

    inline void DrawText(babylon::uirender::RenderPainter& painter, babylon::ui::FontId font,
        const std::string& text, const babylon::ui::Rect& rect,
        babylon::ui::TextAlign align, const babylon::ui::Color& color, float fade)
    {
        babylon::ui::Color tint = color;
        tint.a *= fade;
        painter.drawText(font, text, rect, align, tint);
    }

    inline void DrawIcon(babylon::uirender::RenderPainter& painter,
        babylon::ui::ImageId icon, const babylon::ui::Rect& rect, float fade)
    {
        if ( icon == 0 )
        {
            return;
        }
        const babylon::ui::Color tint{ 1.0f, 1.0f, 1.0f, fade };
        painter.drawImage(icon, rect, tint);
    }
}

#endif // JONES3D_PLATFORM_BABYLON_JONESWEAPONWHEELHINT_H
