// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/platform/SdlLogCapture.h>

#include <SDL3/SDL_log.h>

#include <array>
#include <string>
#include <string_view>

namespace babylon::platform
{
namespace
{

    constexpr std::array<std::string_view, 10> kCategoryNames{
        "application", "error", "assert", "system", "audio", "video", "render", "input", "test",
        "GPU" };
    static_assert(SDL_LOG_CATEGORY_GPU + 1 == kCategoryNames.size());

    // The categories whose threshold is lowered, and to what. SDL GPU logs the
    // device and driver it picked as information.
    struct Threshold
    {
        SDL_LogCategory category;
        SDL_LogPriority priority;
    };
    constexpr std::array<Threshold, 5> kThresholds{ {
        { SDL_LOG_CATEGORY_GPU, SDL_LOG_PRIORITY_INFO },
        { SDL_LOG_CATEGORY_VIDEO, SDL_LOG_PRIORITY_WARN },
        { SDL_LOG_CATEGORY_AUDIO, SDL_LOG_PRIORITY_WARN },
        { SDL_LOG_CATEGORY_INPUT, SDL_LOG_PRIORITY_WARN },
        { SDL_LOG_CATEGORY_SYSTEM, SDL_LOG_PRIORITY_WARN },
    } };

    log::Level levelOf(SDL_LogPriority priority)
    {
        if ( priority >= SDL_LOG_PRIORITY_ERROR )
        {
            return log::Level::Error;
        }
        if ( priority == SDL_LOG_PRIORITY_WARN )
        {
            return log::Level::Warning;
        }
        return priority == SDL_LOG_PRIORITY_INFO ? log::Level::Info : log::Level::Debug;
    }

    std::string_view categoryName(int category)
    {
        return category >= 0 && static_cast<std::size_t>(category) < kCategoryNames.size()
            ? kCategoryNames[static_cast<std::size_t>(category)] : "other";
    }

}

    struct SdlLogCapture::State
    {
        log::Sink* sink = nullptr;
        SDL_LogOutputFunction previousOutput = nullptr;
        void* previousUserdata = nullptr;
        // The thresholds before the capture, in kThresholds' order.
        std::array<SDL_LogPriority, kThresholds.size()> previousPriorities{};

        static void SDLCALL output(void* userdata, int category, SDL_LogPriority priority,
            const char* message)
        {
            const State& state = *static_cast<const State*>(userdata);
            if ( state.previousOutput != nullptr && state.wasLogged(category, priority) )
            {
                state.previousOutput(state.previousUserdata, category, priority, message);
            }
            std::string text = "SDL ";
            text += categoryName(category);
            text += ": ";
            text += message;
            state.sink->write({ levelOf(priority), text });
        }

        // True when SDL would have logged this without the capture.
        bool wasLogged(int category, SDL_LogPriority priority) const
        {
            for ( std::size_t i = 0; i < kThresholds.size(); ++i )
            {
                if ( kThresholds[i].category == category )
                {
                    return priority >= previousPriorities[i];
                }
            }
            return true;
        }
    };

    SdlLogCapture::SdlLogCapture(log::Sink& sink)
        : m_state(std::make_unique<State>())
    {
        m_state->sink = &sink;
        for ( std::size_t i = 0; i < kThresholds.size(); ++i )
        {
            m_state->previousPriorities[i] = SDL_GetLogPriority(kThresholds[i].category);
        }
        SDL_GetLogOutputFunction(&m_state->previousOutput, &m_state->previousUserdata);
        SDL_SetLogOutputFunction(&State::output, m_state.get());
        for ( std::size_t i = 0; i < kThresholds.size(); ++i )
        {
            // Someone who asked SDL for more detail (SDL_LOGGING) keeps it.
            if ( m_state->previousPriorities[i] > kThresholds[i].priority )
            {
                SDL_SetLogPriority(kThresholds[i].category, kThresholds[i].priority);
            }
        }
    }

    SdlLogCapture::~SdlLogCapture()
    {
        for ( std::size_t i = 0; i < kThresholds.size(); ++i )
        {
            SDL_SetLogPriority(kThresholds[i].category, m_state->previousPriorities[i]);
        }
        SDL_SetLogOutputFunction(m_state->previousOutput, m_state->previousUserdata);
    }

}
