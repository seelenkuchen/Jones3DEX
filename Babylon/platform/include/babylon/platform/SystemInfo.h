// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <string>

namespace babylon::platform
{

    // One line about the operating system and the machine for a log, such as
    // "Linux 6.8.0 (Ubuntu 24.04 LTS), 16 CPU threads, 32000 MB RAM" or
    // "Windows 10.0.22631, ...", with ", Wine <version>" when Windows is wine.
    // Never empty; a part that can't be found out is left out. It holds no
    // user or host name. Needs no platform object. For people to read, not for
    // branching.
    std::string describeSystem();

}
