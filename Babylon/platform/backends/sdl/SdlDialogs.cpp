// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "SdlDialogs.h"

#include "../../src/FileFilter.h"

#include <babylon/log/Log.h>

#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cstddef>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace babylon::platform::sdl
{
namespace
{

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

}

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

}
