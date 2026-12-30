// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Pointer handling for Ui::State: hit testing, clicks, hover focus, slider
// and choice buttons, button repeat and wheel scrolling.

#include "UiState.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <variant>

namespace babylon::ui
{

    detail::Hit Ui::State::hitTest(const detail::ScreenState& state, Point point) const
    {
        const detail::Layout layout = computeLayout(state);
        const float scroll = effectiveScroll(state, layout);
        if ( !layout.rowsClip.contains(point) )
        {
            return {};
        }
        for ( auto it = layout.rows.rbegin(); it != layout.rows.rend(); ++it )
        {
            const detail::LayoutRow& row = *it;
            if ( !rowVisible(layout, row, scroll) )
            {
                continue;
            }
            const Rect rect{ row.rect.x, row.rect.y - scroll, row.rect.width, row.rect.height };
            if ( const List* list = detail::get<List>(state.screen.widgets[row.widget]) )
            {
                for ( std::size_t i = 0; i < list->items.size(); ++i )
                {
                    Rect itemRect = listItemRect(state, row, i);
                    itemRect.y -= scroll;
                    if ( itemRect.contains(point) )
                    {
                        return detail::Hit{ row.widget, i };
                    }
                }
                const Rect heading = listHeadingRect(state, row);
                if ( heading.width > 0.0f && Rect{ heading.x, heading.y - scroll,
                    heading.width, heading.height }.contains(point) )
                {
                    return detail::Hit{ row.widget, kNoWidget };
                }
                continue;
            }
            const detail::RowControls controls = rowControls(state, row, rect);
            if ( controls.present )
            {
                if ( controls.left.contains(point) )
                {
                    return detail::Hit{ row.widget, kNoWidget, -1 };
                }
                if ( controls.right.contains(point) )
                {
                    return detail::Hit{ row.widget, kNoWidget, 1 };
                }
            }
            if ( rect.contains(point) )
            {
                return detail::Hit{ row.widget, kNoWidget, 0 };
            }
        }
        return {};
    }

    void Ui::State::handleMouseMoved(const platform::MouseMoved& moved)
    {
        const bool changed = moved.x != mouseX || moved.y != mouseY;
        mouseX = moved.x;
        mouseY = moved.y;

        detail::ScreenState* state = top();
        if ( state == nullptr )
        {
            cancelPointerRepeat();
            return;
        }
        if ( !changed )
        {
            return;
        }

        const Point point = canvasPoint(mouseX, mouseY);
        if ( pointerRepeat.active )
        {
            if ( state->id != pointerRepeat.screen || viewportHeight <= 0 )
            {
                cancelPointerRepeat();
            }
            else
            {
                const detail::Hit hit = hitTest(*state, point);
                if ( hit.widget != pointerRepeat.widget
                    || hit.control != pointerRepeat.direction )
                {
                    cancelPointerRepeat();
                }
            }
        }

        if ( !navigation.hoverFocuses || state->capturing || viewportHeight <= 0 )
        {
            return;
        }
        const detail::Hit hit = hitTest(*state, point);
        if ( hit.widget != kNoWidget && isFocusable(*state, hit.widget) )
        {
            // Hovering changes no scroll position, so do not bring the row
            // into view.
            setFocus(*state, hit.widget, false);
        }
    }

    void Ui::State::handleMouseButton(const platform::MouseButtonChanged& button)
    {
        const std::size_t index = static_cast<std::size_t>(button.button);
        if ( index >= mouseButtons.size() )
        {
            return;
        }
        const bool wasDown = mouseButtons[index];
        mouseButtons[index] = button.down;
        if ( button.button == platform::MouseButton::Left && !button.down )
        {
            cancelPointerRepeat();
        }

        detail::ScreenState* state = top();
        if ( state == nullptr )
        {
            return;
        }
        if ( button.down && state->capturing )
        {
            if ( !wasDown )
            {
                setBinding(*state, Binding{ BindingKind::MouseButton, platform::Key::Unknown,
                    button.button });
            }
            return;
        }
        if ( button.button != platform::MouseButton::Left || !button.down || wasDown )
        {
            return;
        }
        if ( viewportHeight <= 0 )
        {
            return;
        }

        const Point point = canvasPoint(mouseX, mouseY);
        if ( !state->screen.tabs.empty() )
        {
            const detail::Layout layout = computeLayout(*state);
            for ( const detail::LayoutTab& tab : layout.tabs )
            {
                if ( tab.rect.contains(point) )
                {
                    selectTab(*state, tab.index);
                    return;
                }
            }
        }
        const detail::Hit hit = hitTest(*state, point);
        if ( hit.widget == kNoWidget )
        {
            return;
        }
        if ( List* list = detail::get<List>(state->screen.widgets[hit.widget]) )
        {
            const std::size_t oldFocus = state->focus;
            setFocus(*state, hit.widget, false);
            if ( hit.item != kNoWidget && hit.item < list->items.size() )
            {
                const std::size_t old = list->selected;
                list->selected = hit.item;
                ensureListVisible(*state, hit.widget);
                if ( old != list->selected )
                {
                    events.emplace_back(SelectionChanged{ state->id, hit.widget,
                        list->selected, list->items[list->selected].id });
                    if ( skin.focusSound != 0 )
                    {
                        events.emplace_back(SoundCue{ skin.focusSound });
                    }
                }
            }
            else if ( oldFocus == hit.widget && navigation.clickAccepts )
            {
                acceptFocused(*state);
            }
            return;
        }
        if ( !isFocusable(*state, hit.widget) )
        {
            return;
        }

        const Widget& widget = state->screen.widgets[hit.widget];
        if ( detail::get<Slider>(widget) != nullptr
            || detail::get<Choice>(widget) != nullptr )
        {
            if ( state->focus != hit.widget )
            {
                setFocus(*state, hit.widget, false);
            }
            if ( hit.control != 0 )
            {
                bool bChanged = false;
                if ( detail::get<Slider>(widget) != nullptr )
                {
                    bChanged = adjustSlider(*state, hit.widget, hit.control);
                }
                else
                {
                    bChanged = adjustChoice(*state, hit.widget, hit.control);
                }
                if ( bChanged )
                {
                    startPointerRepeat(*state, hit.widget, hit.control);
                }
            }
            return;
        }
        if ( detail::get<TextEntry>(widget) != nullptr )
        {
            if ( state->focus != hit.widget )
            {
                setFocus(*state, hit.widget, false);
            }
            if ( hit.widget < state->local.size()
                && state->local[hit.widget].has_value() )
            {
                state->editCursor =
                    std::get<std::string>(*state->local[hit.widget]).size();
            }
            return;
        }

        if ( state->focus != hit.widget )
        {
            setFocus(*state, hit.widget, false);
        }
        else if ( navigation.clickAccepts )
        {
            acceptFocused(*state);
        }
    }

    void Ui::State::handleMouseWheel(const platform::MouseWheelMoved& wheel)
    {
        detail::ScreenState* state = top();
        if ( state == nullptr || viewportHeight <= 0 )
        {
            return;
        }
        const Point point = canvasPoint(mouseX, mouseY);
        const detail::Hit hit = hitTest(*state, point);
        if ( hit.widget != kNoWidget )
        {
            List* list = detail::get<List>(state->screen.widgets[hit.widget]);
            if ( list != nullptr && list->items.size() > detail::kListVisibleRows )
            {
                const std::size_t maxOffset = list->items.size() - detail::kListVisibleRows;
                std::size_t& offset = state->listOffsets[hit.widget];
                if ( wheel.dy > 0.0f )
                {
                    offset = offset > 0 ? offset - 1 : 0;
                }
                else if ( wheel.dy < 0.0f )
                {
                    offset = std::min(offset + 1, maxOffset);
                }
                return;
            }
        }

        const detail::Layout layout = computeLayout(*state);
        if ( layout.maxScroll <= 0.0f || !layout.panel.contains(point) )
        {
            return;
        }
        wheelAccumulator += static_cast<double>(wheel.dy);
        if ( wheelAccumulator > -1.0 && wheelAccumulator < 1.0 )
        {
            return;
        }
        const int notches = static_cast<int>(std::trunc(wheelAccumulator));
        wheelAccumulator -= static_cast<double>(notches);
        const double rowStep = static_cast<double>(skin.rowHeight + skin.rowSpacing);
        const double scroll = static_cast<double>(state->scroll)
            - static_cast<double>(notches) * 2.0 * rowStep;
        state->scroll = static_cast<float>(
            std::clamp(scroll, 0.0, static_cast<double>(layout.maxScroll)));

        if ( navigation.hoverFocuses && !state->capturing )
        {
            const detail::Hit under = hitTest(*state, point);
            if ( under.widget != kNoWidget && isFocusable(*state, under.widget) )
            {
                setFocus(*state, under.widget, false);
            }
        }
    }

    void Ui::State::handleWindowFocus(const platform::WindowFocusChanged& focus)
    {
        if ( !focus.focused )
        {
            cancelPointerRepeat();
        }
    }

    void Ui::State::startPointerRepeat(const detail::ScreenState& state, std::size_t widget,
        int direction)
    {
        pointerRepeat.active = true;
        pointerRepeat.screen = state.id;
        pointerRepeat.widget = widget;
        pointerRepeat.kind = state.screen.widgets[widget].index();
        pointerRepeat.direction = direction;
        pointerRepeat.held = 0.0;
        pointerRepeat.repeating = false;
    }

    void Ui::State::cancelPointerRepeat()
    {
        pointerRepeat = detail::PointerRepeat{};
    }

    bool Ui::State::pointerRepeatStillValid(const detail::ScreenState& state) const
    {
        if ( !pointerRepeat.active || pointerRepeat.widget >= state.screen.widgets.size() )
        {
            return false;
        }
        if ( isWidgetDisabled(state, pointerRepeat.widget) )
        {
            return false;
        }
        return state.screen.widgets[pointerRepeat.widget].index() == pointerRepeat.kind;
    }

    void Ui::State::advancePointerRepeat(double seconds)
    {
        if ( !pointerRepeat.active )
        {
            return;
        }
        const std::size_t leftButton =
            static_cast<std::size_t>(platform::MouseButton::Left);
        if ( leftButton >= mouseButtons.size() || !mouseButtons[leftButton] )
        {
            cancelPointerRepeat();
            return;
        }
        detail::ScreenState* state = top();
        if ( state == nullptr || state->id != pointerRepeat.screen
            || state->capturing || !pointerRepeatStillValid(*state) )
        {
            cancelPointerRepeat();
            return;
        }
        if ( viewportHeight > 0 )
        {
            const detail::Hit hit = hitTest(*state, canvasPoint(mouseX, mouseY));
            if ( hit.widget != pointerRepeat.widget
                || hit.control != pointerRepeat.direction )
            {
                cancelPointerRepeat();
                return;
            }
        }
        pointerRepeat.held += seconds;
        if ( !pointerRepeat.repeating )
        {
            if ( pointerRepeat.held >= detail::kAxisInitialDelay )
            {
                pointerRepeat.repeating = true;
                pointerRepeat.held = 0.0;
                if ( detail::get<Slider>(state->screen.widgets[pointerRepeat.widget]) != nullptr )
                {
                    adjustSlider(*state, pointerRepeat.widget, pointerRepeat.direction);
                }
                else
                {
                    adjustChoice(*state, pointerRepeat.widget, pointerRepeat.direction);
                }
            }
        }
        else if ( pointerRepeat.held >= detail::kAxisRepeatRate )
        {
            pointerRepeat.held -= detail::kAxisRepeatRate;
            if ( detail::get<Slider>(state->screen.widgets[pointerRepeat.widget]) != nullptr )
            {
                adjustSlider(*state, pointerRepeat.widget, pointerRepeat.direction);
            }
            else
            {
                adjustChoice(*state, pointerRepeat.widget, pointerRepeat.direction);
            }
        }
    }

}
