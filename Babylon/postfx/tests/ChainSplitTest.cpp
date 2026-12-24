// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The chain's two parts, recordScene() and recordOutput(): what they record, refuse and report.

#include "ChainTestSupport.h"

#include <babylon/log/CaptureSink.h>

#include <doctest.h>

#include <cstddef>
#include <vector>

namespace
{
    using namespace babylon::postfx;
    using namespace babylon::postfx::test;
    using namespace babylon::render;

    // A rig with two Hdr effects, one of them with scratch targets, and two Ldr effects.
    struct FullRig : ChainRig
    {
        ProbeEffect hdrA{ "hdr-a", Stage::Hdr };
        ProbeEffect hdrB{ "hdr-b", Stage::Hdr };
        ProbeEffect ldrA{ "ldr-a", Stage::Ldr };
        ProbeEffect ldrB{ "ldr-b", Stage::Ldr };
        FrameInputs frame = makeFrame(16);
        OutputTarget window = makeOutput(32);

        FullRig()
        {
            hdrB.scratchCount = 2;
            REQUIRE(chain.add(hdrA));
            REQUIRE(chain.add(hdrB));
            REQUIRE(chain.add(ldrA));
            REQUIRE(chain.add(ldrB));
        }

        ~FullRig() { chain.close(); }  // before the effects go
    };

    void beginPassOn(CommandList& list, TextureHandle target)
    {
        PassDesc pass;
        ColorAttachment attachment;
        attachment.target = target;
        pass.colorTargets.push_back(attachment);
        REQUIRE(list.beginPass(pass));
    }

    // Runs the same frames through record() on one rig and through the three calls on another.
    template <class ChangeRig>
    void checkSameCommands(ChangeRig changeRig)
    {
        FullRig whole;
        FullRig parts;
        for ( int index = 0; index < 4; ++index )
        {
            CAPTURE(index);
            changeRig(whole, index);
            changeRig(parts, index);
            whole.run([&](CommandList& list)
            {
                REQUIRE(whole.chain.record(list, whole.frame, whole.window));
            });
            parts.showFrame(parts.frame, parts.window);

            CHECK_FALSE(whole.device.recorded().empty());
            CHECK((whole.device.recorded() == parts.device.recorded()));
            CHECK(lastRunText(whole.chain) == lastRunText(parts.chain));
            CHECK(whole.chain.sceneResult() == parts.chain.sceneResult());
            CHECK(whole.hdrB.pTargets->textureCount() == parts.hdrB.pTargets->textureCount());
        }
    }

    TEST_CASE("record() records the same commands as its three parts")
    {
        SUBCASE("steady frames")
        {
            checkSameCommands([](FullRig&, int) {});
        }
        SUBCASE("effects switched between frames")
        {
            checkSameCommands([](FullRig& rig, int index)
            {
                rig.hdrA.isActive = index % 2 == 0;
                rig.ldrB.isActive = index < 2;
            });
        }
        SUBCASE("a failing Hdr effect")
        {
            checkSameCommands([](FullRig& rig, int index) { rig.hdrA.fails = index != 1; });
        }
        SUBCASE("a failing last Ldr effect")
        {
            checkSameCommands([](FullRig& rig, int index) { rig.ldrB.fails = index != 1; });
        }
        SUBCASE("a scene of the scratch format and size of the output")
        {
            checkSameCommands([](FullRig& rig, int index)
            {
                if ( index == 0 )
                {
                    rig.frame = rig.makeFrame(32, TextureFormat::Rgba8);
                }
            });
        }
    }

    TEST_CASE("A later output repeats the kept scene without an Hdr effect")
    {
        FullRig rig;
        rig.frame.timeSeconds = 2.5;
        rig.frame.frameIndex  = 77;
        rig.frame.depth       = rig.device.createTexture(TextureDesc{ 16, 16, 1,
            TextureFormat::D32F, TextureUsage::DepthTarget | TextureUsage::Sampled });
        rig.ldrA.wants.depth  = true;
        const OutputTarget capture = rig.makeOutput(32);

        rig.showFrame(rig.frame, rig.window);
        const TextureHandle result = rig.chain.sceneResult();
        CHECK_FALSE(result.isNull());
        CHECK(result != rig.frame.color);

        // The caller's own copy of the inputs may change: the chain kept what the scene had.
        rig.frame.timeSeconds = 9.0;
        rig.frame.depth       = {};
        for ( int round = 1; round <= 3; ++round )
        {
            CAPTURE(round);
            const std::vector<PassInfo> passes = rig.showAgain(capture);
            REQUIRE(passes.size() == 3);  // copy, ldr-a, ldr-b
            CHECK(passes[0].input == result);
            CHECK(passes[1].input == passes[0].target);
            CHECK(passes[2].input == passes[1].target);
            CHECK(passes[2].target == capture.texture);
            for ( const PassInfo& pass : passes )
            {
                CHECK(pass.target != result);
            }
            CHECK(rig.hdrA.calls == 1);
            CHECK(rig.hdrB.calls == 1);
            CHECK(rig.ldrA.calls == 1 + round);
            CHECK(rig.ldrA.frame.timeSeconds == 2.5);
            CHECK(rig.ldrA.frame.frameIndex == 77);
            CHECK_FALSE(rig.ldrA.frame.depth.isNull());
            CHECK(rig.chain.sceneResult() == result);
            CHECK(lastRunText(rig.chain) == "hdr-a hdr-b copy ldr-a ldr-b");
            rig.chain.endFrame();
        }
    }

    TEST_CASE("Outputs of one scene may differ in texture, size and format")
    {
        FullRig rig;
        const OutputTarget small = rig.makeOutput(8, TextureFormat::Bgra8);
        const OutputTarget other = rig.makeOutput(32);

        const std::vector<PassInfo> passes = rig.run([&](CommandList& list)
        {
            REQUIRE(rig.chain.recordScene(list, rig.frame));
            REQUIRE(rig.chain.recordOutput(list, small));
            REQUIRE(rig.chain.recordOutput(list, rig.window));
            REQUIRE(rig.chain.recordOutput(list, other));
            rig.chain.endFrame();
        });

        REQUIRE(passes.size() == 4 + 3 * 3);  // the Hdr effects with two scratch passes, 3 outputs
        CHECK(passes[6].target == small.texture);
        CHECK(passes[9].target == rig.window.texture);
        CHECK(passes[12].target == other.texture);
        for ( const std::size_t first : { 4u, 7u, 10u } )
        {
            CHECK(passes[first].input == rig.chain.sceneResult());
        }
        // The two outputs of one size share their scratch targets.
        CHECK(passes[7].target == passes[10].target);
        CHECK(passes[8].target == passes[11].target);
        CHECK(passes[4].target != passes[7].target);
    }

    TEST_CASE("A scene without an output keeps its result for later")
    {
        FullRig rig;
        for ( int index = 0; index < 3; ++index )
        {
            const std::vector<PassInfo> passes = rig.run([&](CommandList& list)
            {
                REQUIRE(rig.chain.recordScene(list, rig.frame));
                rig.chain.endFrame();
            });
            CHECK(passes.size() == 4);
            CHECK(passes.back().target == rig.chain.sceneResult());
            CHECK(lastRunText(rig.chain) == "hdr-a hdr-b");
        }
        CHECK(rig.ldrA.calls == 0);

        const std::vector<PassInfo> passes = rig.showAgain(rig.window);
        REQUIRE(passes.size() == 3);
        CHECK(passes[0].input == rig.chain.sceneResult());
        CHECK(rig.hdrA.calls == 3);
    }

    TEST_CASE("An Ldr effect switched between two outputs shows in the second")
    {
        FullRig rig;
        rig.ldrB.isActive = false;
        rig.showFrame(rig.frame, rig.window);
        CHECK(lastRunText(rig.chain) == "hdr-a hdr-b copy ldr-a");

        rig.ldrB.isActive = true;
        CHECK(rig.showAgain(rig.window).size() == 3);
        CHECK(lastRunText(rig.chain) == "hdr-a hdr-b copy ldr-a ldr-b");

        rig.ldrA.isActive = false;
        rig.ldrB.isActive = false;
        const std::vector<PassInfo> passes = rig.showAgain(rig.window);
        REQUIRE(passes.size() == 1);
        CHECK(passes[0].input == rig.chain.sceneResult());
        CHECK(passes[0].target == rig.window.texture);
        CHECK(lastRunText(rig.chain) == "hdr-a hdr-b copy");

        // An Hdr effect switched off keeps its place in the scene that was already made.
        rig.hdrA.isActive = false;
        rig.showAgain(rig.window);
        CHECK(lastRunText(rig.chain) == "hdr-a hdr-b copy");
    }

    TEST_CASE("With no Hdr effect run the result is the frame's color")
    {
        FullRig rig;
        rig.hdrA.isActive    = false;
        rig.hdrB.wants.depth = true;

        rig.showFrame(rig.frame, rig.window);
        CHECK(rig.chain.sceneResult() == rig.frame.color);
        CHECK(lastRunText(rig.chain) == "copy ldr-a ldr-b");
        for ( int index = 0; index < 2; ++index )
        {
            const std::vector<PassInfo> passes = rig.showAgain(rig.window);
            REQUIRE(passes.size() == 3);
            CHECK(passes[0].input == rig.frame.color);
            rig.chain.endFrame();
        }
    }

    TEST_CASE("Failing effects in the two parts are skipped with one warning each")
    {
        babylon::log::CaptureSink sink;
        FullRig rig;
        rig.hdrB.fails = true;
        rig.ldrB.fails = true;

        std::vector<PassInfo> passes = rig.run([&](CommandList& list)
        {
            REQUIRE(rig.chain.recordScene(list, rig.frame));
        });
        REQUIRE(passes.size() == 3);  // hdr-a, and the scratch passes hdr-b left behind
        CHECK(rig.chain.sceneResult() == passes[0].target);
        CHECK(lastRunText(rig.chain) == "hdr-a");
        CHECK(sink.records().size() == 1);

        // The last Ldr effect failed, so the copy brings the image so far into the output.
        for ( int index = 0; index < 2; ++index )
        {
            passes = rig.showAgain(rig.window);
            REQUIRE(passes.size() == 3);
            CHECK(passes[0].input == rig.chain.sceneResult());
            CHECK(passes[2].input == passes[1].target);
            CHECK(passes[2].target == rig.window.texture);
            CHECK(lastRunText(rig.chain) == "hdr-a copy ldr-a copy");
            CHECK(sink.records().size() == 2);
        }

        // With every Hdr effect failing, the frame's color carries on.
        rig.hdrA.fails = true;
        rig.showFrame(rig.frame, rig.window);
        CHECK(rig.chain.sceneResult() == rig.frame.color);
        CHECK(sink.records().size() == 3);
    }

    TEST_CASE("Dropping the scene ends its outputs until the next scene")
    {
        babylon::log::CaptureSink sink;
        FullRig rig;
        rig.chain.dropScene();  // a safe no-op without one
        CHECK(rig.chain.sceneResult().isNull());

        rig.showFrame(rig.frame, rig.window);
        rig.chain.dropScene();
        rig.chain.dropScene();
        CHECK(rig.chain.sceneResult().isNull());
        CHECK(sink.records().empty());

        CommandList list = rig.device.beginFrame();
        CHECK_FALSE(rig.chain.recordOutput(list, rig.window));
        CHECK(list.commands().empty());
        CHECK(sink.records().size() == 1);

        rig.showFrame(rig.frame, rig.window);
        CHECK_FALSE(rig.chain.sceneResult().isNull());
        CHECK(sink.records().size() == 1);
    }

    TEST_CASE("Closing the chain drops the scene and reopening starts without one")
    {
        babylon::log::CaptureSink sink;
        FullRig rig;
        rig.showFrame(rig.frame, rig.window);
        const TextureHandle result = rig.chain.sceneResult();

        rig.chain.close();
        CHECK(rig.chain.sceneResult().isNull());
        CHECK(rig.chain.lastRun().empty());
        rig.chain.endFrame();
        CHECK(sink.records().empty());
        CHECK(rig.device.readTexture(result, 0).empty());  // the kept target is gone, not leaked
        sink.clear();

        CommandList closedList = rig.device.beginFrame();
        CHECK_FALSE(rig.chain.recordOutput(closedList, rig.window));
        CHECK(sink.records().size() == 1);
        CHECK_FALSE(rig.chain.recordScene(closedList, rig.frame));
        CHECK(sink.records().size() == 2);
        sink.clear();

        REQUIRE(rig.chain.open());
        CommandList list = rig.device.beginFrame();
        CHECK_FALSE(rig.chain.recordOutput(list, rig.window));
        CHECK(sink.records().size() == 1);
        rig.showFrame(rig.frame, rig.window);
        CHECK(rig.showAgain(rig.window).size() == 3);
        CHECK(sink.records().size() == 1);
    }

    TEST_CASE("A refused scene warns once, records nothing and leaves no kept scene")
    {
        FullRig rig;
        rig.showFrame(rig.frame, rig.window);
        FrameInputs bad = rig.frame;
        bool inPass     = false;
        SUBCASE("no color") { bad.color = {}; }
        SUBCASE("no width") { bad.width = 0; }
        SUBCASE("no height") { bad.height = 0; }
        SUBCASE("inside a pass") { inPass = true; }

        babylon::log::CaptureSink sink;
        CommandList list = rig.device.beginFrame();
        if ( inPass )
        {
            beginPassOn(list, rig.window.texture);
        }
        const std::size_t before = list.commands().size();
        CHECK_FALSE(rig.chain.recordScene(list, bad));
        CHECK(sink.records().size() == 1);
        CHECK(list.commands().size() == before);
        CHECK(rig.chain.sceneResult().isNull());
        CHECK(rig.hdrA.calls == 1);
        CHECK(lastRunText(rig.chain) == "hdr-a hdr-b copy ldr-a ldr-b");  // unchanged
    }

    TEST_CASE("A refused output warns once, records nothing and leaves the scene kept")
    {
        FullRig rig;
        rig.showFrame(rig.frame, rig.window);
        const TextureHandle result = rig.chain.sceneResult();
        OutputTarget bad           = rig.window;
        bool inPass                = false;
        SUBCASE("no width") { bad.width = 0; }
        SUBCASE("no height") { bad.height = 0; }
        SUBCASE("the kept result as the output") { bad.texture = result; }
        SUBCASE("inside a pass") { inPass = true; }

        babylon::log::CaptureSink sink;
        CommandList list = rig.device.beginFrame();
        if ( inPass )
        {
            beginPassOn(list, rig.window.texture);
        }
        const std::size_t before = list.commands().size();
        CHECK_FALSE(rig.chain.recordOutput(list, bad));
        CHECK(sink.records().size() == 1);
        CHECK(list.commands().size() == before);
        CHECK(rig.chain.sceneResult() == result);
        CHECK(rig.ldrA.calls == 1);
        CHECK(rig.showAgain(rig.window).size() == 3);
    }

    TEST_CASE("A refused record() leaves no kept scene")
    {
        FullRig rig;
        rig.showFrame(rig.frame, rig.window);
        OutputTarget bad = rig.window;
        bad.width        = 0;

        babylon::log::CaptureSink sink;
        CommandList list = rig.device.beginFrame();
        CHECK_FALSE(rig.chain.record(list, rig.frame, bad));
        CHECK(sink.records().size() == 1);
        CHECK(list.commands().empty());
        CHECK(rig.chain.sceneResult().isNull());
        CHECK(rig.hdrA.calls == 1);
    }
}
