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

    std::vector<const RecordedDrawText*> findTexts(const NullPainter& painter,
        std::string_view value)
    {
        std::vector<const RecordedDrawText*> found;
        for ( const RecordedCall& call : painter.recorded() )
        {
            if ( const RecordedDrawText* text = std::get_if<RecordedDrawText>(&call) )
            {
                if ( text->text == value )
                {
                    found.push_back(text);
                }
            }
        }
        return found;
    }

    void click(Ui& ui, const Rect& rect)
    {
        ui.handleEvent(platform::Event(canvasMouse(
            rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f)));
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
    }

    void draw(Ui& ui, NullPainter& painter)
    {
        painter.clearRecorded();
        ui.draw();
    }

    std::size_t countSounds(const std::vector<UiEvent>& events, std::uint32_t cue)
    {
        std::size_t count = 0;
        for ( const UiEvent& event : events )
        {
            if ( const SoundCue* sound = std::get_if<SoundCue>(&event) )
            {
                count += sound->cue == cue ? 1 : 0;
            }
        }
        return count;
    }
}

TEST_CASE("slider minus and plus click changes the value and focuses the row")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "Slider";
    screen.widgets = {
        Slider{ "Volume", "", 0.0, 10.0, 1.0, true, 5.0 },
        Button{ "Done", 1, true },
    };
    screen.initialFocus = 1;
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);
    CHECK(ui.focusedWidget() == 1u);

    draw(ui, painter);
    const RecordedDrawText* minus = findText(painter, "\xE2\x88\x92");
    const RecordedDrawText* plus = findText(painter, "+");
    const RecordedDrawText* value = findText(painter, "5.00");
    REQUIRE(minus != nullptr);
    REQUIRE(plus != nullptr);
    REQUIRE(value != nullptr);
    CHECK(minus->rect.x < value->rect.x);
    CHECK(plus->rect.x > value->rect.x);
    CHECK(minus->rect.height >= ui.skin().rowHeight);
    CHECK(minus->rect.width >= ui.skin().rowHeight);
    CHECK(plus->rect.height >= ui.skin().rowHeight);
    CHECK(plus->rect.width >= ui.skin().rowHeight);
    CHECK(minus->rect.x + minus->rect.width <= value->rect.x);
    CHECK(value->rect.x + value->rect.width <= plus->rect.x);

    click(ui, plus->rect);
    std::vector<UiEvent> events = drain(ui);
    const ValueChanged* changed = findEvent<ValueChanged>(events);
    REQUIRE(changed != nullptr);
    CHECK(changed->widget == 0);
    CHECK(std::get<double>(changed->value) == doctest::Approx(6.0));
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(6.0));
    CHECK(ui.focusedWidget() == 0u);

    click(ui, minus->rect);
    events = drain(ui);
    changed = findEvent<ValueChanged>(events);
    REQUIRE(changed != nullptr);
    CHECK(std::get<double>(changed->value) == doctest::Approx(5.0));

    // At the upper end the plus is drawn disabled and clicking it changes nothing.
    for ( int i = 0; i < 5; ++i )
    {
        click(ui, plus->rect);
    }
    drain(ui);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(10.0));
    draw(ui, painter);
    minus = findText(painter, "\xE2\x88\x92");
    plus = findText(painter, "+");
    REQUIRE(minus != nullptr);
    REQUIRE(plus != nullptr);
    CHECK(plus->color == ui.skin().textDisabled);
    CHECK(minus->color == ui.skin().textFocused);

    click(ui, plus->rect);
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(10.0));

    for ( int i = 0; i < 12; ++i )
    {
        click(ui, minus->rect);
    }
    drain(ui);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(0.0));
    draw(ui, painter);
    minus = findText(painter, "\xE2\x88\x92");
    plus = findText(painter, "+");
    REQUIRE(minus != nullptr);
    REQUIRE(plus != nullptr);
    CHECK(minus->color == ui.skin().textDisabled);
    CHECK(plus->color == ui.skin().textFocused);
    click(ui, minus->rect);
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(0.0));
}

TEST_CASE("slider signs change bound int and double cvars and a disabled row ignores clicks")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    addCvar(registry, "test.int", std::int64_t{ 5 }, cvars::Flag::None, 0.0, 10.0);
    addCvar(registry, "test.float", 1.0, cvars::Flag::None, 0.0, 2.0);
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "Bounds";
    screen.widgets = {
        Slider{ "Int", "test.int", 0.0, 10.0, 1.0, true },
        Slider{ "Float", "test.float", 0.0, 2.0, 0.5, true },
        Slider{ "Disabled", "", 0.0, 10.0, 1.0, false, 5.0 },
        Button{ "Done", 1, true },
    };
    screen.initialFocus = 3;
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);

    draw(ui, painter);
    std::vector<const RecordedDrawText*> pluses = findTexts(painter, "+");
    std::vector<const RecordedDrawText*> minuses = findTexts(painter, "\xE2\x88\x92");
    REQUIRE(pluses.size() == 3u);
    REQUIRE(minuses.size() == 3u);

    click(ui, pluses[0]->rect);
    std::vector<UiEvent> events = drain(ui);
    const ValueChanged* changed = findEvent<ValueChanged>(events);
    REQUIRE(changed != nullptr);
    CHECK(changed->widget == 0);
    CHECK(std::get<double>(changed->value) == doctest::Approx(6.0));
    CHECK(registry.getInt("test.int").value() == 6);
    CHECK(ui.focusedWidget() == 0u);

    click(ui, pluses[1]->rect);
    events = drain(ui);
    changed = findEvent<ValueChanged>(events);
    REQUIRE(changed != nullptr);
    CHECK(changed->widget == 1);
    CHECK(std::get<double>(changed->value) == doctest::Approx(1.5));
    CHECK(registry.getFloat("test.float").value() == doctest::Approx(1.5));
    click(ui, minuses[1]->rect);
    events = drain(ui);
    changed = findEvent<ValueChanged>(events);
    REQUIRE(changed != nullptr);
    CHECK(std::get<double>(changed->value) == doctest::Approx(1.0));
    CHECK(registry.getFloat("test.float").value() == doctest::Approx(1.0));

    // The disabled row draws both signs disabled and ignores a sign click.
    draw(ui, painter);
    minuses = findTexts(painter, "\xE2\x88\x92");
    pluses = findTexts(painter, "+");
    REQUIRE(minuses.size() == 3u);
    CHECK(minuses[2]->color == ui.skin().textDisabled);
    CHECK(pluses[2]->color == ui.skin().textDisabled);
    ui.handleEvent(platform::Event(canvasMouse(
        pluses[2]->rect.x + 2.0f, pluses[2]->rect.y + 2.0f)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);
    CHECK(ui.focusedWidget() == 1u);
    CHECK(std::get<double>(ui.widgetValue(id, 2).value()) == doctest::Approx(5.0));
}

TEST_CASE("choice arrows click, stop at the ends and disabled rows ignore them")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "Choice";
    screen.widgets = {
        Choice{ "Quality", "", { "Low", "Mid", "High" }, true, 0 },
        Choice{ "Off", "", { "One", "Two" }, false, 0 },
        Button{ "Done", 1, true },
    };
    screen.initialFocus = 2;
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);

    draw(ui, painter);
    std::vector<const RecordedDrawText*> lefts = findTexts(painter, "\xE2\x97\x80");
    std::vector<const RecordedDrawText*> rights = findTexts(painter, "\xE2\x96\xB6");
    REQUIRE(lefts.size() == 2u);
    REQUIRE(rights.size() == 2u);

    click(ui, rights[0]->rect);
    std::vector<UiEvent> events = drain(ui);
    const ValueChanged* changed = findEvent<ValueChanged>(events);
    REQUIRE(changed != nullptr);
    CHECK(changed->widget == 0);
    CHECK(std::get<std::int64_t>(changed->value) == 1);
    CHECK(ui.focusedWidget() == 0u);
    click(ui, rights[0]->rect);
    drain(ui);
    CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);

    // Right at the last option does nothing; left goes back.
    click(ui, rights[0]->rect);
    CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);
    click(ui, lefts[0]->rect);
    events = drain(ui);
    changed = findEvent<ValueChanged>(events);
    REQUIRE(changed != nullptr);
    CHECK(std::get<std::int64_t>(changed->value) == 1);

    // The disabled choice's arrows do nothing and keep the focus elsewhere.
    click(ui, rights[1]->rect);
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);
    CHECK(std::get<std::int64_t>(ui.widgetValue(id, 1).value()) == 0);
    CHECK(ui.focusedWidget() == 0u);

    draw(ui, painter);
    lefts = findTexts(painter, "\xE2\x97\x80");
    rights = findTexts(painter, "\xE2\x96\xB6");
    REQUIRE(lefts.size() == 2u);
    CHECK(lefts[1]->color == ui.skin().textDisabled);
    CHECK(rights[1]->color == ui.skin().textDisabled);
}

TEST_CASE("a click between the signs only focuses a slider or choice row")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "FocusOnly";
    screen.widgets = {
        Slider{ "Volume", "", 0.0, 10.0, 1.0, true, 5.0 },
        Choice{ "Quality", "", { "Low", "High" }, true, 0 },
        Button{ "Done", 1, true },
    };
    screen.initialFocus = 2;
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);

    draw(ui, painter);
    const RecordedDrawText* volume = findText(painter, "Volume");
    const RecordedDrawText* sliderValue = findText(painter, "5.00");
    const RecordedDrawText* quality = findText(painter, "Quality");
    const RecordedDrawText* choiceValue = findText(painter, "Low");
    REQUIRE(volume != nullptr);
    REQUIRE(sliderValue != nullptr);
    REQUIRE(quality != nullptr);
    REQUIRE(choiceValue != nullptr);

    click(ui, volume->rect);
    CHECK(ui.focusedWidget() == 0u);
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);

    click(ui, sliderValue->rect);
    CHECK(ui.focusedWidget() == 0u);
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(5.0));

    click(ui, quality->rect);
    CHECK(ui.focusedWidget() == 1u);
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);

    click(ui, choiceValue->rect);
    CHECK(ui.focusedWidget() == 1u);
    CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);
    CHECK(std::get<std::int64_t>(ui.widgetValue(id, 1).value()) == 0);
}

TEST_CASE("holding a sign repeats like a gamepad axis and stops on release")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "Repeat";
    screen.widgets = { Slider{ "Volume", "", 0.0, 10.0, 1.0, true, 0.0 } };
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);

    draw(ui, painter);
    const RecordedDrawText* plus = findText(painter, "+");
    REQUIRE(plus != nullptr);

    ui.handleEvent(platform::Event(canvasMouse(
        plus->rect.x + plus->rect.width * 0.5f,
        plus->rect.y + plus->rect.height * 0.5f)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(1.0));
    drain(ui);

    ui.update(0.2);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(1.0));
    ui.update(0.2);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(2.0));
    ui.update(0.09);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(2.0));
    ui.update(0.02);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(3.0));

    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
    ui.update(5.0);
    CHECK(std::get<double>(ui.widgetValue(id, 0).value()) == doctest::Approx(3.0));
}

TEST_CASE("holding a choice arrow repeats and stops for every reason")
{
    auto makeUi = [](NullPainter& painter, Ui& ui,
        ScreenId& id, Rect& rightArrow)
    {
        REQUIRE(ui.setViewport(640, 480));
        Screen screen;
        screen.title = "Repeat";
        screen.widgets = {
            Choice{ "Quality", "", { "A", "B", "C", "D", "E" }, true, 0 },
        };
        id = ui.push(screen);
        REQUIRE(id != kInvalidScreen);
        draw(ui, painter);
        const RecordedDrawText* right = findText(painter, "\xE2\x96\xB6");
        REQUIRE(right != nullptr);
        rightArrow = right->rect;
        ui.handleEvent(platform::Event(canvasMouse(
            rightArrow.x + rightArrow.width * 0.5f,
            rightArrow.y + rightArrow.height * 0.5f)));
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 1);
        ui.update(0.4);
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);
        drain(ui);
    };

    SUBCASE("release")
    {
        NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry registry;
        Ui ui(painter, registry);
        ScreenId id = kInvalidScreen;
        Rect rightArrow;
        makeUi(painter, ui, id, rightArrow);
        ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
        ui.update(1.0);
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);
    }

    SUBCASE("pointer leaves the arrow")
    {
        NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry registry;
        Ui ui(painter, registry);
        ScreenId id = kInvalidScreen;
        Rect rightArrow;
        makeUi(painter, ui, id, rightArrow);
        ui.handleEvent(platform::Event(canvasMouse(rightArrow.x - 10.0f,
            rightArrow.y + rightArrow.height * 0.5f)));
        ui.update(1.0);
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);
    }

    SUBCASE("another screen is on top")
    {
        NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry registry;
        Ui ui(painter, registry);
        ScreenId id = kInvalidScreen;
        Rect rightArrow;
        makeUi(painter, ui, id, rightArrow);
        Screen cover;
        cover.widgets = { Button{ "Cover", 1, true } };
        REQUIRE(ui.push(cover) != kInvalidScreen);
        ui.update(1.0);
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);
    }

    SUBCASE("row becomes disabled")
    {
        NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry registry;
        Ui ui(painter, registry);
        ScreenId id = kInvalidScreen;
        Rect rightArrow;
        makeUi(painter, ui, id, rightArrow);
        REQUIRE(ui.setWidget(id, 0,
            Choice{ "Quality", "", { "A", "B", "C", "D", "E" }, false, 0 }));
        ui.update(1.0);
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);
    }

    SUBCASE("row replaced by another widget kind")
    {
        NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry registry;
        Ui ui(painter, registry);
        ScreenId id = kInvalidScreen;
        Rect rightArrow;
        makeUi(painter, ui, id, rightArrow);
        REQUIRE(ui.setWidget(id, 0, Button{ "Changed", 1, true }));
        ui.update(1.0);
        CHECK(findEvent<ValueChanged>(drain(ui)) == nullptr);
    }

    SUBCASE("window loses focus")
    {
        NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
        cvars::Registry registry;
        Ui ui(painter, registry);
        ScreenId id = kInvalidScreen;
        Rect rightArrow;
        makeUi(painter, ui, id, rightArrow);
        ui.handleEvent(platform::Event(platform::WindowFocusChanged{ kWindow, false }));
        ui.update(1.0);
        CHECK(std::get<std::int64_t>(ui.widgetValue(id, 0).value()) == 2);
    }
}

TEST_CASE("hover focus follows real mouse movement only when enabled")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));
    Skin skin;
    skin.focusSound = 21;
    REQUIRE(ui.setSkin(skin));

    Screen screen = twoButtons();
    REQUIRE(ui.push(screen) != kInvalidScreen);
    draw(ui, painter);
    const RecordedDrawText* second = findText(painter, "Second");
    REQUIRE(second != nullptr);
    const Point secondCenter{ second->rect.x + second->rect.width * 0.5f,
        second->rect.y + second->rect.height * 0.5f };

    // Default map: hovering does not move focus.
    ui.handleEvent(platform::Event(canvasMouse(secondCenter.x, secondCenter.y)));
    CHECK(ui.focusedWidget() == 0u);
    drain(ui);

    NavigationMap nav;
    nav.hoverFocuses = true;
    REQUIRE(ui.setNavigation(nav));
    // The pointer is already there; a still mouse does not take focus.
    ui.handleEvent(platform::Event(canvasMouse(secondCenter.x, secondCenter.y)));
    CHECK(ui.focusedWidget() == 0u);

    // Moving to a widget focuses it and reports the focus sound.
    ui.handleEvent(platform::Event(canvasMouse(secondCenter.x - 1.0f, secondCenter.y)));
    CHECK(ui.focusedWidget() == 1u);
    CHECK(countSounds(drain(ui), 21) == 1);

    // A repeated move at the same position focuses nothing new.
    ui.handleEvent(platform::Event(canvasMouse(secondCenter.x - 1.0f, secondCenter.y)));
    CHECK(ui.focusedWidget() == 1u);
    CHECK(countSounds(drain(ui), 21) == 0);

    // Keyboard moves focus, and a still mouse event does not move it back.
    tap(ui, platform::Key::Down);
    CHECK(ui.focusedWidget() == 2u);
    ui.handleEvent(platform::Event(canvasMouse(secondCenter.x - 1.0f, secondCenter.y)));
    CHECK(ui.focusedWidget() == 2u);
    drain(ui);

    // Moving over no row keeps the focus.
    ui.handleEvent(platform::Event(canvasMouse(5.0f, 5.0f)));
    CHECK(ui.focusedWidget() == 2u);

    // Moving back really changes the position and focuses the row again.
    ui.handleEvent(platform::Event(canvasMouse(secondCenter.x, secondCenter.y)));
    CHECK(ui.focusedWidget() == 1u);
    CHECK(countSounds(drain(ui), 21) == 1);
}

TEST_CASE("hover focus makes one click accept and leaves list selection and text alone")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));
    NavigationMap nav;
    nav.hoverFocuses = true;
    REQUIRE(ui.setNavigation(nav));

    Screen screen;
    screen.title = "Hover";
    List list;
    for ( std::int64_t i = 0; i < 4; ++i )
    {
        list.items.push_back(ListItem{ "Item " + std::to_string(i), 0, i });
    }
    list.action = 5;
    screen.widgets = {
        Button{ "First", 1, true },
        list,
        TextEntry{ "Name", "", "abc" },
    };
    REQUIRE(ui.push(screen) != kInvalidScreen);
    CHECK(ui.focusedWidget() == 0u);
    draw(ui, painter);

    const RecordedDrawText* item = findText(painter, "Item 1");
    REQUIRE(item != nullptr);
    ui.handleEvent(platform::Event(canvasMouse(item->rect.x + 4.0f,
        item->rect.y + item->rect.height * 0.5f)));
    CHECK(ui.focusedWidget() == 1u);
    CHECK(findEvent<SelectionChanged>(drain(ui)) == nullptr);
    tap(ui, platform::Key::Enter);
    {
        const std::vector<UiEvent> accepted = drain(ui);
        const ActionPressed* action = findEvent<ActionPressed>(accepted);
        REQUIRE(action != nullptr);
        CHECK(action->action == 5);
        CHECK(action->item == 0);
    }

    draw(ui, painter);
    const RecordedDrawText* abc = findText(painter, "abc");
    REQUIRE(abc != nullptr);
    ui.handleEvent(platform::Event(canvasMouse(abc->rect.x + abc->rect.width * 0.5f,
        abc->rect.y + abc->rect.height * 0.5f)));
    CHECK(ui.focusedWidget() == 2u);
    CHECK(std::get<std::string>(ui.widgetValue(ui.topScreen(), 2).value()) == "abc");

    // Hover a button, then one click accepts it.
    draw(ui, painter);
    const RecordedDrawText* first = findText(painter, "First");
    REQUIRE(first != nullptr);
    const Point firstCenter{ first->rect.x + first->rect.width * 0.5f,
        first->rect.y + first->rect.height * 0.5f };
    ui.handleEvent(platform::Event(canvasMouse(firstCenter.x, firstCenter.y)));
    CHECK(ui.focusedWidget() == 0u);
    drain(ui);
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
    const std::vector<UiEvent> events = drain(ui);
    const ActionPressed* action = findEvent<ActionPressed>(events);
    REQUIRE(action != nullptr);
    CHECK(action->action == 1);
}

TEST_CASE("hover focus does nothing during a binding capture")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));
    NavigationMap nav;
    nav.hoverFocuses = true;
    REQUIRE(ui.setNavigation(nav));

    Screen screen;
    screen.title = "Capture";
    screen.widgets = {
        BindingCapture{ "Bind", true },
        Button{ "Other", 1, true },
    };
    REQUIRE(ui.push(screen) != kInvalidScreen);
    draw(ui, painter);
    const RecordedDrawText* other = findText(painter, "Other");
    REQUIRE(other != nullptr);

    tap(ui, platform::Key::Enter);
    drain(ui);
    ui.handleEvent(platform::Event(canvasMouse(
        other->rect.x + other->rect.width * 0.5f,
        other->rect.y + other->rect.height * 0.5f)));
    CHECK(ui.focusedWidget() == 0u);
    CHECK(findEvent<BindingCaptured>(drain(ui)) == nullptr);
}

TEST_CASE("a click on a text entry never submits and puts the cursor at the end")
{
    NullPainter painter(NullPainterDesc{ 8.0f, 16.0f, true });
    cvars::Registry registry;
    Ui ui(painter, registry);
    REQUIRE(ui.setViewport(640, 480));

    Screen screen;
    screen.title = "Text";
    screen.widgets = {
        Button{ "Go", 1, true },
        TextEntry{ "Name", "", "bc" },
    };
    const ScreenId id = ui.push(screen);
    REQUIRE(id != kInvalidScreen);
    CHECK(ui.focusedWidget() == 0u);
    draw(ui, painter);
    const RecordedDrawText* name = findText(painter, "Name");
    REQUIRE(name != nullptr);
    const Point textPoint{ name->rect.x + 4.0f,
        name->rect.y + name->rect.height * 0.5f };

    ui.handleEvent(platform::Event(canvasMouse(textPoint.x, textPoint.y)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
    CHECK(ui.focusedWidget() == 1u);
    CHECK(findEvent<TextSubmitted>(drain(ui)) == nullptr);
    ui.handleEvent(platform::Event(platform::TextInput{ kWindow, "X" }));
    CHECK(std::get<std::string>(ui.widgetValue(id, 1).value()) == "bcX");

    // Move the cursor to the start, then click the focused row again: it
    // must put the cursor at the end without submitting.
    tap(ui, platform::Key::Home);
    ui.handleEvent(platform::Event(canvasMouse(textPoint.x, textPoint.y)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, true)));
    ui.handleEvent(platform::Event(mouseButtonEvent(platform::MouseButton::Left, false)));
    CHECK(findEvent<TextSubmitted>(drain(ui)) == nullptr);
    ui.handleEvent(platform::Event(platform::TextInput{ kWindow, "Y" }));
    CHECK(std::get<std::string>(ui.widgetValue(id, 1).value()) == "bcXY");
}
