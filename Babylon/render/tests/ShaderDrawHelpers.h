// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// The vertices, pipelines, targets and image checks shared by the tests that
// draw with the shaders in tests/shaders/.
//
// Coordinates: clip space x and y in -1..1 with +y up, so pixel column
// (x + 1) * 32 and row (1 - y) * 32. Quads have their edges on pixel
// boundaries, never through a pixel center, so their coverage is exact on
// every rasterizer; for the triangle only pixels well inside or outside are
// compared.

#pragma once

#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/Handle.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Texture.h>
#include <babylon/shaders/babylon_render_tests.h>

#include <babylon/log/CaptureSink.h>

#include <doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <span>
#include <string>
#include <vector>

namespace babylon::render::test::shaderdraw
{

    using babylon::log::CaptureSink;

    inline constexpr std::uint32_t kSize = 64;

    using Rgba = std::array<int, 4>;
    inline constexpr Rgba kBlack{ 0, 0, 0, 255 };
    inline constexpr Rgba kWhite{ 255, 255, 255, 255 };
    inline constexpr Rgba kRed{ 255, 0, 0, 255 };
    inline constexpr Rgba kGreen{ 0, 255, 0, 255 };
    inline constexpr Rgba kBlue{ 0, 0, 255, 255 };

    inline std::string joined(const CaptureSink& sink)
    {
        std::string text;
        for ( const auto& record : sink.records() )
        {
            text += text.empty() ? "" : "; ";
            text += record.message;
        }
        return text;
    }

    template <typename T>
    std::vector<std::byte> bytesOf(const std::vector<T>& values)
    {
        const std::span<const std::byte> bytes = std::as_bytes(std::span(values));
        return std::vector<std::byte>(bytes.begin(), bytes.end());
    }

    // The color vertex of color.vert.hlsl: position (location 0) and color
    // (location 1, UByte4Norm).
    struct ColorVertex
    {
        float x;
        float y;
        float z;
        std::uint8_t color[4];
    };
    static_assert(sizeof(ColorVertex) == 16);

    // The vertex of textured.vert.hlsl: position (location 0) and uv
    // (location 1).
    struct TexturedVertex
    {
        float x;
        float y;
        float u;
        float v;
    };
    static_assert(sizeof(TexturedVertex) == 16);

    inline ColorVertex colorVertex(float x, float y, float z, const Rgba& color)
    {
        return ColorVertex{ x, y, z, { static_cast<std::uint8_t>(color[0]),
            static_cast<std::uint8_t>(color[1]), static_cast<std::uint8_t>(color[2]),
            static_cast<std::uint8_t>(color[3]) } };
    }

    // Two triangles covering x0..x1, y0..y1 in clip space, at depth z.
    inline void appendQuad(std::vector<ColorVertex>& vertices, float x0, float y0, float x1, float y1,
        float z, const Rgba& color)
    {
        for ( const auto& [x, y] : { std::array{ x0, y1 }, std::array{ x1, y1 },
            std::array{ x0, y0 }, std::array{ x0, y0 }, std::array{ x1, y1 },
            std::array{ x1, y0 } } )
        {
            vertices.push_back(colorVertex(x, y, z, color));
        }
    }

    inline PipelineDesc colorPipeline(bool depthTest)
    {
        PipelineDesc desc;
        desc.vertexShader = shaders::colorVert();
        desc.fragmentShader = shaders::colorFrag();
        desc.vertexLayout.bufferStrides = { sizeof(ColorVertex) };
        desc.vertexLayout.attributes = {
            VertexAttribute{ 0, 0, VertexFormat::Float3, 0 },
            VertexAttribute{ 1, 0, VertexFormat::UByte4Norm, 12 },
        };
        desc.colorTargets = { ColorTargetDesc{ TextureFormat::Rgba8, {} } };
        if ( depthTest )
        {
            desc.depthFormat = TextureFormat::D32F;
            desc.depth = DepthState{ true, true, CompareOp::Less };
        }
        return desc;
    }

    inline PipelineDesc texturedPipeline()
    {
        PipelineDesc desc;
        desc.vertexShader = shaders::texturedVert();
        desc.fragmentShader = shaders::texturedFrag();
        desc.vertexLayout.bufferStrides = { sizeof(TexturedVertex) };
        desc.vertexLayout.attributes = {
            VertexAttribute{ 0, 0, VertexFormat::Float2, 0 },
            VertexAttribute{ 1, 0, VertexFormat::Float2, 8 },
        };
        desc.colorTargets = { ColorTargetDesc{ TextureFormat::Rgba8, {} } };
        return desc;
    }

    // texturedPipeline() with storage.frag.hlsl (the texture times element 1
    // of the storage buffer in fragment storage slot 0), as a strip.
    inline PipelineDesc storagePipeline()
    {
        PipelineDesc desc = texturedPipeline();
        desc.fragmentShader = shaders::storageFrag();
        desc.primitive = PrimitiveType::TriangleStrip;
        return desc;
    }

    inline PassDesc clearedPass(TextureHandle color, TextureHandle depth = {})
    {
        PassDesc pass;
        pass.colorTargets = { ColorAttachment{ color, 0, LoadOp::Clear, StoreOp::Store,
            ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f } } };
        if ( !depth.isNull() )
        {
            pass.depthTarget = DepthAttachment{ depth, LoadOp::Clear, StoreOp::DontCare, 1.0f, 0 };
        }
        return pass;
    }

    inline TextureHandle colorTarget(Device& device)
    {
        const TextureHandle target = device.createTexture(TextureDesc{ kSize, kSize, 1,
            TextureFormat::Rgba8, TextureUsage::ColorTarget });
        REQUIRE_FALSE(target.isNull());
        return target;
    }

    // What a scene leaves for the checks: the target it drew to, the
    // pipeline descs it created in order, the commands it submitted.
    struct Drawn
    {
        TextureHandle target;
        TextureHandle second;   // the second color target, if the scene has one
        std::vector<PipelineHandle> pipelines;
        std::vector<PipelineDesc> pipelineDescs;
        std::vector<Command> commands;
        std::uint64_t frame = 0;
    };

    inline PipelineHandle createPipeline(Device& device, Drawn& drawn, const PipelineDesc& desc)
    {
        const PipelineHandle pipeline = device.createPipeline(desc);
        REQUIRE_FALSE(pipeline.isNull());
        drawn.pipelines.push_back(pipeline);
        drawn.pipelineDescs.push_back(desc);
        return pipeline;
    }

    inline void submit(Device& device, CommandList& list, Drawn& drawn, std::uint64_t frame)
    {
        drawn.commands = list.commands();
        drawn.frame = frame;
        REQUIRE(device.submit(list));
    }

    struct Image
    {
        std::vector<std::byte> bytes;

        Rgba at(std::uint32_t x, std::uint32_t y) const
        {
            const std::size_t i = (std::size_t{ y } * kSize + x) * 4;
            return Rgba{ std::to_integer<int>(bytes[i]), std::to_integer<int>(bytes[i + 1]),
                std::to_integer<int>(bytes[i + 2]), std::to_integer<int>(bytes[i + 3]) };
        }
    };

    inline bool within(const Rgba& a, const Rgba& b, int tolerance)
    {
        for ( std::size_t i = 0; i < a.size(); ++i )
        {
            if ( std::abs(a[i] - b[i]) > tolerance )
            {
                return false;
            }
        }
        return true;
    }

    inline std::string text(const Rgba& c)
    {
        return "(" + std::to_string(c[0]) + ", " + std::to_string(c[1]) + ", "
            + std::to_string(c[2]) + ", " + std::to_string(c[3]) + ")";
    }

    // Compares every pixel with expected(x, y); reports the first few that
    // differ by more than tolerance and how many do.
    inline void checkImage(const Image& image, const std::function<Rgba(std::uint32_t, std::uint32_t)>& expected,
        int tolerance)
    {
        REQUIRE(image.bytes.size() == std::size_t{ kSize } * kSize * 4);
        int wrong = 0;
        std::string first;
        for ( std::uint32_t y = 0; y < kSize; ++y )
        {
            for ( std::uint32_t x = 0; x < kSize; ++x )
            {
                const Rgba want = expected(x, y);
                const Rgba got = image.at(x, y);
                if ( !within(got, want, tolerance) )
                {
                    if ( wrong < 4 )
                    {
                        first += " (" + std::to_string(x) + ", " + std::to_string(y) + "): "
                            + text(got) + " instead of " + text(want) + ";";
                    }
                    ++wrong;
                }
            }
        }
        INFO("first differing pixels:" << first);
        CHECK(wrong == 0);
    }

}
