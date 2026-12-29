// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <babylon/log/Sink.h>

#include <memory>

namespace babylon::platform
{

    // While it lives, gives the messages SDL logs itself to a sink, as
    // "SDL <category>: <message>", such as "SDL GPU: ...". They still go where
    // they went before, normally stderr.
    //
    // SDL by default only logs errors. The capture also takes SDL's warnings
    // for GPU, video, audio, input and system, and what SDL GPU tells about the
    // device it opens; those extra messages reach the sink only. SDL's errors
    // and critical messages arrive as Level::Error, everything below
    // information as Level::Debug.
    //
    // The sink gets the records directly, not through babylon::log, on the
    // thread SDL logs from, which can be any. SDL holds a lock of its own then,
    // so the sink must not call SDL. The sink must also be safe against calls
    // from babylon::log at the same time if it is attached there.
    //
    // Make one at a time, before the platform to miss nothing.
    class SdlLogCapture
    {
    public:
        explicit SdlLogCapture(log::Sink& sink);
        ~SdlLogCapture();
        SdlLogCapture(const SdlLogCapture&) = delete;
        SdlLogCapture& operator=(const SdlLogCapture&) = delete;

    private:
        struct State;
        std::unique_ptr<State> m_state;
    };

}
