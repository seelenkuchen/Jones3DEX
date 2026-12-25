// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The scratch targets behind the chain's two parts: no churn, no leak, and the kept result stays
// the chain's own.

#include "ChainTestSupport.h"

#include <babylon/log/CaptureSink.h>

#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace
{
    using namespace babylon::postfx;
    using namespace babylon::postfx::test;
    using namespace babylon::render;

    bool contains(const std::vector<TextureHandle>& textures, TextureHandle texture)
    {
        return std::find(textures.begin(), textures.end(), texture) != textures.end();
    }

    // Two Hdr effects and two Ldr effects that all ask for scratch targets of the scene's format.
    // Scene and window have one size, so every target competes with the kept result.
    struct ScratchRig : ChainRig
    {
        ProbeEffect hdrA{ "hdr-a", Stage::Hdr };
        ProbeEffect hdrB{ "hdr-b", Stage::Hdr };
        ProbeEffect ldrA{ "ldr-a", Stage::Ldr };
        ProbeEffect ldrB{ "ldr-b", Stage::Ldr };
        FrameInputs frame;
        OutputTarget window = makeOutput(16);
        OutputTarget capture = makeOutput(16);
        OutputTarget smallCapture = makeOutput(8);

        // Every texture a pass drew into or read, in order of appearance. A target that is
        // destroyed and made again gets a new handle, so a steady chain adds none.
        std::vector<TextureHandle> seen;

        explicit ScratchRig(TextureFormat sceneFormat)
            : frame(makeFrame(16, sceneFormat))
        {
            for ( ProbeEffect* pEffect : { &hdrA, &hdrB, &ldrA, &ldrB } )
            {
                pEffect->scratchCount  = 2;
                pEffect->scratchFormat = sceneFormat;
                REQUIRE(chain.add(*pEffect));
            }
        }

        ~ScratchRig() { chain.close(); }  // before the effects go

        void note(const std::vector<PassInfo>& passes)
        {
            for ( const PassInfo& pass : passes )
            {
                for ( const TextureHandle texture : { pass.target, pass.input } )
                {
                    if ( !texture.isNull() && !contains(seen, texture) )
                    {
                        seen.push_back(texture);
                    }
                }
            }
        }

        std::size_t targetCount() const { return hdrA.pTargets->textureCount(); }
    };

    TEST_CASE("The pool never hands out the kept result")
    {
        TextureFormat format = TextureFormat::Rgba16F;
        SUBCASE("a scene in Rgba16F") {}
        SUBCASE("a scene in the format of the Ldr targets") { format = TextureFormat::Rgba8; }
        ScratchRig rig(format);

        for ( int index = 0; index < 4; ++index )
        {
            CAPTURE(index);
            rig.showFrame(rig.frame, rig.window);
            const TextureHandle result = rig.chain.sceneResult();
            REQUIRE_FALSE(result.isNull());
            CHECK(result != rig.frame.color);

            // The Hdr effects of this scene, including the one that ran after its input was made.
            CHECK_FALSE(contains(rig.hdrA.scratch, result));
            CHECK_FALSE(contains(rig.hdrB.scratch, result));
            CHECK_FALSE(contains(rig.hdrB.scratch, rig.hdrB.input));
            CHECK_FALSE(contains(rig.ldrA.scratch, result));

            // After endFrame() every target is free again except the result.
            for ( const OutputTarget& output : { rig.capture, rig.smallCapture, rig.capture } )
            {
                for ( const PassInfo& pass : rig.showAgain(output) )
                {
                    CHECK(pass.target != result);
                }
                CHECK(rig.ldrA.scratch.size() == 2);
                CHECK_FALSE(contains(rig.ldrA.scratch, result));
                CHECK_FALSE(contains(rig.ldrB.scratch, result));
                rig.chain.endFrame();
                CHECK(rig.chain.sceneResult() == result);
            }
        }
    }

    TEST_CASE("Steady frames create and destroy no target, with or without extra outputs")
    {
        TextureFormat format  = TextureFormat::Rgba16F;
        bool captureInFrame   = false;
        bool captureLater     = false;
        bool captureSmall     = false;
        SUBCASE("no extra output") {}
        SUBCASE("an extra output in the frame") { captureInFrame = true; }
        SUBCASE("an extra output after endFrame()") { captureLater = true; }
        SUBCASE("extra outputs of another size") { captureLater = captureSmall = true; }
        SUBCASE("extra outputs everywhere")
        {
            captureInFrame = captureLater = captureSmall = true;
        }
        SUBCASE("extra outputs everywhere, one format for all targets")
        {
            format         = TextureFormat::Rgba8;
            captureInFrame = captureLater = captureSmall = true;
        }
        ScratchRig rig(format);

        const auto step = [&]
        {
            rig.note(rig.run([&](CommandList& list)
            {
                REQUIRE(rig.chain.recordScene(list, rig.frame));
                REQUIRE(rig.chain.recordOutput(list, rig.window));
                if ( captureInFrame )
                {
                    REQUIRE(rig.chain.recordOutput(list, rig.capture));
                }
                rig.chain.endFrame();
            }));
            if ( captureLater )
            {
                rig.note(rig.showAgain(rig.capture));
            }
            if ( captureSmall )
            {
                rig.note(rig.showAgain(rig.smallCapture));
            }
        };

        step();
        step();
        const std::size_t steadyCount = rig.targetCount();
        const std::size_t steadySeen  = rig.seen.size();
        for ( int index = 0; index < 10; ++index )
        {
            CAPTURE(index);
            step();
            CHECK(rig.targetCount() == steadyCount);
            CHECK(rig.seen.size() == steadySeen);
        }
    }

    TEST_CASE("An extra output leaves the next frame its targets and its own are freed later")
    {
        ScratchRig rig(TextureFormat::Rgba16F);
        for ( int index = 0; index < 3; ++index )
        {
            rig.note(rig.showFrame(rig.frame, rig.window));
        }
        const std::size_t steadyCount                 = rig.targetCount();
        const std::vector<TextureHandle> frameTargets = rig.seen;

        for ( int index = 0; index < 3; ++index )
        {
            rig.showAgain(rig.smallCapture);
            CHECK(rig.targetCount() > steadyCount);
            rig.note(rig.showFrame(rig.frame, rig.window));
            CHECK(rig.seen == frameTargets);
        }

        // The captures stopped: the frame above still counts the last one, the next one frees it.
        rig.note(rig.showFrame(rig.frame, rig.window));
        CHECK(rig.targetCount() == steadyCount);
        CHECK(rig.seen == frameTargets);
    }

    TEST_CASE("A chain that shows nothing frees the targets of its outputs")
    {
        ScratchRig rig(TextureFormat::Rgba16F);
        const auto sceneOnly = [&]
        {
            rig.run([&](CommandList& list)
            {
                REQUIRE(rig.chain.recordScene(list, rig.frame));
                rig.chain.endFrame();
            });
        };
        sceneOnly();
        sceneOnly();
        const std::size_t steadyCount = rig.targetCount();

        rig.showAgain(rig.capture);
        CHECK(rig.targetCount() > steadyCount);
        sceneOnly();
        sceneOnly();
        CHECK(rig.targetCount() == steadyCount);
    }

    TEST_CASE("Two scenes in one frame reuse the same targets")
    {
        ScratchRig rig(TextureFormat::Rgba16F);
        rig.showFrame(rig.frame, rig.window);
        const std::size_t oneScene = rig.targetCount();

        rig.run([&](CommandList& list)
        {
            for ( const OutputTarget& output : { rig.window, rig.capture } )
            {
                REQUIRE(rig.chain.recordScene(list, rig.frame));
                REQUIRE(rig.chain.recordOutput(list, output));
            }
            rig.chain.endFrame();
        });
        CHECK(rig.targetCount() == oneScene);
    }

    TEST_CASE("A new scene size frees the old targets, the old result too")
    {
        babylon::log::CaptureSink sink;
        ScratchRig rig(TextureFormat::Rgba16F);
        // The output has a size of its own, so nothing else has a use for the scene's targets.
        rig.showFrame(rig.frame, rig.smallCapture);
        rig.showFrame(rig.frame, rig.smallCapture);
        const std::size_t steadyCount = rig.targetCount();
        const TextureHandle oldResult = rig.chain.sceneResult();

        const FrameInputs bigger = rig.makeFrame(24);
        rig.showFrame(bigger, rig.smallCapture);
        CHECK(rig.chain.sceneResult() != oldResult);
        CHECK(rig.showAgain(rig.smallCapture).front().input == rig.chain.sceneResult());

        // As many targets as before the change: none of the old size is left.
        CHECK(rig.targetCount() == steadyCount);
        CHECK(sink.records().empty());
        CHECK(rig.device.readTexture(oldResult, 0).empty());
    }

    TEST_CASE("A list may read the old scene and record a new one before it is submitted")
    {
        babylon::log::CaptureSink sink;
        ScratchRig rig(TextureFormat::Rgba16F);
        rig.showFrame(rig.frame, rig.window);
        const TextureHandle oldResult = rig.chain.sceneResult();
        const FrameInputs bigger      = rig.makeFrame(24);

        // The device drops a pass that names a destroyed texture, with a warning.
        std::vector<PassInfo> passes;
        SUBCASE("a scene of another size")
        {
            passes = rig.run([&](CommandList& list)
            {
                REQUIRE(rig.chain.recordOutput(list, rig.capture));
                REQUIRE(rig.chain.recordScene(list, bigger));
                REQUIRE(rig.chain.recordOutput(list, rig.window));
                rig.chain.endFrame();
            });
        }
        SUBCASE("a dropped scene")
        {
            passes = rig.run([&](CommandList& list)
            {
                REQUIRE(rig.chain.recordOutput(list, rig.capture));
                rig.chain.dropScene();
                rig.chain.endFrame();
            });
        }
        REQUIRE_FALSE(passes.empty());
        CHECK(passes.front().input == oldResult);
        CHECK(sink.records().empty());

        rig.chain.endFrame();
        CHECK(rig.device.readTexture(oldResult, 0).empty());  // and freed one frame later
    }
}
