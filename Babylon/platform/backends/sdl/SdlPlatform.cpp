// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/platform/SdlPlatform.h>

#include "../../src/FileFilter.h"
#include "SdlEventTranslation.h"
#include "SdlSteamInput.h"

#include <babylon/log/Log.h>
#include <babylon/platform/Event.h>
#include <babylon/platform/Keys.h>
#include <babylon/platform/Platform.h>
#include <babylon/platform/Window.h>

#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_joystick.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_pen.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_touch.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace babylon::platform
{
namespace
{

    // SDL's video subsystem belongs to the whole process, so this backend
    // runs one platform at a time: the factory sets the flag, the destructor
    // clears it, and a second platform while one lives is refused.
    bool videoInUse = false;

    // SDL sizes a window in window coordinates (points) but Window works in
    // pixels. On a high-density display one point is several pixels, so a
    // requested pixel size is converted with the window's pixel density and
    // the result checked. Returns true when size() reports the size asked
    // for; a refusal logs one warning.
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

    // '/' is the separator of the interface and SDL hands back native paths;
    // the bytes are already UTF-8 on every platform SDL supports, so only the
    // separator differs.
    std::string fromNativePath(std::string_view nativePath)
    {
        std::string path(nativePath);
        std::replace(path.begin(), path.end(), '\\', '/');
        return path;
    }

    std::string toNativePath(std::string_view path)
    {
        std::string native(path);
#ifdef _WIN32
        std::replace(native.begin(), native.end(), '/', '\\');
#endif
        return native;
    }

    // SDL_ShowFileDialogWithProperties calls back from the same or another
    // thread, so chooseFolder() and chooseFile() wait on this state under a
    // mutex. They never return before the callback recorded an answer, so the
    // state outlives the callback.
    struct PathDialogState
    {
        std::mutex mutex;
        bool done = false;
        bool error = false;
        bool cancelled = false;
        std::string path;
        std::string errorText;
    };

    void SDLCALL pathDialogCallback(void* userdata, const char* const* filelist,
        int /*filter*/)
    {
        PathDialogState& state = *static_cast<PathDialogState*>(userdata);
        const std::lock_guard<std::mutex> lock(state.mutex);
        state.done = true;
        if ( filelist == nullptr )
        {
            // SDL_GetError() belongs to the calling thread, so the reason is
            // captured here rather than after the wait.
            state.error = true;
            state.errorText = SDL_GetError();
        }
        else if ( filelist[0] == nullptr )
        {
            state.cancelled = true;   // the user dismissed the picker
        }
        else
        {
            state.path = filelist[0];
        }
    }

    // Shows a native open dialog of the given type and waits for the answer.
    // kind names the picker in warnings ("folder" or "file"). The filter
    // names, patterns and SDL filter array live here until the callback has
    // recorded its answer, because SDL reads them until then.
    PathChoice showPathDialog(SDL_FileDialogType type, std::string_view kind,
        std::string_view title, std::string_view defaultLocation,
        std::span<const FileFilter> filters)
    {
        const std::string aTitle(title);
        const std::string nativeDefault = toNativePath(defaultLocation);

        std::vector<std::string> filterNames;
        std::vector<std::string> filterPatterns;
        std::vector<SDL_DialogFileFilter> sdlFilters;
        filterNames.reserve(filters.size());
        filterPatterns.reserve(filters.size());
        sdlFilters.reserve(filters.size());
        for ( const FileFilter& filter : filters )
        {
            if ( !detail::isValidFileFilterPattern(filter.pattern) )
            {
                log::warning("platform: could not show the {} picker '{}': "
                    "the filter '{}' has the invalid pattern '{}'", kind, aTitle,
                    filter.name, filter.pattern);
                return {};
            }
            filterNames.push_back(filter.name);
            filterPatterns.push_back(filter.pattern);
        }
        for ( std::size_t i = 0; i < filterNames.size(); ++i )
        {
            sdlFilters.push_back(
                SDL_DialogFileFilter{ filterNames[i].c_str(), filterPatterns[i].c_str() });
        }

        PathDialogState state;

        // The dialog is launched with properties because the folder helper has
        // no title and both pickers share the filter and location handling.
        // Like SDL's own wrappers, the properties may be destroyed as soon as
        // the call returns: the backend reads them before it starts the
        // asynchronous dialog.
        const SDL_PropertiesID props = SDL_CreateProperties();
        if ( props == 0 )
        {
            log::warning("platform: could not show the {} picker '{}': {}",
                kind, aTitle, SDL_GetError());
            return {};
        }
        SDL_SetStringProperty(props, SDL_PROP_FILE_DIALOG_TITLE_STRING, aTitle.c_str());
        if ( !nativeDefault.empty() )
        {
            SDL_SetStringProperty(props, SDL_PROP_FILE_DIALOG_LOCATION_STRING,
                nativeDefault.c_str());
        }
        SDL_SetBooleanProperty(props, SDL_PROP_FILE_DIALOG_MANY_BOOLEAN, false);
        if ( !sdlFilters.empty() )
        {
            SDL_SetPointerProperty(props, SDL_PROP_FILE_DIALOG_FILTERS_POINTER,
                sdlFilters.data());
            SDL_SetNumberProperty(props, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER,
                static_cast<Sint64>(sdlFilters.size()));
        }
        SDL_ShowFileDialogWithProperties(type, pathDialogCallback, &state, props);
        SDL_DestroyProperties(props);

        // SDL_PumpEvents() leaves the events it collects in SDL's queue, so
        // none are lost while the modal picker is up; the picker then does not
        // need a second queue of its own. SDL_WaitEventTimeout() would remove
        // an event, so the wait is a short sleep instead.
        for ( ; ; )
        {
            {
                const std::lock_guard<std::mutex> lock(state.mutex);
                if ( state.done )
                {
                    break;
                }
            }
            SDL_PumpEvents();
            SDL_Delay(10);
        }

        const std::lock_guard<std::mutex> lock(state.mutex);
        if ( state.error )
        {
            log::warning("platform: could not show the {} picker '{}': {}",
                kind, aTitle, state.errorText);
            return {};
        }
        if ( state.cancelled )
        {
            return PathChoice{ PathChoiceResult::Cancelled, {} };
        }
        return PathChoice{ PathChoiceResult::Chosen, fromNativePath(state.path) };
    }

    // One window SDL created. SDL_Window* is owned here and destroyed with
    // this object, which must happen before the SdlPlatform quits the video
    // subsystem.
    class SdlWindow final : public Window
    {
    public:
        SdlWindow(SDL_Window* window, WindowId id) : m_window(window), m_id(id)
        {
        }

        ~SdlWindow() override
        {
            SDL_DestroyWindow(m_window);
        }

        void setTitle(std::string_view title) override
        {
            // SDL wants a NUL-terminated string; the view is copied rather
            // than read past its end.
            const std::string text(title);
            if ( !SDL_SetWindowTitle(m_window, text.c_str()) )
            {
                log::warning("platform: setting the window title failed: {}", SDL_GetError());
            }
        }

        std::string title() const override
        {
            const char* const text = SDL_GetWindowTitle(m_window);
            if ( text == nullptr )
            {
                log::warning("platform: reading the window title failed: {}", SDL_GetError());
                return {};
            }
            return text;
        }

        Size size() const override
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
        Size desktopSize() const override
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
        bool setFullscreen(bool enabled) override
        {
            if ( !SDL_SetWindowFullscreen(m_window, enabled) )
            {
                log::warning("platform: setting fullscreen {} on the window failed: {}",
                    enabled, SDL_GetError());
                return false;
            }
            return true;
        }

        bool fullscreen() const override
        {
            return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_FULLSCREEN) != 0;
        }

        WindowId id() const override
        {
            return m_id;
        }

        SDL_Window* sdlWindow() const
        {
            return m_window;
        }

        // SDL hides the cursor and reports only relative motion in this
        // mode; a window system that cannot do it makes the call fail, which
        // is one warning and the mode unchanged.
        bool setRelativeMouse(bool enabled) override
        {
            if ( !SDL_SetWindowRelativeMouseMode(m_window, enabled) )
            {
                log::warning("platform: setting relative mouse mode {} on the window failed: {}",
                    enabled, SDL_GetError());
                return false;
            }
            return true;
        }

        bool relativeMouse() const override
        {
            return SDL_GetWindowRelativeMouseMode(m_window);
        }

        // SDL delivers SDL_EVENT_TEXT_INPUT only while text input is
        // started, and an on-screen keyboard or IME may then take the key
        // presses; a refused start or stop is one warning and the mode
        // unchanged.
        bool setTextInput(bool enabled) override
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

        bool textInput() const override
        {
            return SDL_TextInputActive(m_window);
        }

    private:
        // The shared check passed a pixel size; setWindowPixelSize converts
        // it to SDL's window coordinates and waits until the window reports
        // exactly that many pixels, so size() is right when this returns.
        bool doResize(Size size) override
        {
            return setWindowPixelSize(m_window, size);
        }

        SDL_Window* m_window;
        WindowId m_id;
    };

    class SdlPlatform final : public Platform
    {
    public:
        ~SdlPlatform() override
        {
            // Windows and gamepads come first: Platform.h says every window
            // is destroyed before its platform, SDL frees window resources
            // as part of quitting the video subsystem, and a gamepad handle
            // must be closed before the subsystem that made it goes away.
            closeAllGamepads();
            SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            videoInUse = false;
        }

        std::unique_ptr<Window> createWindow(const WindowDesc& desc) override
        {
            if ( !isValidWindowSize(desc.size) )
            {
                // Checked here rather than left to SDL, so the same sizes are
                // refused in every backend with the same one warning as
                // resize().
                log::warning("platform: rejected window size {}x{}: both dimensions "
                    "must be within 1 and {}", desc.size.width, desc.size.height,
                    kMaxWindowDimension);
                return nullptr;
            }
            // The high-density flag asks for a drawable at pixel resolution;
            // the size below is then corrected from SDL's points to pixels.
            const SDL_WindowFlags flags = SDL_WINDOW_HIGH_PIXEL_DENSITY
                | (desc.resizable ? SDL_WINDOW_RESIZABLE : 0);
            SDL_Window* const window =
                SDL_CreateWindow(desc.title.c_str(), desc.size.width, desc.size.height, flags);
            if ( window == nullptr )
            {
                log::warning("platform: creating a {}x{} window failed: {}",
                    desc.size.width, desc.size.height, SDL_GetError());
                return nullptr;
            }
            // SDL's window ids are nonzero for every window it knows, and
            // 0 would collide with the "no window" id of the interface.
            const WindowId id = static_cast<WindowId>(SDL_GetWindowID(window));
            if ( id == 0 )
            {
                log::warning("platform: asking the new window for its id failed: {}",
                    SDL_GetError());
                SDL_DestroyWindow(window);
                return nullptr;
            }
            // The window's size is a pixel size on the interface; SDL took
            // the same number as points, which differs on a high-density
            // display. Correct it and refuse the window if it cannot match.
            if ( !setWindowPixelSize(window, desc.size) )
            {
                SDL_DestroyWindow(window);
                return nullptr;
            }
            return std::make_unique<SdlWindow>(window, id);
        }

        std::optional<Event> pollEvent() override
        {
            for ( ; ; )
            {
                // Events made by a pad swap are handed out before the queue
                // continues, so the game hears a raw pad leave before the
                // virtual pad that replaces it arrives.
                if ( !m_pendingEvents.empty() )
                {
                    Event event = std::move(m_pendingEvents.front());
                    m_pendingEvents.pop_front();
                    return event;
                }

                if ( m_batchIndex >= m_sdlBatch.size() )
                {
                    // Read one SDL poll batch whole before translating any of
                    // it: whether the batch shows Steam Controller input
                    // decides which keyboard and mouse events in it are
                    // Steam's echo.
                    m_sdlBatch.clear();
                    m_batchIndex = 0;
                    SDL_Event polled;
                    while ( SDL_PollEvent(&polled) )
                    {
                        m_sdlBatch.push_back(polled);
                    }
                    if ( m_sdlBatch.empty() )
                    {
                        return std::nullopt;   // nothing of ours left in the queue
                    }
                    m_batchHasSteamActivity = trackSteamPadActivity();
                }

                const SDL_Event& sdlEvent = m_sdlBatch[m_batchIndex++];
                // SDL only sends button and axis events for a gamepad that
                // is open, so open and close them as they come and go, and
                // keep the handles until the platform dies.
                if ( sdlEvent.type == SDL_EVENT_GAMEPAD_ADDED )
                {
                    const OpenGamepadResult opened = openGamepad(sdlEvent.gdevice.which);
                    if ( !opened.deliver )
                    {
                        continue;   // another open pad stands in for this one
                    }
                    if ( opened.replaced != 0 )
                    {
                        m_pendingEvents.push_back(GamepadDisconnected{
                            static_cast<GamepadId>(opened.replaced) });
                        m_pendingEvents.push_back(GamepadConnected{
                            static_cast<GamepadId>(sdlEvent.gdevice.which),
                            sdl::translateGamepadType(
                                SDL_GetGamepadTypeForID(sdlEvent.gdevice.which)) });
                        Event event = std::move(m_pendingEvents.front());
                        m_pendingEvents.pop_front();
                        return event;
                    }
                }
                else if ( sdlEvent.type == SDL_EVENT_GAMEPAD_REMOVED )
                {
                    // A duplicate that was never opened, or the raw pad a
                    // virtual one replaced, has already left the game.
                    if ( m_ignoredGamepads.erase(
                            static_cast<GamepadId>(sdlEvent.gdevice.which)) != 0 )
                    {
                        continue;
                    }
                    closeGamepad(sdlEvent.gdevice.which);
                }
                else if ( (sdlEvent.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN
                        || sdlEvent.type == SDL_EVENT_GAMEPAD_BUTTON_UP
                        || sdlEvent.type == SDL_EVENT_GAMEPAD_AXIS_MOTION)
                    && m_ignoredGamepads.contains(
                        static_cast<GamepadId>(sdlEvent.gdevice.which)) )
                {
                    continue;   // input from a pad the game was not told about
                }
                // Steam can turn a connected Steam Controller into mouse
                // motion and key presses, and the controller's own HID
                // keyboard and mouse interfaces echo it too. That input would
                // arrive twice while the pad is delivered as a gamepad, so it
                // is logged and dropped; a real keyboard or mouse keeps
                // working.
                if ( const std::optional<InputDevice> device = inputDeviceOf(sdlEvent);
                    device.has_value() )
                {
                    const std::uint64_t key =
                        (static_cast<std::uint64_t>(device->mouse) << 32) | device->id;
                    auto name = m_inputDeviceNames.find(key);
                    if ( name == m_inputDeviceNames.end() )
                    {
                        std::string text = inputDeviceName(*device);
                        log::info("platform: {} {}: {}", device->mouse ? "mouse" : "keyboard",
                            device->id, text);
                        name = m_inputDeviceNames.emplace(key, std::move(text)).first;
                    }
                    if ( shouldDropSteamInput(sdlEvent, *device, name->second, key) )
                    {
                        continue;
                    }
                }
                if ( std::optional<Event> event = sdl::translateEvent(sdlEvent); event.has_value() )
                {
                    // SDL knows a pad's family before it is opened, so the
                    // connect event carries it and the game can pick prompts
                    // without opening a device of its own.
                    if ( GamepadConnected* pConnected =
                            std::get_if<GamepadConnected>(&*event) )
                    {
                        pConnected->type = sdl::translateGamepadType(
                            SDL_GetGamepadTypeForID(sdlEvent.gdevice.which));
                    }
                    return event;
                }
                // Everything translateEvent() does not deliver (display
                // changes, sensors, audio devices, unmapped buttons) is
                // dropped here and the search continues.
            }
        }

        bool showMessageBox(std::string_view title, std::string_view text) override
        {
            // SDL wants NUL-terminated strings; the views are copied rather
            // than read past their ends. No parent window, as the interface
            // says, so the box is not tied to one game window.
            const std::string aTitle(title);
            const std::string aText(text);
            if ( !SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, aTitle.c_str(),
                    aText.c_str(), nullptr) )
            {
                log::warning("platform: could not show the message box '{}': {}",
                    aTitle, SDL_GetError());
                return false;
            }
            return true;
        }

        std::optional<std::size_t> askChoice(std::string_view title,
            std::string_view text, std::span<const std::string_view> buttons) override
        {
            // The view's own strings are copied: SDL wants NUL-terminated
            // text and reads the button array until the box closes.
            const std::string aTitle(title);
            const std::string aText(text);
            if ( buttons.empty() || buttons.size() > kMaxChoiceButtons )
            {
                log::warning("platform: could not show the choice box '{}': {}; "
                    "there are {} buttons, but 1 to {} are allowed",
                    aTitle, aText, buttons.size(), kMaxChoiceButtons);
                return std::nullopt;
            }

            std::vector<std::string> labels;
            labels.reserve(buttons.size());
            for ( const std::string_view button : buttons )
            {
                labels.emplace_back(button);
            }
            std::vector<SDL_MessageBoxButtonData> data;
            data.reserve(labels.size());
            for ( std::size_t i = 0; i < labels.size(); ++i )
            {
                SDL_MessageBoxButtonFlags flags = 0;
                if ( i == 0 )
                {
                    flags |= SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
                }
                if ( i + 1 == labels.size() )
                {
                    // Escape and closing the box choose the last button, as
                    // the interface promises; that makes it the cancel choice.
                    flags |= SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
                }
                data.push_back(SDL_MessageBoxButtonData{
                    flags, static_cast<int>(i), labels[i].c_str() });
            }

            const SDL_MessageBoxData box{ SDL_MESSAGEBOX_INFORMATION, nullptr,
                aTitle.c_str(), aText.c_str(), static_cast<int>(data.size()),
                data.data(), nullptr };
            int buttonId = -1;
            if ( !SDL_ShowMessageBox(&box, &buttonId) )
            {
                log::warning("platform: could not show the choice box '{}': {}: {}",
                    aTitle, aText, SDL_GetError());
                return std::nullopt;
            }
            // A box that was closed without a button (a window manager may
            // report no id at all) is the cancel choice, the last button.
            if ( buttonId < 0 || static_cast<std::size_t>(buttonId) >= data.size() )
            {
                return data.size() - 1;
            }
            return static_cast<std::size_t>(buttonId);
        }

        PathChoice chooseFolder(std::string_view title,
            std::string_view defaultLocation) override
        {
            // Native dialogs need no window; createSdlPlatform() already
            // initialized SDL_INIT_VIDEO, which their backends and SDL's event
            // queue use, so this works before createWindow().
            return showPathDialog(SDL_FILEDIALOG_OPENFOLDER, "folder", title,
                defaultLocation, std::span<const FileFilter>{});
        }

        PathChoice chooseFile(std::string_view title,
            std::string_view defaultLocation,
            std::span<const FileFilter> filters) override
        {
            return showPathDialog(SDL_FILEDIALOG_OPENFILE, "file", title,
                defaultLocation, filters);
        }

        bool rumbleGamepad(GamepadId gamepad, float lowFrequency,
            float highFrequency, std::uint32_t durationMs) override
        {
            const auto found = m_gamepads.find(gamepad);
            if ( found == m_gamepads.end() )
            {
                return false;   // unknown gamepad or one that failed to open
            }

            // SDL takes the motor strengths as 16-bit values and caps the
            // duration itself; clamp here so every backend sees the same
            // inputs. SDL returns false when the pad has no rumble support.
            const Uint16 low = static_cast<Uint16>(std::lround(
                clampRumbleIntensity(lowFrequency) * 65535.0f));
            const Uint16 high = static_cast<Uint16>(std::lround(
                clampRumbleIntensity(highFrequency) * 65535.0f));
            return SDL_RumbleGamepad(found->second, low, high,
                std::min(durationMs, kMaxRumbleDurationMs));
        }

    private:
        // A keyboard or mouse event's device, as SDL reports it. SDL
        // documents a zero keyboard id and its touch and pen mouse ids as
        // virtual or synthesized rather than a named device.
        struct InputDevice
        {
            bool mouse = false;
            std::uint32_t id = 0;
            bool virtualOrTouch = false;
        };

        static InputDevice mouseInputDevice(SDL_MouseID which)
        {
            return InputDevice{ true, static_cast<std::uint32_t>(which),
                which == 0 || which == SDL_TOUCH_MOUSEID || which == SDL_PEN_MOUSEID };
        }

        static std::optional<InputDevice> inputDeviceOf(const SDL_Event& event)
        {
            switch ( event.type )
            {
                case SDL_EVENT_KEY_DOWN:
                case SDL_EVENT_KEY_UP:
                    return InputDevice{ false, static_cast<std::uint32_t>(event.key.which),
                        event.key.which == 0 };
                case SDL_EVENT_MOUSE_MOTION:
                    return mouseInputDevice(event.motion.which);
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    return mouseInputDevice(event.button.which);
                case SDL_EVENT_MOUSE_WHEEL:
                    return mouseInputDevice(event.wheel.which);
                case SDL_EVENT_TEXT_INPUT:
                    // SDL's text input names no device, so it is virtual: the
                    // name filter cannot judge it and only the timing does.
                    return InputDevice{ false, 0, true };
                default:
                    return std::nullopt;
            }
        }

        static std::string inputDeviceName(const InputDevice& device)
        {
            if ( device.virtualOrTouch )
            {
                return "virtual or touch";
            }
            const char* pName = device.mouse
                ? SDL_GetMouseNameForID(static_cast<SDL_MouseID>(device.id))
                : SDL_GetKeyboardNameForID(static_cast<SDL_KeyboardID>(device.id));
            return pName != nullptr ? pName : "";
        }

        // True while any gamepad the game can use is a Steam Controller.
        // SDL's Steam type names one; the vendor id catches a pad SDL only
        // knows by its HID interface.
        bool steamGamepadOpen() const
        {
            for ( const auto& entry : m_gamepads )
            {
                if ( SDL_GetGamepadType(entry.second) == SDL_GAMEPAD_TYPE_STEAM
                    || SDL_GetGamepadVendor(entry.second) == kSteamVendor )
                {
                    return true;
                }
            }
            return false;
        }

        static constexpr Uint16 kSteamVendor = 0x28de;

        // True when the joystick instance SDL names belongs to a Steam
        // Controller. SDL's Steam type names one; the vendor id catches a pad
        // SDL only knows by its HID interface.
        static bool isSteamPadInstance(SDL_JoystickID which)
        {
            return SDL_GetGamepadTypeForID(which) == SDL_GAMEPAD_TYPE_STEAM
                || SDL_GetGamepadVendorForID(which) == kSteamVendor;
        }

        // The joystick a gamepad event with pad activity comes from, or
        // nullopt for any other event.
        static std::optional<SDL_JoystickID> gamepadEventId(const SDL_Event& event)
        {
            switch ( event.type )
            {
                case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                case SDL_EVENT_GAMEPAD_BUTTON_UP:
                    return event.gbutton.which;
                case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                    return event.gaxis.which;
                case SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN:
                case SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION:
                case SDL_EVENT_GAMEPAD_TOUCHPAD_UP:
                    return event.gtouchpad.which;
                default:
                    return std::nullopt;
            }
        }

        static std::uint32_t axisKey(std::uint32_t which, std::uint8_t axis)
        {
            return (which << 8) | axis;
        }

        static std::uint32_t axisKey(const SDL_Event& event)
        {
            return axisKey(static_cast<std::uint32_t>(event.gaxis.which), event.gaxis.axis);
        }

        // Reads the poll batch for Steam Controller use, remembering the
        // timestamp and the last value of every axis. Returns true when the
        // batch shows activity, which makes every keyboard and mouse event in
        // it Steam's echo.
        bool trackSteamPadActivity()
        {
            bool hasActivity = false;
            for ( const SDL_Event& event : m_sdlBatch )
            {
                const std::optional<SDL_JoystickID> which = gamepadEventId(event);
                if ( !which.has_value() || !isSteamPadInstance(*which) )
                {
                    continue;
                }

                Sint16 previous = 0;
                if ( event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION )
                {
                    const auto found = m_lastSteamAxisValues.find(axisKey(event));
                    if ( found != m_lastSteamAxisValues.end() )
                    {
                        previous = found->second;
                    }
                }

                if ( sdl::isSteamPadActivity(event, previous) )
                {
                    const std::uint64_t timestamp = event.common.timestamp;
                    if ( !m_lastSteamActivityNs.has_value()
                        || timestamp > *m_lastSteamActivityNs )
                    {
                        m_lastSteamActivityNs = timestamp;
                    }
                    hasActivity = true;
                }

                if ( event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION )
                {
                    m_lastSteamAxisValues[axisKey(event)] = event.gaxis.value;
                }
            }
            return hasActivity;
        }

        // True when this keyboard or mouse event is Steam's echo of the
        // connected Steam Controller, either because its device name says so
        // (X11 with XInput2 names the echo) or because it arrived with or just
        // after pad input (the compositor merges the devices everywhere else).
        // Keeps the down/up sets consistent, so no key sticks.
        bool shouldDropSteamInput(const SDL_Event& event, const InputDevice& device,
            std::string_view name, std::uint64_t deviceKey)
        {
            // An up whose down was dropped is dropped too, whatever the time
            // and even if the pad has gone. An up whose down was delivered is
            // never dropped.
            if ( event.type == SDL_EVENT_KEY_UP )
            {
                if ( m_droppedScancodes.erase(event.key.scancode) != 0 )
                {
                    return true;
                }
                return false;
            }
            if ( event.type == SDL_EVENT_MOUSE_BUTTON_UP )
            {
                if ( m_droppedButtons.erase(event.button.button) != 0 )
                {
                    return true;
                }
                return false;
            }

            // A key repeat belongs to the down before it: it stays dropped
            // with a dropped down and stays delivered with a delivered one,
            // so a held real key's up is never swallowed.
            if ( event.type == SDL_EVENT_KEY_DOWN && event.key.repeat )
            {
                return m_droppedScancodes.contains(event.key.scancode);
            }

            if ( !steamGamepadOpen() )
            {
                return false;
            }

            const bool named = !device.virtualOrTouch
                && sdl::isSteamEmulatedInput(name, true);
            const bool timed = sdl::isSteamInputEcho(event, m_lastSteamActivityNs,
                m_batchHasSteamActivity, m_droppedScancodes, m_droppedButtons);
            if ( !named && !timed )
            {
                return false;
            }

            if ( timed && !m_loggedSteamEcho )
            {
                log::info("platform: ignoring keyboard and mouse input that arrives with "
                    "Steam Controller input (Steam's emulation)");
                m_loggedSteamEcho = true;
            }
            if ( named && m_filteredInputDevices.insert(deviceKey).second )
            {
                log::info("platform: ignoring {} input from {} while a Steam "
                    "Controller is connected",
                    device.mouse ? "mouse" : "keyboard", name);
            }

            if ( event.type == SDL_EVENT_KEY_DOWN )
            {
                m_droppedScancodes.insert(event.key.scancode);
            }
            else if ( event.type == SDL_EVENT_MOUSE_BUTTON_DOWN )
            {
                m_droppedButtons.insert(event.button.button);
            }
            return true;
        }

        // What one connected pad is, as far as SDL reports it. A Steam
        // virtual pad is marked by its Steam Input handle; SDL's own virtual
        // devices are marked by SDL_IsJoystickVirtual.
        struct GamepadIdentity
        {
            Uint16 vendor = 0;
            Uint16 product = 0;
            SDL_GamepadType type = SDL_GAMEPAD_TYPE_UNKNOWN;
            bool virtualJoystick = false;
            bool steamVirtual = false;
        };

        struct OpenGamepadResult
        {
            bool deliver = false;        // false when another pad stands in for this one
            SDL_JoystickID replaced = 0; // the raw pad a virtual pad replaced, or 0
        };

        static GamepadIdentity identifyGamepad(SDL_Gamepad* handle, SDL_JoystickID which)
        {
            return GamepadIdentity{
                SDL_GetGamepadVendor(handle),
                SDL_GetGamepadProduct(handle),
                SDL_GetGamepadType(handle),
                SDL_IsJoystickVirtual(which),
                SDL_GetGamepadSteamHandle(handle) != 0
            };
        }

        static bool isVirtual(const GamepadIdentity& identity)
        {
            return identity.virtualJoystick || identity.steamVirtual;
        }

        // True when the two pads stand for the same physical controller.
        // Exactly one must be virtual: two physical pads of the same model
        // are different controllers, and so are two virtual pads. Steam's
        // virtual pad is paired with the raw Steam Controller it replaces;
        // SDL gives no such pairing for other pads, so those are left alone.
        static bool samePhysicalController(const GamepadIdentity& a,
            const GamepadIdentity& b)
        {
            if ( isVirtual(a) == isVirtual(b) )
            {
                return false;
            }
            if ( a.steamVirtual || b.steamVirtual )
            {
                const GamepadIdentity& raw = a.steamVirtual ? b : a;
                return raw.type == SDL_GAMEPAD_TYPE_STEAM;
            }
            return a.vendor == b.vendor && a.product == b.product;
        }

        static void logGamepad(GamepadId gamepad, SDL_Gamepad* handle,
            const GamepadIdentity& identity)
        {
            const char* pName = SDL_GetGamepadName(handle);
            const char* pType = SDL_GetGamepadStringForType(identity.type);
            log::info("platform: gamepad {}: '{}', type {}, vendor 0x{:04x}, "
                "product 0x{:04x}, {}", gamepad, pName != nullptr ? pName : "",
                pType != nullptr ? pType : "unknown", identity.vendor, identity.product,
                isVirtual(identity) ? "virtual" : "physical");
        }

        // SDL ids count up from 1, so the cast to GamepadId never collides
        // with "no gamepad" and maps back without loss.
        OpenGamepadResult openGamepad(SDL_JoystickID which)
        {
            const GamepadId gamepad = static_cast<GamepadId>(which);
            SDL_Gamepad* const handle = SDL_OpenGamepad(which);
            if ( handle == nullptr )
            {
                // The connect event is still delivered; only button and
                // axis events are missing for this gamepad.
                log::warning("platform: opening gamepad {} failed: {}", gamepad, SDL_GetError());
                return { true, 0 };
            }

            const GamepadIdentity identity = identifyGamepad(handle, which);

            for ( auto it = m_gamepads.begin(); it != m_gamepads.end(); ++it )
            {
                const GamepadIdentity other = identifyGamepad(it->second,
                    static_cast<SDL_JoystickID>(it->first));
                if ( !samePhysicalController(identity, other) )
                {
                    continue;
                }

                if ( isVirtual(identity) )
                {
                    // Steam's virtual pad wins over the raw controller it
                    // stands in for. The game hears the raw pad leave first,
                    // then the virtual one arrive.
                    const SDL_JoystickID replaced =
                        static_cast<SDL_JoystickID>(it->first);
                    SDL_CloseGamepad(it->second);
                    m_ignoredGamepads.insert(it->first);
                    m_gamepads.erase(it);
                    m_gamepads[gamepad] = handle;
                    logGamepad(gamepad, handle, identity);
                    return { true, replaced };
                }

                // A raw pad that a virtual pad already stands in for is
                // opened only long enough to identify it.
                SDL_CloseGamepad(handle);
                m_ignoredGamepads.insert(gamepad);
                log::info("platform: ignoring gamepad {}: gamepad {} stands in for it",
                    gamepad, it->first);
                return {};
            }

            m_gamepads[gamepad] = handle;
            logGamepad(gamepad, handle, identity);
            return { true, 0 };
        }

        void closeGamepad(SDL_JoystickID which)
        {
            const auto found = m_gamepads.find(static_cast<GamepadId>(which));
            if ( found == m_gamepads.end() )
            {
                return;   // the open failed, or a removal without an add
            }
            SDL_CloseGamepad(found->second);
            m_gamepads.erase(found);
        }

        void closeAllGamepads()
        {
            for ( const auto& entry : m_gamepads )
            {
                SDL_CloseGamepad(entry.second);
            }
            m_gamepads.clear();
            m_ignoredGamepads.clear();
        }

        std::unordered_map<GamepadId, SDL_Gamepad*> m_gamepads;
        // Duplicates that were never opened, and raw pads a virtual pad
        // replaced: their events are dropped until SDL removes them.
        std::unordered_set<GamepadId> m_ignoredGamepads;
        // Pad swaps waiting to be handed to the game in order.
        std::deque<Event> m_pendingEvents;
        // The SDL poll batch being translated, and how far it has been handed
        // out. The whole batch is read before any of it is translated.
        std::vector<SDL_Event> m_sdlBatch;
        std::size_t m_batchIndex = 0;
        bool m_batchHasSteamActivity = false;
        // SDL timestamp of the latest Steam Controller activity, and the last
        // raw value of each of its axes, so a resting axis is not activity.
        std::optional<std::uint64_t> m_lastSteamActivityNs;
        std::unordered_map<std::uint32_t, Sint16> m_lastSteamAxisValues;
        // Key downs and mouse button downs dropped as Steam's echo: their
        // matching ups are dropped too, so no key sticks.
        std::unordered_set<int> m_droppedScancodes;
        std::unordered_set<int> m_droppedButtons;
        // Set once the timing filter first drops input, so the message is
        // logged once per session.
        bool m_loggedSteamEcho = false;
        // Keyboard and mouse names, keyed by device kind and id, so each is
        // logged once and the Steam check needs no repeated SDL lookup.
        std::unordered_map<std::uint64_t, std::string> m_inputDeviceNames;
        // Devices already reported as ignored while a Steam Controller is
        // open, so the message is logged once each.
        std::unordered_set<std::uint64_t> m_filteredInputDevices;
    };

}

    SDL_Window* sdlWindowOf(Window& window)
    {
        SdlWindow* const sdlWindow = dynamic_cast<SdlWindow*>(&window);
        return sdlWindow != nullptr ? sdlWindow->sdlWindow() : nullptr;
    }

    std::unique_ptr<Platform> createSdlPlatform()
    {
        if ( videoInUse )
        {
            log::warning("platform: an SDL platform already exists; there is only "
                "one video subsystem per process");
            return nullptr;
        }
        if ( !SDL_InitSubSystem(SDL_INIT_VIDEO) )
        {
            log::warning("platform: initializing the SDL video subsystem failed: {}",
                SDL_GetError());
            return nullptr;
        }
        // Without this hint SDL leaves the Steam Controller to Steam, or to
        // its lizard mode as a keyboard and mouse; the HIDAPI driver makes
        // it a real gamepad. It must be set before the gamepad subsystem
        // starts.
        if ( !SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1") )
        {
            log::warning("platform: enabling the Steam Controller HIDAPI driver failed: {}",
                SDL_GetError());
        }
        // Gamepads need their own subsystem; SDL only sends the hotplug,
        // button and axis events this queue carries while it is up.
        if ( !SDL_InitSubSystem(SDL_INIT_GAMEPAD) )
        {
            log::warning("platform: initializing the SDL gamepad subsystem failed: {}",
                SDL_GetError());
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            return nullptr;
        }
        videoInUse = true;
        return std::make_unique<SdlPlatform>();
    }

}
