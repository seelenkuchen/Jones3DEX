// Added: the Controls tab row layout tests. They use the Options skin and a Null painter at the
// three window sizes the owner plays at, so every row stays above the prompt bar and scrolling
// makes all of them reachable.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Platform/Babylon/JonesUiSkin.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <sith/Engine/sithModernCamera.h>

#include <set>
#include <string>
#include <vector>

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    const char* const kRowLabels[] =
    {
        "Scheme", "New", "Delete", "Controller", "Keyboard & Mouse", "Mouse camera",
        "Keyboard & mouse style", "Invert mouse Y axis", "Invert mouse X axis",
        "Gamepad style", "Invert Y axis", "Invert X axis", "Rumble", "Reset to defaults",
        "Apply",
    };

    bool IsRowLabel(const std::string& text)
    {
        for ( const char* pLabel : kRowLabels )
        {
            if ( text == pLabel )
            {
                return true;
            }
        }
        return false;
    }

    void TapKey(babylon::ui::Ui& ui, babylon::platform::Key key)
    {
        using namespace babylon::platform;
        ui.handleEvent(Event{ KeyChanged{ 1, key, true, false } });
        ui.handleEvent(Event{ KeyChanged{ 1, key, false, false } });
    }

    struct LanguageGuard
    {
        LanguageGuard()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }

        ~LanguageGuard()
        {
            JonesUiText_SetLanguage(JonesUiLanguage::English);
        }
    };
}

TEST_CASE("the Controls tab rows stay above the prompts and every row scrolls into view")
{
    LanguageGuard language;
    SettingsTestContext testContext;
    ConfigTest config;

    sithModernCamera_ResetGlobals();
    JonesControlsConfig controls{};

    JonesUiOptionsData data;
    data.bEnhancedProfile = true;
    data.pControlsConfig  = &controls;

    struct Viewport
    {
        int width;
        int height;
        const char* pName;
    };
    const Viewport aViewports[] =
    {
        { 640, 480, "640x480" },
        { 1280, 720, "16:9" },
        { 2560, 1440, "2560x1440" },
    };

    for ( const Viewport& viewport : aViewports )
    {
        INFO("viewport " << viewport.pName);
        ui::NullPainter painter(ui::NullPainterDesc{ 8.0f, 16.0f, true });
        ui::Ui ui(painter, testContext.cvars);
        const ui::Skin skin = JonesUiSkin_CreateOptions(1, 2, 2, &painter);
        REQUIRE(ui.setSkin(skin));
        REQUIRE(ui.setViewport(viewport.width, viewport.height));

        JonesUiControlsLayout layout;
        const ui::Screen screen = JonesUiOptions_BuildTabScreenForTest(1, data, &layout);
        const ui::ScreenId screenId = ui.push(screen);
        REQUIRE(screenId != ui::kInvalidScreen);
        ui.setPrompts({ ui::Prompt{ 0, "Back" }, ui::Prompt{ 0, "Change" },
            ui::Prompt{ 0, "Select" } });

        const float promptTop = 480.0f - skin.canvasMargin - skin.promptHeight;
        const float canvasWidth = ui.canvasSize().width;
        std::set<std::string> seen;

        const auto drawAndCheck = [&]()
        {
            painter.clearRecorded();
            ui.draw();
            for ( const ui::RecordedCall& call : painter.recorded() )
            {
                const ui::RecordedDrawText* pText = std::get_if<ui::RecordedDrawText>(&call);
                if ( !pText || !IsRowLabel(pText->text) || pText->color == skin.textShadow )
                {
                    continue;
                }

                seen.insert(pText->text);
                CHECK(pText->rect.x >= 0.0f);
                CHECK(pText->rect.y >= 0.0f);
                CHECK(pText->rect.x + pText->rect.width <= canvasWidth + 0.01f);
                CHECK(pText->rect.y + pText->rect.height <= promptTop + 0.01f);
            }
        };

        const std::size_t firstFocus = ui.focusedWidget();
        REQUIRE(firstFocus != ui::kNoWidget);
        for ( std::size_t step = 0; step <= screen.widgets.size(); ++step )
        {
            drawAndCheck();
            TapKey(ui, platform::Key::Down);
            if ( step > 0 && ui.focusedWidget() == firstFocus )
            {
                break;
            }
        }

        CHECK(ui.focusedWidget() == firstFocus);
        CHECK(seen.size() == STD_ARRAYLEN(kRowLabels));

        ui.pop();
    }
}
