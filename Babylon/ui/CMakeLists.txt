# SPDX-License-Identifier: MPL-2.0
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

babylon_add_module(ui
    SOURCES src/Ui.cpp src/UiState.h src/UiLayout.cpp src/UiDraw.cpp
        src/UiFocus.cpp src/UiText.cpp src/UiInput.cpp src/UiPointer.cpp
        src/UiScreens.cpp src/NullPainter.cpp
    DEPS log
    PUBLIC_DEPS cvars platform)
babylon_add_module_tests(ui
    DEPS log cvars platform
    SOURCES tests/UiFocusTest.cpp tests/UiBindingTest.cpp tests/UiTextTest.cpp
        tests/UiInputTest.cpp tests/UiLayoutTest.cpp tests/UiDrawTest.cpp
        tests/UiPointerTest.cpp tests/UiWheelAltTest.cpp)
