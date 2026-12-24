// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.


// Pixels of the chain's two parts: an extra output shows the same frame as the first one.

#include <babylon/postfx/Chain.h>
#include <babylon/postfx/CopyEffect.h>
#include <babylon/postfx/Effect.h>
#include <babylon/postfx/FilmGrainEffect.h>
#include <babylon/postfx/FrameInputs.h>
#include <babylon/postfx/VignetteEffect.h>

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include "../../render/backends/sdl/tests/GpuRequirement.h"
#include "../../render/backends/sdl/tests/KeepGpuDriverLoaded.h"

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using namespace babylon::postfx;
    using namespace babylon::render;

    constexpr std::uint32_t kSceneSize = 32;

    std::string joined(const babylon::log::CaptureSink& sink)
    {
        std::string text;
        for ( const auto& record : sink.records() )
        {
            text += text.empty() ? "" : "; ";
            text += record.message;
        }
        return text;
    }

    // An Hdr effect with state: the first scene passes through, every later one turns grey. Running
    // it again for an extra output would show.
    class FirstSceneOnlyEffect final : public Effect
    {
    public:
        int calls = 0;

        std::string_view name() const override { return "first scene only"; }
        Stage stage() const override { return Stage::Hdr; }
        bool active() const override { return true; }
        void releaseResources() override { m_copy.releaseResources(); }

    private:
        bool doRecord(PassContext& ctx) override
        {
            ++calls;
            if ( calls == 1 )
            {
                return m_copy.record(ctx);
            }
            PassDesc pass;
            ColorAttachment attachment;
            attachment.target = ctx.output;
            attachment.clear  = ClearColor{ 0.5f, 0.5f, 0.5f, 1.0f };
            pass.colorTargets.push_back(attachment);
            return ctx.list.beginPass(pass) && ctx.list.endPass();
        }

        CopyEffect m_copy;
    };

    // The scene is in the format of the Ldr scratch targets, so the kept result competes with them.
    TextureHandle makeScene(Device& device)
    {
        std::vector<std::byte> texels;
        for ( std::uint32_t y = 0; y < kSceneSize; ++y )
        {
            for ( std::uint32_t x = 0; x < kSceneSize; ++x )
            {
                texels.push_back(static_cast<std::byte>(x * 8u));
                texels.push_back(static_cast<std::byte>(y * 8u));
                texels.push_back(static_cast<std::byte>(((x / 4u + y / 4u) % 2u) * 200u));
                texels.push_back(std::byte{ 255 });
            }
        }
        const TextureHandle scene = device.createTexture(TextureDesc{ kSceneSize, kSceneSize, 1,
            TextureFormat::Rgba8, TextureUsage::Sampled });
        REQUIRE_FALSE(scene.isNull());
        REQUIRE(device.uploadTexture(scene, 0, texels));
        return scene;
    }

    OutputTarget makeOutput(Device& device, std::uint32_t size)
    {
        OutputTarget output;
        output.texture = device.createTexture(TextureDesc{ size, size, 1, TextureFormat::Rgba8,
            TextureUsage::ColorTarget });
        output.format  = TextureFormat::Rgba8;
        output.width   = size;
        output.height  = size;
        REQUIRE_FALSE(output.texture.isNull());
        return output;
    }

    // A chain with the stateful Hdr effect, vignette, film grain and a second vignette. With three
    // Ldr effects both scratch targets of an output are drawn into twice, so a kept result handed
    // out as one of them would not survive.
    struct GrainChain
    {
        Device& device;
        FirstSceneOnlyEffect hdr;
        VignetteEffect vignette;
        FilmGrainEffect grain;
        VignetteEffect edge;
        Chain chain;

        explicit GrainChain(Device& target)
            : device(target)
            , chain(target)
        {
            vignette.setSettings(VignetteSettings{ 0.8f, 0.2f, 1.0f });
            grain.setSettings(FilmGrainSettings{ 0.1f });
            edge.setSettings(VignetteSettings{ 0.5f, 0.6f, 1.0f });
            REQUIRE(chain.open());
            REQUIRE(chain.add(hdr));
            REQUIRE(chain.add(vignette));
            REQUIRE(chain.add(grain));
            REQUIRE(chain.add(edge));
        }

        static FrameInputs frameOf(TextureHandle scene, std::uint64_t frameIndex)
        {
            FrameInputs frame;
            frame.color       = scene;
            frame.colorFormat = TextureFormat::Rgba8;
            frame.width       = kSceneSize;
            frame.height      = kSceneSize;
            frame.frameIndex  = frameIndex;
            return frame;
        }

        // A presented frame; returns what the output shows.
        std::vector<std::byte> show(TextureHandle scene, std::uint64_t frameIndex,
            const OutputTarget& output)
        {
            CommandList list = device.beginFrame();
            REQUIRE(chain.recordScene(list, frameOf(scene, frameIndex)));
            REQUIRE(chain.recordOutput(list, output));
            chain.endFrame();
            REQUIRE(device.submit(list));
            return device.readTexture(output.texture, 0);
        }

        // An extra output of the kept scene, in a list of its own.
        std::vector<std::byte> capture(const OutputTarget& output)
        {
            CommandList list = device.beginFrame();
            REQUIRE(chain.recordOutput(list, output));
            REQUIRE(device.submit(list));
            return device.readTexture(output.texture, 0);
        }
    };

    // What record() shows of the first scene in a chain of its own.
    std::vector<std::byte> reference(Device& device, TextureHandle scene, std::uint64_t frameIndex,
        const OutputTarget& output, bool withVignette)
    {
        GrainChain single(device);
        if ( !withVignette )
        {
            single.vignette.setSettings(VignetteSettings{ 0.0f, 0.2f, 1.0f });
        }
        CommandList list = device.beginFrame();
        REQUIRE(single.chain.record(list, GrainChain::frameOf(scene, frameIndex), output));
        REQUIRE(device.submit(list));
        return device.readTexture(output.texture, 0);
    }

    TEST_CASE("An extra output in a later frame shows the kept scene's pixels (GPU)")
    {
        babylon::render::test::keepGpuDriverLoaded();
        babylon::log::CaptureSink sink;
        const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
        if ( device == nullptr )
        {
            babylon::render::test::noGpuDevice("no GPU device: " + joined(sink));
            return;
        }

        const TextureHandle scene  = makeScene(*device);
        const OutputTarget window  = makeOutput(*device, kSceneSize);
        const OutputTarget same    = makeOutput(*device, kSceneSize);
        const OutputTarget smaller = makeOutput(*device, 12);
        const OutputTarget larger  = makeOutput(*device, 48);
        const OutputTarget scratch = makeOutput(*device, kSceneSize);
        {
            GrainChain rig(*device);
            const std::vector<std::byte> shown = rig.show(scene, 5, window);
            REQUIRE(shown.size() == std::size_t{ kSceneSize } * kSceneSize * 4u);
            CHECK(shown == reference(*device, scene, 5, scratch, true));

            // The same size, again and again, with endFrame() calls and other sizes in between.
            CHECK(rig.capture(same) == shown);
            rig.chain.endFrame();
            CHECK(rig.capture(smaller)
                == reference(*device, scene, 5, makeOutput(*device, 12), true));
            rig.chain.endFrame();
            CHECK(rig.capture(larger)
                == reference(*device, scene, 5, makeOutput(*device, 48), true));
            CHECK(rig.capture(same) == shown);
            CHECK(rig.hdr.calls == 1);

            // An Ldr effect switched off shows in the next output, and only there.
            rig.vignette.setSettings(VignetteSettings{ 0.0f, 0.2f, 1.0f });
            const std::vector<std::byte> plain = rig.capture(same);
            CHECK(plain != shown);
            CHECK(plain == reference(*device, scene, 5, scratch, false));
            rig.vignette.setSettings(VignetteSettings{ 0.8f, 0.2f, 1.0f });
            CHECK(rig.capture(same) == shown);
            CHECK(rig.hdr.calls == 1);

            // The next scene replaces the kept one.
            const std::vector<std::byte> next = rig.show(scene, 6, window);
            CHECK(rig.hdr.calls == 2);
            CHECK(next != shown);
            CHECK(rig.capture(same) == next);
            CHECK(rig.hdr.calls == 2);
        }

        INFO("captured log: " << joined(sink));
        CHECK(sink.records().empty());
    }
}
