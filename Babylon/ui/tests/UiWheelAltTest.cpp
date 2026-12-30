// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/cvars/Registry.h>
#include <babylon/log/CaptureSink.h>
#include <babylon/log/Sink.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/ui/Binding.h>
#include <babylon/ui/NullPainter.h>
#include <babylon/ui/Screen.h>
#include <babylon/ui/Skin.h>
#include <babylon/ui/Types.h>
#include <babylon/ui/Ui.h>
#include <babylon/ui/UiEvent.h>
#include <babylon/ui/Widget.h>

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "UiTestSupport.h"

namespace
{
    using namespace babylon;
    using namespace babylon::ui;
    using namespace babylon::ui::test;

    platform::MouseWheelMoved wheelEvent(float dy)
    {
        return platform::MouseWheelMoved{ kWindow, 0.0f, dy };
    }

    const RecordedDrawText* findText(const NullPainter& painter, std::string_view value)
    {
        const RecordedDrawText* found = nullptr;
        for ( const RecordedCall& call : painter.recorded() )
        {
            if ( const RecordedDrawText* text = std::get_if<RecordedDrawText>(&call) )
            {
                if ( text->text == value )
                {
                    found = text;
                }
            }
        }
        return found;
    }

    std::vector<std::string> drawnRows(const NullPainter& painter, std::string_view prefix)
    {
        std::vector<std::string> rows;
        for ( const RecordedCall& call : painter.recorded() )
        {
            if ( const RecordedDrawText* text = std::get_if<RecordedDrawText>(&call) )
            {
                if ( text->text.rfind(prefix, 0) == 0 )
                {
                    rows.push_back(text->text);
                }
            }
        }
        return rows;
    }

    void configureLongSkin(Ui& ui)
    {
        Skin skin;
        skin.titleHeight = 0.0f;
        skin.rowHeight = 30.0f;
        skin.rowSpacing = 0.0f;
        skin.panelPadding = 0.0f;
        skin.minPanelWidth = 100.0f;
        skin.canvasMargin = 10.0f;
        skin.borderWidth = 0.0f;
        skin.panel = Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        skin.highlight = Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        skin.highlightUnfocused = Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        REQUIRE(ui.setSkin(skin));
        REQUIRE(ui.setViewport(640, 480));
    }

    Screen longScreen(int rows)
    {
        Screen screen;
        for ( int row = 0; row < rows; ++row )
        {
            screen.widgets.emplace_back(Button{ "Row " + std::to_string(row), 1, true });
        }
        return screen;
    }

    void draw(Ui& ui, NullPainter& painter)
    {
        painter.clearRecorded();
        ui.draw();
    }
}

TEST_CASE("the wheel scrolls the row area by two rows and clamps at both ends")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    configureLongSkin(ui);
    REQUIRE(ui.push(longScreen(20)) != kInvalidScreen);

    // The pointer sits over the panel.
    ui.handleEvent(platform::Event(canvasMouse(320.0f, 240.0f)));
    draw(ui, painter);
    std::vector<std::string> rows = drawnRows(painter, "Row ");
    REQUIRE(!rows.empty());
    CHECK(rows.front() == "Row 0");
    CHECK(rows.back() == "Row 14");

    ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    draw(ui, painter);
    rows = drawnRows(painter, "Row ");
    CHECK(rows.front() == "Row 2");
    CHECK(rows.back() == "Row 16");

    ui.handleEvent(platform::Event(wheelEvent(1.0f)));
    draw(ui, painter);
    rows = drawnRows(painter, "Row ");
    CHECK(rows.front() == "Row 0");

    // Down many notches clamps at the end and further notches change nothing.
    for ( int i = 0; i < 10; ++i )
    {
        ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    }
    draw(ui, painter);
    rows = drawnRows(painter, "Row ");
    REQUIRE(!rows.empty());
    const std::string firstAtEnd = rows.front();
    const std::string lastAtEnd = rows.back();
    CHECK(lastAtEnd == "Row 19");
    ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    draw(ui, painter);
    rows = drawnRows(painter, "Row ");
    CHECK(rows.front() == firstAtEnd);
    CHECK(rows.back() == lastAtEnd);

    // Up to the top clamps at the start.
    for ( int i = 0; i < 10; ++i )
    {
        ui.handleEvent(platform::Event(wheelEvent(1.0f)));
    }
    draw(ui, painter);
    rows = drawnRows(painter, "Row ");
    CHECK(rows.front() == "Row 0");
}

TEST_CASE("fractional wheel values accumulate")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    configureLongSkin(ui);
    REQUIRE(ui.push(longScreen(20)) != kInvalidScreen);
    ui.handleEvent(platform::Event(canvasMouse(320.0f, 240.0f)));

    ui.handleEvent(platform::Event(wheelEvent(-0.5f)));
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 0");

    ui.handleEvent(platform::Event(wheelEvent(-0.5f)));
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 2");

    ui.handleEvent(platform::Event(wheelEvent(0.25f)));
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 2");

    ui.handleEvent(platform::Event(wheelEvent(0.75f)));
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 0");
}

TEST_CASE("the wheel scrolls with the pointer anywhere over the panel")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    configureLongSkin(ui);
    Skin skin = ui.skin();
    skin.titleHeight = 20.0f;
    skin.panelPadding = 8.0f;
    REQUIRE(ui.setSkin(skin));
    REQUIRE(ui.push(longScreen(20)) != kInvalidScreen);

    // In the title / padding area, not over a row.
    ui.handleEvent(platform::Event(canvasMouse(320.0f, 15.0f)));
    ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 2");

    // Outside the panel does nothing.
    ui.handleEvent(platform::Event(canvasMouse(5.0f, 5.0f)));
    ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 2");
}

TEST_CASE("the wheel position stays until keyboard focus brings the row into view")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    configureLongSkin(ui);
    const ScreenId id = ui.push(longScreen(20));
    REQUIRE(id != kInvalidScreen);
    ui.handleEvent(platform::Event(canvasMouse(320.0f, 240.0f)));

    ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    CHECK(ui.focusedWidget() == 0u);
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 2");
    CHECK(drawnRows(painter, "Row ").back() == "Row 16");

    tap(ui, platform::Key::Down);
    CHECK(ui.focusedWidget() == 1u);
    draw(ui, painter);
    std::vector<std::string> rows = drawnRows(painter, "Row ");
    CHECK(rows.front() == "Row 1");
    CHECK(rows.back() == "Row 15");
}

TEST_CASE("with hover focus the wheel gives the focus to the row under the pointer")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    configureLongSkin(ui);
    NavigationMap nav;
    nav.hoverFocuses = true;
    REQUIRE(ui.setNavigation(nav));
    REQUIRE(ui.push(longScreen(20)) != kInvalidScreen);
    draw(ui, painter);
    const RecordedDrawText* rowEight = findText(painter, "Row 8");
    REQUIRE(rowEight != nullptr);
    const float pointerX = rowEight->rect.x + rowEight->rect.width * 0.5f;
    const float pointerY = rowEight->rect.y + rowEight->rect.height * 0.5f;

    ui.handleEvent(platform::Event(canvasMouse(pointerX, pointerY)));
    CHECK(ui.focusedWidget() == 8u);
    ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    CHECK(ui.focusedWidget() == 10u);
    draw(ui, painter);
    CHECK(drawnRows(painter, "Row ").front() == "Row 2");
}

TEST_CASE("a long list still takes the wheel before the row area")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    configureLongSkin(ui);
    Skin skin = ui.skin();
    skin.minPanelWidth = 160.0f;
    REQUIRE(ui.setSkin(skin));

    Screen screen;
    List list;
    for ( std::int64_t i = 0; i < 8; ++i )
    {
        list.items.push_back(ListItem{ "Item " + std::to_string(i), 0, i });
    }
    screen.widgets.push_back(list);
    for ( int i = 0; i < 12; ++i )
    {
        screen.widgets.emplace_back(Button{ "After " + std::to_string(i), 1, true });
    }
    REQUIRE(ui.push(screen) != kInvalidScreen);
    draw(ui, painter);
    const RecordedDrawText* itemZero = findText(painter, "Item 0");
    REQUIRE(itemZero != nullptr);
    const float listY = itemZero->rect.y + itemZero->rect.height * 0.5f;
    ui.handleEvent(platform::Event(canvasMouse(320.0f, listY)));
    ui.handleEvent(platform::Event(wheelEvent(-1.0f)));
    draw(ui, painter);
    CHECK(findText(painter, "Item 0") == nullptr);
    CHECK(findText(painter, "Item 1") != nullptr);
    CHECK(findText(painter, "Item 5") != nullptr);
    CHECK(findEvent<SelectionChanged>(drain(ui)) == nullptr);
}

TEST_CASE("alt direction keys navigate and repeat, and do nothing in a text entry")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    NavigationMap nav;
    nav.altUp = platform::Key::W;
    nav.altDown = platform::Key::S;
    nav.altLeft = platform::Key::A;
    nav.altRight = platform::Key::D;
    REQUIRE(ui.setNavigation(nav));

    Screen screen;
    screen.title = "Alt";
    screen.widgets = {
        Button{ "One", 1, true },
        Slider{ "Volume", "", 0.0, 10.0, 1.0, true, 5.0 },
        Button{ "Three", 3, true },
    };
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);
    CHECK(ui.focusedWidget() == 0u);

    // Alt-up and alt-down move focus with key repeat like up/down.
    ui.handleEvent(platform::Event(keyEvent(platform::Key::W, true, false)));
    CHECK(ui.focusedWidget() == 2u);
    ui.handleEvent(platform::Event(keyEvent(platform::Key::W, true, true)));
    CHECK(ui.focusedWidget() == 1u);
    ui.handleEvent(platform::Event(keyEvent(platform::Key::W, true, true)));
    CHECK(ui.focusedWidget() == 0u);
    ui.handleEvent(platform::Event(keyEvent(platform::Key::W, false)));

    // Alt-left/right adjust a slider and repeat while held.
    tap(ui, platform::Key::S);
    CHECK(ui.focusedWidget() == 1u);
    tap(ui, platform::Key::D);
    CHECK(std::get<double>(ui.widgetValue(id, 1).value()) == doctest::Approx(6.0));
    ui.handleEvent(platform::Event(keyEvent(platform::Key::D, true, false)));
    ui.handleEvent(platform::Event(keyEvent(platform::Key::D, true, true)));
    ui.handleEvent(platform::Event(keyEvent(platform::Key::D, false)));
    CHECK(std::get<double>(ui.widgetValue(id, 1).value()) == doctest::Approx(8.0));
    tap(ui, platform::Key::A);
    CHECK(std::get<double>(ui.widgetValue(id, 1).value()) == doctest::Approx(7.0));

    // In a text entry the alt keys do nothing, so the letters are typed.
    Screen text;
    text.title = "Text";
    text.widgets = {
        TextEntry{ "Name", "", "bc" },
        Button{ "Done", 1, true },
    };
    const ScreenId textId = ui.push(text);
    REQUIRE(textId != kInvalidScreen);
    CHECK(ui.focusedWidget() == 0u);
    tap(ui, platform::Key::W);
    CHECK(ui.focusedWidget() == 0u);
    tap(ui, platform::Key::A);
    ui.handleEvent(platform::Event(platform::TextInput{ kWindow, "X" }));
    CHECK(std::get<std::string>(ui.widgetValue(textId, 0).value()) == "bcX");
    tap(ui, platform::Key::Left);
    tap(ui, platform::Key::D);
    ui.handleEvent(platform::Event(platform::TextInput{ kWindow, "Y" }));
    CHECK(std::get<std::string>(ui.widgetValue(textId, 0).value()) == "bcYX");
    tap(ui, platform::Key::S);
    CHECK(ui.focusedWidget() == 0u);
}

TEST_CASE("binding capture still captures alt keys")
{
    NullPainter painter;
    cvars::Registry registry;
    Ui ui(painter, registry);
    NavigationMap nav;
    nav.altUp = platform::Key::W;
    nav.altLeft = platform::Key::A;
    REQUIRE(ui.setNavigation(nav));

    Screen screen;
    screen.title = "Bind";
    screen.widgets = { BindingCapture{ "Key", true } };
    REQUIRE(ui.push(screen) != kInvalidScreen);
    tap(ui, platform::Key::Enter);
    drain(ui);
    ui.handleEvent(platform::Event(keyEvent(platform::Key::W, true)));
    std::vector<UiEvent> events = drain(ui);
    const BindingCaptured* captured = findEvent<BindingCaptured>(events);
    REQUIRE(captured != nullptr);
    CHECK(captured->binding.kind == BindingKind::Key);
    CHECK(captured->binding.key == platform::Key::W);
}

TEST_CASE("unbound whole-numbers sliders show and store whole numbers")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "Whole";
    screen.widgets = {
        Slider{ "Count", "", 0.0, 10.0, 1.0, true, 3.0, true },
        Slider{ "Plain", "", 0.0, 1.0, 0.5, true, 0.5 },
        Slider{ "Fine", "", 0.0, 10.0, 0.4, true, 0.0, true },
    };
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);
    draw(ui, painter);
    CHECK(findText(painter, "3") != nullptr);
    CHECK(findText(painter, "3.00") == nullptr);
    CHECK(findText(painter, "0.50") != nullptr);

    tap(ui, platform::Key::Right);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(4.0));

    tap(ui, platform::Key::Down);
    tap(ui, platform::Key::Down);
    tap(ui, platform::Key::Right);
    CHECK(std::get<double>(ui.widgetValue(id, 2).value()) == doctest::Approx(1.0));

    draw(ui, painter);
    CHECK(findText(painter, "1") != nullptr);
    CHECK(findText(painter, "1.00") == nullptr);
}

TEST_CASE("slider buttons do not move between 9 and 10")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "Column";
    screen.widgets = { Slider{ "Count", "", 0.0, 10.0, 1.0, true, 9.0, true } };
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);
    draw(ui, painter);
    const RecordedDrawText* plusBefore = findText(painter, "+");
    const RecordedDrawText* minusBefore = findText(painter, "\xE2\x88\x92");
    const RecordedDrawText* valueBefore = findText(painter, "9");
    REQUIRE(plusBefore != nullptr);
    REQUIRE(minusBefore != nullptr);
    REQUIRE(valueBefore != nullptr);
    const Rect plusRect = plusBefore->rect;
    const Rect minusRect = minusBefore->rect;
    const Rect valueRect = valueBefore->rect;

    tap(ui, platform::Key::Right);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(10.0));
    draw(ui, painter);
    const RecordedDrawText* plusAfter = findText(painter, "+");
    const RecordedDrawText* minusAfter = findText(painter, "\xE2\x88\x92");
    const RecordedDrawText* valueAfter = findText(painter, "10");
    REQUIRE(plusAfter != nullptr);
    REQUIRE(minusAfter != nullptr);
    REQUIRE(valueAfter != nullptr);
    CHECK(plusAfter->rect == plusRect);
    CHECK(minusAfter->rect == minusRect);
    CHECK(valueAfter->rect == valueRect);
}

TEST_CASE("slider and choice buttons work on tiny and wide canvases")
{
    auto checkCanvas = [](int width, int height)
    {
        NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry registry;
        Ui ui(painter, registry);
        Skin skin;
        skin.titleHeight = 0.0f;
        skin.rowHeight = 10.0f;
        skin.rowSpacing = 0.0f;
        skin.panelPadding = 2.0f;
        skin.minPanelWidth = 0.0f;
        skin.canvasMargin = 8.0f;
        skin.borderWidth = 0.0f;
        skin.panel = Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        skin.highlight = Color{ 0.0f, 0.0f, 0.0f, 0.0f };
        REQUIRE(ui.setSkin(skin));
        REQUIRE(ui.setViewport(width, height));

        Screen screen;
        screen.widgets = {
            Slider{ "V", "", 0.0, 10.0, 1.0, true, 5.0, true },
            Choice{ "Q", "", { "A", "B" }, true, 0 },
        };
        const ScreenId id = ui.push(screen);
        REQUIRE(id != kInvalidScreen);
        draw(ui, painter);
        const RecordedDrawText* plus = findText(painter, "+");
        const RecordedDrawText* rightArrow = findText(painter, "\xE2\x96\xB6");
        REQUIRE(plus != nullptr);
        REQUIRE(rightArrow != nullptr);
        CHECK(plus->rect.width >= skin.rowHeight);
        CHECK(plus->rect.height >= skin.rowHeight);
        CHECK(rightArrow->rect.width >= skin.rowHeight);
        CHECK(rightArrow->rect.height >= skin.rowHeight);

        const float toPixel = static_cast<float>(height) / 480.0f;
        ui.handleEvent(platform::Event(mouseEvent(
            (plus->rect.x + plus->rect.width * 0.5f) * toPixel,
            (plus->rect.y + plus->rect.height * 0.5f) * toPixel)));
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
        CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(6.0));
        ui.handleEvent(platform::Event(mouseEvent(
            (rightArrow->rect.x + rightArrow->rect.width * 0.5f) * toPixel,
            (rightArrow->rect.y + rightArrow->rect.height * 0.5f) * toPixel)));
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 1).value()) == 1);
        drain(ui);
    };

    checkCanvas(200, 480);
    checkCanvas(1920, 720);
}
