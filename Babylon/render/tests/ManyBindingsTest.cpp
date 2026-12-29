// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// More texture bindings in one submit than a backend's descriptor memory
// holds at once. D3D12 has heaps of 2048 samplers, and SDL has to go on to
// the next one between two draws without losing what the pass bound earlier.

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>
#include <babylon/shaders/babylon_render_tests.h>

#include <babylon/log/CaptureSink.h>

#include "../backends/sdl/tests/GpuRequirement.h"
#include "../backends/sdl/tests/KeepGpuDriverLoaded.h"
#include "ShaderDrawHelpers.h"

#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <variant>
#include <vector>

namespace
{
    using babylon::log::CaptureSink;
    using namespace babylon::render;
    using namespace babylon::render::test::shaderdraw;
    namespace shaders = babylon::render::test::shaders;

    // One texture per draw first: the 2048 samplers end exactly between two
    // draws. Then three per draw, so that the next 2048 end inside a draw's
    // group: 52 are taken when these draws start, and 1996 isn't a multiple
    // of three.
    constexpr std::uint32_t kOneTextureDraws = 2100;
    constexpr std::uint32_t kThreeTextureDraws = 800;
    constexpr std::uint32_t kDraws = kOneTextureDraws + kThreeTextureDraws;
    static_assert(kDraws <= kSize * kSize);

    // The colors of the four 1x1 textures. Draw i binds texture i % 4 and,
    // with three, the two after it.
    constexpr std::array<Rgba, 4> kTexels = { {
        { 20, 240, 40, 255 }, { 80, 180, 220, 255 }, { 140, 120, 160, 255 }, { 200, 60, 100, 255 },
    } };

    // Every draw covers one pixel, row by row, and changes its textures. The
    // storage buffer, whose element 1 halves green, is bound once.
    void drawPixels(Device& device, TextureHandle target)
    {
        std::array<TextureHandle, kTexels.size()> textures;
        for ( std::size_t i = 0; i < textures.size(); ++i )
        {
            textures[i] = device.createTexture(TextureDesc{ 1, 1, 1, TextureFormat::Rgba8,
                TextureUsage::Sampled });
            REQUIRE_FALSE(textures[i].isNull());
            std::vector<std::uint8_t> texel;
            for ( const int channel : kTexels[i] )
            {
                texel.push_back(static_cast<std::uint8_t>(channel));
            }
            REQUIRE(device.uploadTexture(textures[i], 0, bytesOf(texel)));
        }
        const SamplerHandle sampler = device.createSampler(SamplerDesc{});
        REQUIRE_FALSE(sampler.isNull());

        std::vector<TexturedVertex> pixels;
        for ( std::uint32_t i = 0; i < kDraws; ++i )
        {
            const float x = static_cast<float>(i % kSize) / 32.0f - 1.0f;
            const float y = 1.0f - static_cast<float>(i / kSize) / 32.0f;
            const float size = 1.0f / 32.0f;
            pixels.push_back({ x, y, 0.5f, 0.5f });
            pixels.push_back({ x + size, y, 0.5f, 0.5f });
            pixels.push_back({ x, y - size, 0.5f, 0.5f });
            pixels.push_back({ x + size, y - size, 0.5f, 0.5f });
        }
        const BufferHandle vertices = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(pixels.size() * sizeof(TexturedVertex)), BufferUsage::Vertex });
        REQUIRE(device.uploadBuffer(vertices, 0, bytesOf(pixels)));

        const std::vector<float> data = { 0.0f, 0.0f, 0.0f, 0.0f,   1.0f, 0.5f, 1.0f, 1.0f };
        const BufferHandle storage = device.createBuffer(BufferDesc{
            static_cast<std::uint32_t>(data.size() * sizeof(float)), BufferUsage::Storage });
        REQUIRE(device.uploadBuffer(storage, 0, bytesOf(data)));

        const PipelineHandle oneTexture = device.createPipeline(storagePipeline());
        REQUIRE_FALSE(oneTexture.isNull());
        PipelineDesc desc = storagePipeline();
        desc.fragmentShader = shaders::storage3Frag();
        const PipelineHandle threeTextures = device.createPipeline(desc);
        REQUIRE_FALSE(threeTextures.isNull());

        CommandList list = device.beginFrame();
        REQUIRE(list.beginPass(clearedPass(target)));
        list.bindVertexBuffer(0, vertices);
        list.bindStorageBuffer(ShaderStage::Fragment, 0, storage);
        for ( std::uint32_t i = 0; i < kDraws; ++i )
        {
            if ( i == 0 || i == kOneTextureDraws )
            {
                list.setPipeline(i == 0 ? oneTexture : threeTextures);
            }
            const std::uint32_t count = i < kOneTextureDraws ? 1 : 3;
            for ( std::uint32_t slot = 0; slot < count; ++slot )
            {
                list.bindTexture(ShaderStage::Fragment, slot, textures[(i + slot) % textures.size()],
                    sampler);
            }
            list.draw(4, i * 4);
        }
        REQUIRE(list.endPass());
        REQUIRE(device.submit(list));
    }

    Rgba expectedPixel(std::uint32_t x, std::uint32_t y)
    {
        const std::uint32_t i = y * kSize + x;
        if ( i >= kDraws )
        {
            return kBlack;
        }
        const std::uint32_t step = i < kOneTextureDraws ? 0 : 1;
        return Rgba{ kTexels[i % 4][0], kTexels[(i + step) % 4][1] / 2,
            kTexels[(i + 2 * step) % 4][2], 255 };
    }
}

TEST_CASE("Every draw keeps its bindings when a submit binds thousands of textures")
{
    SUBCASE("null")
    {
        CaptureSink sink;
        const std::unique_ptr<NullDevice> device = createNullDevice();
        drawPixels(*device, colorTarget(*device));
        INFO("captured log: " << joined(sink));
        CHECK(sink.records().empty());
        CHECK(std::ranges::count_if(device->recorded(), [](const RecordedCommand& command) {
            return std::holds_alternative<Draw>(command); }) == kDraws);
    }
    SUBCASE("sdl-gpu headless")
    {
        test::keepGpuDriverLoaded();
        CaptureSink sink;
        const std::unique_ptr<Device> device = createSdlGpuDevice(nullptr);
        if ( device == nullptr )
        {
            test::noGpuDevice("no GPU device: " + joined(sink));
            return;
        }
        MESSAGE("drawing on " << device->info().backend);
        const TextureHandle target = colorTarget(*device);
        drawPixels(*device, target);
        const Image image{ device->readTexture(target, 0) };
        INFO("captured log: " << joined(sink));
        CHECK(sink.records().empty());
        checkImage(image, expectedPixel, 1);
    }
}
