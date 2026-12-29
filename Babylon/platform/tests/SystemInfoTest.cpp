// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/platform/SystemInfo.h>

#include <doctest.h>

#include <string>

TEST_CASE("The system description is one line naming the system and the machine")
{
    const std::string text = babylon::platform::describeSystem();
    CAPTURE(text);
    CHECK_FALSE(text.starts_with("Unknown"));
    CHECK(text.find('\n') == std::string::npos);
    CHECK(text.find(" CPU threads, ") != std::string::npos);
    CHECK(text.ends_with(" MB RAM"));
#ifdef _WIN32
    CHECK(text.starts_with("Windows "));
    // The version is really there: a digit follows the name.
    CHECK((text[8] >= '0' && text[8] <= '9'));
#endif
}
