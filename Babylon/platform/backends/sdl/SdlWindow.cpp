// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "SdlWindow.h"

#include <babylon/log/Log.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_video.h>

#include <cmath>
#include <string>
#include <string_view>

namespace babylon::platform::sdl
{

    bool setWindowPixelSize(SDL_Window* window, Size size)
    {
        int curWidth = 0;
        int curHeight = 0;
        if ( !SDL_GetWindowSizeInPixels(window, &curWidth, &curHeight) )
        {
            log::warning("platform: reading the window size failed: {}", SDL_GetError());
            return false;
        }

        if ( curWidth == size.width && curHeight == size.height )
        {
            return true;
        }

        const float density = SDL_GetWindowPixelDensity(window);
        if ( !(density > 0.0f) )
        {
            log::warning("platform: the window reported an invalid pixel density {}", density);
            return false;
        }

        // The density is pixels per point; the point size is rounded and then
        // checked against the pixels the window system actually applied.
        const int pointWidth  = static_cast<int>(std::lround(size.width / density));
        const int pointHeight = static_cast<int>(std::lround(size.height / density));
        if ( pointWidth < 1 || pointHeight < 1 )
        {
            log::warning("platform: {}x{} pixels are less than one window point at density {}",
                size.width, size.height, density);
            return false;
        }

        if ( !SDL_SetWindowSize(window, pointWidth, pointHeight) )
        {
            log::warning("platform: resizing the window to {}x{} pixels ({}x{} points) failed: {}",
                size.width, size.height, pointWidth, pointHeight, SDL_GetError());
            return false;
        }
        if ( !SDL_SyncWindow(window) )
        {
            log::warning("platform: waiting for the resize to {}x{} pixels failed: {}",
                size.width, size.height, SDL_GetError());
            return false;
        }

        if ( !SDL_GetWindowSizeInPixels(window, &curWidth, &curHeight)
            || curWidth != size.width || curHeight != size.height )
        {
            log::warning("platform: the window system made the window {}x{} pixels, not {}x{}; "
                "pixel density {}", curWidth, curHeight, size.width, size.height, density);
            return false;
        }
        return true;
    }

    SdlWindow::SdlWindow(SDL_Window* window, WindowId id) : m_window(window), m_id(id)
    {
    }

    SdlWindow::~SdlWindow()
    {
        SDL_DestroyWindow(m_window);
    }

    void SdlWindow::setTitle(std::string_view title)
    {
        // SDL wants a NUL-terminated string; the view is copied rather
        // than read past its end.
        const std::string text(title);
        if ( !SDL_SetWindowTitle(m_window, text.c_str()) )
        {
            log::warning("platform: setting the window title failed: {}", SDL_GetError());
        }
    }

    std::string SdlWindow::title() const
    {
        const char* const text = SDL_GetWindowTitle(m_window);
        if ( text == nullptr )
        {
            log::warning("platform: reading the window title failed: {}", SDL_GetError());
            return {};
        }
        return text;
    }

    Size SdlWindow::size() const
    {
        // SDL counts a destroyed window as no window at all, so the only
        // way this fails is a handle the video subsystem already let go;
        // there is then no size left to report.
        int width = 0;
        int height = 0;
        if ( !SDL_GetWindowSizeInPixels(m_window, &width, &height) )
        {
            log::warning("platform: reading the window size failed: {}", SDL_GetError());
        }
        return Size{width, height};
    }

    // Since no fullscreen mode is set on the window, this is the display's
    // current desktop mode, the size setFullscreen(true) covers. A driver
    // with no display reports {0, 0}, like the Null backend.
    Size SdlWindow::desktopSize() const
    {
        const SDL_DisplayID display = SDL_GetDisplayForWindow(m_window);
        const SDL_DisplayMode* pMode = display != 0
            ? SDL_GetDesktopDisplayMode(display) : nullptr;
        if ( pMode == nullptr || pMode->w <= 0 || pMode->h <= 0 )
        {
            return Size{0, 0};
        }
        return Size{pMode->w, pMode->h};
    }

    // With no fullscreen mode set, SDL_SetWindowFullscreen's bool overload
    // is desktop/borderless fullscreen at the display's current
    // resolution: exactly the fullscreen this interface promises. It may
    // fail on a driver with no display, which is one warning and the mode
    // unchanged.
    bool SdlWindow::setFullscreen(bool enabled)
    {
        if ( !SDL_SetWindowFullscreen(m_window, enabled) )
        {
            log::warning("platform: setting fullscreen {} on the window failed: {}",
                enabled, SDL_GetError());
            return false;
        }
        return true;
    }

    bool SdlWindow::fullscreen() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_FULLSCREEN) != 0;
    }

    WindowId SdlWindow::id() const
    {
        return m_id;
    }

    SDL_Window* SdlWindow::sdlWindow() const
    {
        return m_window;
    }

    // SDL hides the cursor and reports only relative motion in this
    // mode; a window system that cannot do it makes the call fail, which
    // is one warning and the mode unchanged.
    bool SdlWindow::setRelativeMouse(bool enabled)
    {
        if ( !SDL_SetWindowRelativeMouseMode(m_window, enabled) )
        {
            log::warning("platform: setting relative mouse mode {} on the window failed: {}",
                enabled, SDL_GetError());
            return false;
        }
        return true;
    }

    bool SdlWindow::relativeMouse() const
    {
        return SDL_GetWindowRelativeMouseMode(m_window);
    }

    // SDL delivers SDL_EVENT_TEXT_INPUT only while text input is
    // started, and an on-screen keyboard or IME may then take the key
    // presses; a refused start or stop is one warning and the mode
    // unchanged.
    bool SdlWindow::setTextInput(bool enabled)
    {
        const bool started = enabled ? SDL_StartTextInput(m_window)
                                     : SDL_StopTextInput(m_window);
        if ( !started )
        {
            log::warning("platform: setting text input {} on the window failed: {}",
                enabled, SDL_GetError());
            return false;
        }
        return true;
    }

    bool SdlWindow::textInput() const
    {
        return SDL_TextInputActive(m_window);
    }

    // The shared check passed a pixel size; setWindowPixelSize converts
    // it to SDL's window coordinates and waits until the window reports
    // exactly that many pixels, so size() is right when this returns.
    bool SdlWindow::doResize(Size size)
    {
        return setWindowPixelSize(m_window, size);
    }

}
