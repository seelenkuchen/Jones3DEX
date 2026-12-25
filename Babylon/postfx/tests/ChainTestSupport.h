// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Shared by the tests of the chain's two parts on the Null device.

#pragma once

#include <babylon/postfx/Chain.h>
#include <babylon/postfx/Effect.h>
#include <babylon/postfx/FrameInputs.h>
#include <babylon/postfx/Resources.h>
#include <babylon/postfx/TargetPool.h>

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Texture.h>

#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace babylon::postfx::test
{

    // Records one pass on its output with its input bound, after one pass on each scratch target
    // it asks the pool for. Counts its calls and remembers what it was given.
    class ProbeEffect final : public Effect
    {
    public:
        ProbeEffect(std::string_view name, Stage stage)
            : m_name(name)
            , m_stage(stage)
        {
        }

        // Settings, changed by the test between calls.
        bool isActive = true;
        bool fails = false;
        Needs wants;
        int scratchCount = 0;
        render::TextureFormat scratchFormat = render::TextureFormat::Rgba16F;

        // What the last calls saw.
        int calls = 0;
        FrameInputs frame;
        render::TextureHandle input;
        std::vector<render::TextureHandle> scratch;  // of the last call
        TargetPool* pTargets = nullptr;

        std::string_view name() const override { return m_name; }
        Stage stage() const override { return m_stage; }
        Needs needs() const override { return wants; }
        bool active() const override { return isActive; }
        void releaseResources() override {}

    private:
        static bool recordPass(PassContext& ctx, render::TextureHandle target)
        {
            render::PassDesc pass;
            render::ColorAttachment attachment;
            attachment.target = target;
            attachment.load   = render::LoadOp::DontCare;
            pass.colorTargets.push_back(attachment);
            if ( !ctx.list.beginPass(pass) )
            {
                return false;
            }
            ctx.list.bindTexture(render::ShaderStage::Fragment, 0, ctx.input,
                ctx.resources.nearestClamp());
            return ctx.list.endPass();
        }

        bool doRecord(PassContext& ctx) override
        {
            ++calls;
            frame    = ctx.frame;
            input    = ctx.input;
            pTargets = &ctx.targets;
            scratch.clear();
            for ( int index = 0; index < scratchCount; ++index )
            {
                scratch.push_back(ctx.targets.acquire(ctx.outputWidth, ctx.outputHeight,
                    scratchFormat));
                if ( scratch.back().isNull() || !recordPass(ctx, scratch.back()) )
                {
                    return false;
                }
            }
            return !fails && recordPass(ctx, ctx.output);
        }

        std::string_view m_name;
        Stage m_stage;
    };

    struct PassInfo
    {
        render::TextureHandle target;
        render::TextureHandle input;  // the last texture bound in the pass
    };

    // The passes the device executed since clearRecorded(), in order.
    inline std::vector<PassInfo> executedPasses(const render::NullDevice& device)
    {
        std::vector<PassInfo> passes;
        for ( const render::RecordedCommand& command : device.recorded() )
        {
            if ( const auto* pBegin = std::get_if<render::BeginPass>(&command) )
            {
                passes.push_back(PassInfo{ pBegin->desc.colorTargets.front().target, {} });
            }
            else if ( const auto* pBind = std::get_if<render::BindTexture>(&command) )
            {
                passes.back().input = pBind->texture;
            }
        }
        return passes;
    }

    inline std::string lastRunText(const Chain& chain)
    {
        std::string text;
        for ( const std::string_view name : chain.lastRun() )
        {
            text += text.empty() ? "" : " ";
            text += name;
        }
        return text;
    }

    // A Null device with an open chain and the textures a caller would own.
    struct ChainRig
    {
        render::NullDevice device;
        Chain chain{ device };

        ChainRig() { REQUIRE(chain.open()); }

        FrameInputs makeFrame(std::uint32_t size,
            render::TextureFormat format = render::TextureFormat::Rgba16F)
        {
            FrameInputs frame;
            frame.color       = device.createTexture(render::TextureDesc{ size, size, 1, format,
                render::TextureUsage::Sampled | render::TextureUsage::ColorTarget });
            frame.colorFormat = format;
            frame.width       = size;
            frame.height      = size;
            REQUIRE_FALSE(frame.color.isNull());
            return frame;
        }

        OutputTarget makeOutput(std::uint32_t size,
            render::TextureFormat format = render::TextureFormat::Rgba8)
        {
            OutputTarget output;
            output.texture = device.createTexture(render::TextureDesc{ size, size, 1, format,
                render::TextureUsage::ColorTarget });
            output.format  = format;
            output.width   = size;
            output.height  = size;
            REQUIRE_FALSE(output.texture.isNull());
            return output;
        }

        // Records with recordParts(list), submits, and returns what the device executed.
        template <class RecordParts>
        std::vector<PassInfo> run(RecordParts recordParts)
        {
            device.clearRecorded();
            render::CommandList list = device.beginFrame();
            recordParts(list);
            REQUIRE(device.submit(list));
            return executedPasses(device);
        }

        // One frame shown in output: scene, output, endFrame().
        std::vector<PassInfo> showFrame(const FrameInputs& frame, const OutputTarget& output)
        {
            return run([&](render::CommandList& list)
            {
                REQUIRE(chain.recordScene(list, frame));
                REQUIRE(chain.recordOutput(list, output));
                chain.endFrame();
            });
        }

        // One extra output of the kept scene, in a list of its own.
        std::vector<PassInfo> showAgain(const OutputTarget& output)
        {
            return run([&](render::CommandList& list)
            {
                REQUIRE(chain.recordOutput(list, output));
            });
        }
    };

}
