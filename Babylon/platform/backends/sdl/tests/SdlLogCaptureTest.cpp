// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/platform/SdlLogCapture.h>

#include <babylon/log/CaptureSink.h>

#include <SDL3/SDL_log.h>

#include <doctest.h>

#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{
    using babylon::log::Level;
    using babylon::platform::SdlLogCapture;

    // Stands in for the output SDL had before the capture.
    std::vector<std::string>& earlierOutput()
    {
        static std::vector<std::string> lines;
        return lines;
    }

    void SDLCALL recordEarlier(void*, int, SDL_LogPriority, const char* message)
    {
        earlierOutput().push_back(message);
    }

    // Puts SDL's log back as it was after each test case.
    class EarlierOutput
    {
    public:
        EarlierOutput()
        {
            SDL_GetLogOutputFunction(&m_function, &m_userdata);
            SDL_ResetLogPriorities();
            SDL_SetLogOutputFunction(&recordEarlier, nullptr);
            earlierOutput().clear();
        }

        ~EarlierOutput()
        {
            SDL_SetLogOutputFunction(m_function, m_userdata);
            SDL_ResetLogPriorities();
        }

    private:
        SDL_LogOutputFunction m_function = nullptr;
        void* m_userdata = nullptr;
    };

    class CountingSink final : public babylon::log::Sink
    {
    public:
        void write(const babylon::log::Record&) override
        {
            const std::lock_guard lock(m_mutex);
            ++m_count;
        }

        int count() const
        {
            return m_count;
        }

    private:
        std::mutex m_mutex;
        int m_count = 0;
    };
}

TEST_CASE("The SDL log capture hands SDL's messages to the sink with category and level")
{
    const EarlierOutput earlier;
    babylon::log::CaptureSink sink;
    const SdlLogCapture capture(sink);

    SDL_LogError(SDL_LOG_CATEGORY_GPU, "device %d lost", 7);
    SDL_LogCritical(SDL_LOG_CATEGORY_VIDEO, "no display");
    SDL_LogWarn(SDL_LOG_CATEGORY_GPU, "slow path");
    SDL_LogInfo(SDL_LOG_CATEGORY_GPU, "Vulkan Device: test");
    SDL_LogError(SDL_LOG_CATEGORY_CUSTOM, "mine");

    REQUIRE(sink.records().size() == 5);
    CHECK(sink.records()[0].level == Level::Error);
    CHECK(sink.records()[0].message == "SDL GPU: device 7 lost");
    CHECK(sink.records()[1].level == Level::Error);
    CHECK(sink.records()[1].message == "SDL video: no display");
    CHECK(sink.records()[2].level == Level::Warning);
    CHECK(sink.records()[2].message == "SDL GPU: slow path");
    CHECK(sink.records()[3].level == Level::Info);
    CHECK(sink.records()[3].message == "SDL GPU: Vulkan Device: test");
    CHECK(sink.records()[4].message == "SDL other: mine");
}

TEST_CASE("The SDL log capture leaves the earlier output as it was")
{
    const EarlierOutput earlier;
    {
        babylon::log::CaptureSink sink;
        const SdlLogCapture capture(sink);
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "an error");
        SDL_LogWarn(SDL_LOG_CATEGORY_GPU, "a warning");   // SDL's default keeps this quiet
        SDL_LogDebug(SDL_LOG_CATEGORY_GPU, "a detail");
        CHECK(sink.records().size() == 2);
        CHECK(earlierOutput() == std::vector<std::string>{ "an error" });
    }

    // After the capture the output, its data and the thresholds are back.
    SDL_LogError(SDL_LOG_CATEGORY_GPU, "after");
    SDL_LogWarn(SDL_LOG_CATEGORY_GPU, "quiet again");
    CHECK(earlierOutput() == std::vector<std::string>{ "an error", "after" });
    CHECK(SDL_GetLogPriority(SDL_LOG_CATEGORY_GPU) == SDL_LOG_PRIORITY_ERROR);
}

TEST_CASE("The SDL log capture keeps a lower threshold someone asked for")
{
    const EarlierOutput earlier;
    SDL_SetLogPriority(SDL_LOG_CATEGORY_GPU, SDL_LOG_PRIORITY_DEBUG);
    babylon::log::CaptureSink sink;
    {
        const SdlLogCapture capture(sink);
        SDL_LogDebug(SDL_LOG_CATEGORY_GPU, "a detail");
    }
    REQUIRE(sink.records().size() == 1);
    CHECK(sink.records()[0].level == Level::Debug);
    CHECK(earlierOutput() == std::vector<std::string>{ "a detail" });
    CHECK(SDL_GetLogPriority(SDL_LOG_CATEGORY_GPU) == SDL_LOG_PRIORITY_DEBUG);
}

TEST_CASE("The SDL log capture takes messages from other threads")
{
    const EarlierOutput earlier;
    CountingSink sink;
    {
        const SdlLogCapture capture(sink);
        std::vector<std::thread> threads;
        for ( int i = 0; i < 4; ++i )
        {
            threads.emplace_back([]
            {
                for ( int line = 0; line < 50; ++line )
                {
                    SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "line %d", line);
                }
            });
        }
        for ( std::thread& thread : threads )
        {
            thread.join();
        }
    }
    CHECK(sink.count() == 200);
}
