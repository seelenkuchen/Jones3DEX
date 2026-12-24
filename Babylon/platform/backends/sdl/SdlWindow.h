// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the SDL platform backend: its window class and the resize to a
// pixel size, which SdlPlatform also uses when it creates a window. This
// header is not part of the module's public interface; that is
// babylon/platform/Window.h.

#pragma once

#include <babylon/platform/Event.h>
#include <babylon/platform/Window.h>

#include <SDL3/SDL_video.h>

#include <string>
#include <string_view>

namespace babylon::platform::sdl
{

    // SDL sizes a window in window coordinates (points) but Window works in
    // pixels. On a high-density display one point is several pixels, so a
    // requested pixel size is converted with the window's pixel density and
    // the result checked. Returns true when size() reports the size asked
    // for; a refusal logs one warning.
    bool setWindowPixelSize(SDL_Window* window, Size size);

    // One window SDL created. SDL_Window* is owned here and destroyed with
    // this object, which must happen before the SdlPlatform quits the video
    // subsystem.
    class SdlWindow final : public Window
    {
    public:
        SdlWindow(SDL_Window* window, WindowId id);

        ~SdlWindow() override;

        void setTitle(std::string_view title) override;

        std::string title() const override;

        Size size() const override;

        Size desktopSize() const override;

        bool setFullscreen(bool enabled) override;

        bool fullscreen() const override;

        WindowId id() const override;

        SDL_Window* sdlWindow() const;

        bool setRelativeMouse(bool enabled) override;

        bool relativeMouse() const override;

        bool setTextInput(bool enabled) override;

        bool textInput() const override;

    private:
        bool doResize(Size size) override;

        SDL_Window* m_window;
        WindowId m_id;
    };

}
