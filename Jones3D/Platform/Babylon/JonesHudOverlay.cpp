// Added: the HUD overlay host; see JonesHudOverlay.h. It owns one present overlay slot and draws
// the fixed table of HUD widgets inside one painter frame at the window's pixel scale (ADR-0035).
#include <Jones3D/Platform/Babylon/JonesHudOverlay.h>

#include <Jones3D/Display/JonesDisplay.h>
#include <Jones3D/Platform/Babylon/JonesHudDpadWidget.h>
#include <Jones3D/Platform/Babylon/JonesHudPromptWidget.h>
#include <Jones3D/Platform/Babylon/JonesItemRowWidget.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiAssets.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <std/Babylon/stdBabylon.h>
#include <std/Babylon/stdRenderBabylon.h>

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/uirender/RenderPainter.h>

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
    constexpr float kJonesHudCanvasHeight = 480.0f;
    constexpr float kJonesHudFontHeight   = 14.0f;

    struct JonesHudOverlayResources
    {
        babylon::render::Device* pDevice = nullptr;
        std::unique_ptr<babylon::uirender::RenderPainter> painter;
        babylon::ui::FontId font = 0;
        std::unordered_map<std::string, babylon::ui::ImageId> icons;
        std::unordered_map<int, babylon::ui::FontId> fonts;

        void Reset(std::span<const JonesHudWidget> widgets)
        {
            const bool bHadResources = pDevice != nullptr || painter || font != 0
                || !icons.empty() || !fonts.empty();
            icons.clear();
            fonts.clear();
            font = 0;
            painter.reset();
            pDevice = nullptr;
            if ( !bHadResources )
            {
                return;
            }
            for ( const JonesHudWidget& widget : widgets )
            {
                if ( widget.pfReset )
                {
                    widget.pfReset();
                }
            }
        }
    };

    JonesHudOverlayResources g_resources;

    // The fixed widget table. The D-pad display draws first, then the interaction prompt, then
    // the weapon wheel and the new inventory row on top.
    const JonesHudWidget g_aJonesHudWidgets[] = {
        { &JonesHudDpadWidget_WantsDraw, &JonesHudDpadWidget_Draw, &JonesHudDpadWidget_Reset,
            &JonesHudDpadWidget_Prepare },
        { &JonesHudPromptWidget_WantsDraw, &JonesHudPromptWidget_Draw, nullptr, nullptr },
        { &JonesWeaponWheelWidget_WantsDraw, &JonesWeaponWheelWidget_Draw,
            &JonesWeaponWheelWidget_Reset, &JonesWeaponWheelWidget_Prepare,
            &JonesWeaponWheelWidget_WantsPrepare },
        { &JonesItemRowWidget_WantsDraw, &JonesItemRowWidget_Draw,
            &JonesItemRowWidget_Reset, &JonesItemRowWidget_Prepare,
            &JonesItemRowWidget_WantsPrepare },
    };

    // Prepares the painter and font for the target height. Recreates everything when the render
    // device changes, so a display restart never leaves a painter on a dead device.
    bool JonesHudOverlay_EnsureResources(StdBabylonContext& context, std::uint32_t height,
        std::span<const JonesHudWidget> widgets)
    {
        if ( !context.pRenderDevice || !context.pFileSystem || height == 0 )
        {
            return false;
        }

        if ( g_resources.pDevice != context.pRenderDevice )
        {
            g_resources.Reset(widgets);
            g_resources.pDevice = context.pRenderDevice;
            g_resources.painter = std::make_unique<babylon::uirender::RenderPainter>(
                *context.pRenderDevice);
        }

        if ( !g_resources.painter )
        {
            return false;
        }

        const float pixelScale = (float)height / kJonesHudCanvasHeight;
        if ( !g_resources.painter->setPixelScale(pixelScale) )
        {
            return false;
        }

        if ( g_resources.font == 0 )
        {
            g_resources.font = JonesUiAssets_LoadFont(*g_resources.painter,
                *context.pFileSystem, "fonts/Jost[wght].ttf", kJonesHudFontHeight);
        }

        return g_resources.font != 0;
    }

    babylon::ui::ImageId JonesHudOverlay_LoadIcon(void* pUser, const char* pPath)
    {
        StdBabylonContext* pContext = static_cast<StdBabylonContext*>(pUser);
        if ( !pContext || !pPath || pPath[0] == '\0' || !g_resources.painter
            || !pContext->pFileSystem )
        {
            return 0;
        }

        const std::string path(pPath);
        const auto found = g_resources.icons.find(path);
        if ( found != g_resources.icons.end() )
        {
            return found->second;
        }

        const babylon::ui::ImageId icon = JonesUiAssets_LoadPng(*g_resources.painter,
            *pContext->pFileSystem, path);
        g_resources.icons.emplace(path, icon);
        return icon;
    }

    babylon::ui::FontId JonesHudOverlay_LoadFont(void* pUser, int canvasHeight)
    {
        StdBabylonContext* pContext = static_cast<StdBabylonContext*>(pUser);
        if ( !pContext || !pContext->pFileSystem || !g_resources.painter
            || canvasHeight <= 0 )
        {
            return 0;
        }

        if ( canvasHeight == (int)kJonesHudFontHeight && g_resources.font != 0 )
        {
            return g_resources.font;
        }

        const auto found = g_resources.fonts.find(canvasHeight);
        if ( found != g_resources.fonts.end() )
        {
            return found->second;
        }

        const babylon::ui::FontId font = JonesUiAssets_LoadFont(*g_resources.painter,
            *pContext->pFileSystem, "fonts/Jost[wght].ttf", (float)canvasHeight);
        g_resources.fonts.emplace(canvasHeight, font);
        return font;
    }

    bool JonesHudOverlay_DrawWidgets(std::span<const JonesHudWidget> widgets,
        babylon::render::CommandList& list, const StdRenderBabylonOverlayTarget& target)
    {
        if ( target.width == 0 || target.height == 0 )
        {
            return false;
        }

        // A menu owns the present overlay while it is open; the HUD stays under it and hidden.
        if ( stdRenderBabylon_HasPresentOverlay() )
        {
            return false;
        }

        // Fixed: the gameplay HUD state is not refreshed while a level or save loads, so hide the
        // HUD widgets on the load screen instead of keeping the last gameplay frame's prompt and
        // D-pad display on it.
        if ( JonesDisplay_IsLoadScreenOpen() )
        {
            return false;
        }

        const std::size_t numWidgets = widgets.size();
        std::vector<bool> aWantsDraw(numWidgets, false);
        std::vector<bool> aWantsPrepare(numWidgets, false);
        bool bAnyWantsDraw    = false;
        bool bAnyWantsPrepare = false;
        for ( std::size_t i = 0; i < numWidgets; ++i )
        {
            const JonesHudWidget& widget = widgets[i];
            aWantsDraw[i] = widget.pfWantsDraw && widget.pfWantsDraw();
            aWantsPrepare[i] = aWantsDraw[i] || (widget.pfWantsPrepare && widget.pfWantsPrepare());
            bAnyWantsDraw    = bAnyWantsDraw || aWantsDraw[i];
            bAnyWantsPrepare = bAnyWantsPrepare || aWantsPrepare[i];
        }
        if ( !bAnyWantsDraw && !bAnyWantsPrepare )
        {
            return false;
        }

        StdBabylonContext* pContext = stdBabylon_GetContext();
        if ( !pContext
            || !JonesHudOverlay_EnsureResources(*pContext, target.height, widgets) )
        {
            return false;
        }

        const float canvasHeight = kJonesHudCanvasHeight;
        const float canvasWidth  = canvasHeight * (float)target.width / (float)target.height;
        JonesHudWidgetFrame frame{
            *g_resources.painter,
            *pContext,
            g_resources.font,
            canvasWidth,
            canvasHeight,
            (float)target.height / canvasHeight,
            &JonesHudOverlay_LoadIcon,
            pContext,
            &JonesHudOverlay_LoadFont,
            pContext,
        };

        for ( std::size_t i = 0; i < numWidgets; ++i )
        {
            if ( aWantsPrepare[i] && widgets[i].pfPrepare )
            {
                widgets[i].pfPrepare(frame);
            }
        }
        if ( !bAnyWantsDraw )
        {
            return false;
        }

        babylon::uirender::FrameTarget frameTarget;
        frameTarget.texture = target.texture;
        frameTarget.format  = target.format;
        frameTarget.load    = babylon::render::LoadOp::Load;
        if ( !g_resources.painter->begin(list, target.width, target.height, frameTarget) )
        {
            return false;
        }

        for ( std::size_t i = 0; i < numWidgets; ++i )
        {
            if ( aWantsDraw[i] && widgets[i].pfDraw )
            {
                widgets[i].pfDraw(frame);
            }
        }

        return g_resources.painter->end();
    }

    bool JonesHudOverlay_Draw(void* pUser, babylon::render::CommandList& list,
        const StdRenderBabylonOverlayTarget& target)
    {
        (void)pUser;
        return JonesHudOverlay_DrawWidgets(g_aJonesHudWidgets, list, target);
    }
}

void JonesHudOverlay_EnsureInstalled(void)
{
    if ( !stdRenderBabylon_IsOpen() || stdRenderBabylon_HasHudOverlay() )
    {
        return;
    }

    // A run that loads a level straight away (startMode 1, --load) shows no menu before the
    // first prompt, so the menu language is settled here too: the string table and the data
    // release are known once JonesMain_Startup has returned. Reading the config again is harmless.
    JonesUiText_ApplyConfig();
    stdRenderBabylon_SetHudOverlay(&JonesHudOverlay_Draw, nullptr);
}

void JonesHudOverlay_Shutdown(void)
{
    stdRenderBabylon_SetHudOverlay(nullptr, nullptr);
    g_resources.Reset(g_aJonesHudWidgets);
}

#ifdef J3D_TEST
bool JonesHudOverlay_DrawForTest(std::span<const JonesHudWidget> widgets,
    babylon::render::CommandList& list, const StdRenderBabylonOverlayTarget& target)
{
    return JonesHudOverlay_DrawWidgets(widgets, list, target);
}

std::span<const JonesHudWidget> JonesHudOverlay_WidgetsForTest(void)
{
    return g_aJonesHudWidgets;
}
#endif
