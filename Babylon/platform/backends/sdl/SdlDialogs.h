// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the SDL platform backend: the native path pickers behind
// chooseFolder() and chooseFile(). This header is not part of the module's
// public interface.

#pragma once

#include <babylon/platform/Platform.h>

#include <SDL3/SDL_dialog.h>

#include <span>
#include <string_view>

namespace babylon::platform::sdl
{

    // Shows a native open dialog of the given type and waits for the answer.
    // kind names the picker in warnings ("folder" or "file"). The filter
    // names, patterns and SDL filter array live here until the callback has
    // recorded its answer, because SDL reads them until then.
    PathChoice showPathDialog(SDL_FileDialogType type, std::string_view kind,
        std::string_view title, std::string_view defaultLocation,
        std::span<const FileFilter> filters);

}
