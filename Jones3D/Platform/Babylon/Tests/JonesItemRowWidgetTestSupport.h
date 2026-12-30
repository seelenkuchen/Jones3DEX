// Added: the shared fixture, stubs and helpers of the new inventory row's widget tests.
#pragma once

#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHudIcons.h>
#include <Jones3D/Display/JonesItemRowBackdrop.h>
#include <Jones3D/Display/JonesItemRowDeviceInput.h>
#include <Jones3D/Display/JonesItemRowLayout.h>
#include <Jones3D/Display/JonesItemRowMenu.h>
#include <Jones3D/Display/JonesNewInventory.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesHudOverlay.h>
#include <Jones3D/Platform/Babylon/JonesHudWidget.h>
#include <Jones3D/Platform/Babylon/JonesItemRowHeaderView.h>
#include <Jones3D/Platform/Babylon/JonesItemRowHint.h>
#include <Jones3D/Platform/Babylon/JonesItemRowWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiGameplaySettings.h>
#include <Jones3D/Platform/Babylon/JonesUiOptionsHelp.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Devices/sithControl.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/Babylon/stdRenderBabylon.h>

#include <babylon/image/Image.h>
#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/NullDevice.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/ui/Types.h>
#include <babylon/uirender/RenderPainter.h>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

extern "C" void JonesUiTest_SetString(const char* pKey, const char* pValue);

namespace ItemRowWidgetTest
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    struct TestItem
    {
        int menuId = 40;
        int inventoryId = 140;
        const char* pNameKey = "JONES_STR_INV_LIGHTER";
        int count = 0;
        bool bBlocked = false;
    };

    extern TestItem g_items[JONESITEMROW_MAX_ITEMS];
    extern int g_numItems;
    extern int g_startSelected;
    extern JonesItemRowHeader g_header;
    extern JonesItemRowDeviceInput g_input;
    extern int g_numUseCalls;
    extern int g_numFinishClose;

    void ResetItems(int count);

    class FixedFontPainter final : public ui::Painter
    {
    public:
        ui::Size measureText(ui::FontId font, std::string_view text) const override
        {
            return ui::Size{ static_cast<float>(text.size()) * 10.0f,
                font == 1u ? 28.0f : 21.0f };
        }
        void fillRect(const ui::Rect&, const ui::Color&) override {}
        void drawImage(ui::ImageId, const ui::Rect&) override {}
        void drawText(ui::FontId, std::string_view, const ui::Rect&, ui::TextAlign,
            const ui::Color&) override {}
        void pushClip(const ui::Rect&) override {}
        void popClip() override {}
    };

    struct IconPathLoad
    {
        std::vector<std::string> paths;
    };

    ui::ImageId LoadPathIcon(void* pUser, const char* pPath);

    struct RowTest
    {
        SettingsTestContext testContext;
        render::NullDevice device;
        std::unique_ptr<uirender::RenderPainter> painter;
        bool bPreviousModernKeyboard = false;
        bool bPreviousModernGamepad = false;

        RowTest()
        {
            bPreviousModernKeyboard = sithControl_IsModernKeyboardStyle();
            bPreviousModernGamepad = sithControl_IsModernGamepadStyle();
            sithControl_SetModernKeyboardStyle(true);
            sithControl_SetModernGamepadStyle(true);
            testContext.context.pRenderDevice = &device;
            painter = std::make_unique<uirender::RenderPainter>(device);

            stdBabylonEvents_Reset();
            ResetIconStub();
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            JonesUiTest_SetString(nullptr, nullptr);
            JonesItemRowBackdrop_SetTestPixelsForTest(nullptr, 0u, 0u);
            ResetItems(0);
            JonesItemRowMenu_Reset();
            JonesItemRowWidget_Reset();
            JonesItemRowWidget_ResetStatsForTest();
            JonesItemRowBackdrop_ResetCountsForTest();
            g_numUseCalls = 0;
            g_numFinishClose = 0;
            static_cast<void>(testContext.clock.advance(std::chrono::milliseconds(1000)));
        }

        ~RowTest()
        {
            JonesItemRowMenu_Reset();
            JonesItemRowWidget_Reset();
            JonesItemRowBackdrop_SetTestPixelsForTest(nullptr, 0u, 0u);
            JonesItemRowBackdrop_ResetCountsForTest();
            ResetIconStub();
            JonesUiTest_SetString(nullptr, nullptr);
            JonesUiText_SetLanguage(JonesUiLanguage::English);
            sithControl_SetModernKeyboardStyle(bPreviousModernKeyboard);
            sithControl_SetModernGamepadStyle(bPreviousModernGamepad);
            stdBabylonEvents_Reset();
            painter.reset();
        }

        void SetIconIds(void)
        {
            g_iconStub.ids.clear();
            for ( int i = 0; i < g_numItems; ++i )
            {
                g_iconStub.ids.insert(100 + g_items[i].menuId);
            }
            g_iconStub.generation = 1u;
        }

        JonesHudWidgetFrame Frame(float pixelScale = 1.0f, float canvasWidth = 640.0f)
        {
            JonesHudWidgetFrame frame{
                *painter,
                testContext.context,
                0,
                canvasWidth,
                480.0f,
                pixelScale,
                nullptr,
                nullptr,
            };
            return frame;
        }

        void PrepareUntilStable(JonesHudWidgetFrame& frame, int maxSteps = 80)
        {
            std::size_t previous = JonesItemRowWidget_ImagesMadeForTest();
            for ( int step = 0; step < maxSteps; ++step )
            {
                JonesItemRowWidget_Prepare(frame);
                const std::size_t made = JonesItemRowWidget_ImagesMadeForTest();
                if ( made == previous )
                {
                    break;
                }
                previous = made;
            }
        }

        void StepMenu(std::uint32_t msecNow)
        {
            g_input.msecNow = msecNow;
            JonesItemRowMenu_UpdateFrame();
        }

        void CloseAndFinish(void)
        {
            const std::uint32_t start = g_input.msecNow;
            JonesItemRowMenu_RequestClose();
            StepMenu(start + 1u);
            StepMenu(start + 1u + JONESITEMROWMENU_CLOSE_FADE_MS);
            REQUIRE_FALSE(JonesItemRowMenu_IsActive());
        }

        void SetTestBackground(void)
        {
            static std::uint8_t pixels[4u * 4u * 4u];
            for ( std::uint32_t i = 0u; i < 16u; ++i )
            {
                pixels[i * 4u + 0u] = static_cast<std::uint8_t>(i * 10u);
                pixels[i * 4u + 1u] = 90u;
                pixels[i * 4u + 2u] = 180u;
                pixels[i * 4u + 3u] = 255u;
            }
            JonesItemRowBackdrop_SetTestPixelsForTest(pixels, 4u, 4u);
        }
    };
}
