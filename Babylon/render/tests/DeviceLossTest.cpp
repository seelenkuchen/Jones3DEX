// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The Device contract for a lost device, on the Null device, which can lose
// itself in any call. What the SDL GPU device does when its driver reports a
// loss is in backends/sdl/tests/VulkanDeviceLossTest.cpp.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>
#include <babylon/log/Log.h>

#include "DeviceLossHelpers.h"

#include <doctest.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using babylon::log::Level;
    using namespace babylon::render;
    using namespace babylon::render::test;

    struct Stage
    {
        DriverCall call;
        const char* name;   // as in the logged line
    };

    constexpr Stage kStages[] = {
        { DriverCall::CreateTexture, "createTexture" },
        { DriverCall::UploadTexture, "uploadTexture" },
        { DriverCall::ReadTexture, "readTexture" },
        { DriverCall::CreateBuffer, "createBuffer" },
        { DriverCall::UploadBuffer, "uploadBuffer" },
        { DriverCall::ReadBuffer, "readBuffer" },
        { DriverCall::CreateSampler, "createSampler" },
        { DriverCall::CreatePipeline, "createPipeline" },
        { DriverCall::Submit, "submit" },
    };
}

TEST_CASE("NullDevice: loses itself in the chosen call, logs it once and stays lost")
{
    for ( const Stage& stage : kStages )
    {
        INFO("lost in: " << stage.name);
        CaptureSink sink;
        const std::unique_ptr<NullDevice> device = createNullDevice();
        const LossScene scene(*device);
        CHECK_FALSE(device->isLost());
        CHECK(device->lossReason().empty());

        device->loseAt(stage.call);
        const int failed = scene.useEverything();
        CHECK(device->isLost());
        CHECK(device->lossReason() == std::string(stage.name) + ": the test asked for it");
        // The call that lost it and all that came after.
        CHECK(failed == LossScene::kCalls - static_cast<int>(&stage - kStages));
        REQUIRE(sink.records().size() == 1);
        CHECK(sink.records()[0].level == Level::Error);
        CHECK(sink.records()[0].message == "render: the graphics device was lost: "
            + std::string(stage.name) + ": the test asked for it");
        sink.clear();

        const std::uint64_t driverCalls = device->driverCalls();
        checkLostDevice(*device, scene);
        CHECK(device->driverCalls() == driverCalls);
        CHECK(sink.records().empty());
    }
}

TEST_CASE("NullDevice: loseAt() counts the calls that still work")
{
    CaptureSink sink;
    const std::unique_ptr<NullDevice> device = createNullDevice();
    device->loseAt(DriverCall::Submit, 2);
    for ( int i = 0; i < 2; ++i )
    {
        CommandList list = device->beginFrame();
        CHECK(device->submit(list));
        CHECK_FALSE(device->isLost());
    }
    CommandList list = device->beginFrame();
    CHECK_FALSE(device->submit(list));
    CHECK(device->isLost());
    CHECK(sink.records().size() == 1);
}

TEST_CASE("NullDevice: a refused call or too little memory is not a loss")
{
    CaptureSink sink;
    const std::unique_ptr<NullDevice> device = createNullDevice();
    CHECK(device->createTexture(TextureDesc{}).isNull());
    CHECK(device->createBuffer(BufferDesc{}).isNull());
    CHECK_FALSE(device->uploadBuffer(BufferHandle{}, 0, {}));
    CHECK(sink.records().size() == 3);
    CHECK(sink.records()[0].level == Level::Warning);
    CHECK_FALSE(device->isLost());
}
