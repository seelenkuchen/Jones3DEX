// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/shadow/PointShadowMaps.h>
#include <babylon/shadow/ShadowMath.h>
#include <babylon/shadow/StaticCasterSet.h>

#include <babylon/render/Buffer.h>
#include <babylon/render/CommandList.h>
#include <babylon/render/Device.h>
#include <babylon/render/NullDevice.h>
#include <babylon/render/Pipeline.h>
#include <babylon/render/Sampler.h>
#include <babylon/render/Texture.h>

#include <babylon/log/CaptureSink.h>

#include <doctest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace
{
    using namespace babylon::render;
    using namespace babylon::shadow;

    constexpr std::uint32_t kFaceSize = 128;
    constexpr std::uint32_t kFaces = 6;

    std::vector<float> smallTriangle()
    {
        return { 10.0f, 10.0f, 10.0f, 11.0f, 10.0f, 10.0f, 10.0f, 11.0f, 10.0f };
    }

    template <typename T>
    std::vector<std::byte> bytesOf(const T& value)
    {
        const std::span<const std::byte> bytes = std::as_bytes(std::span(&value, 1));
        return std::vector<std::byte>(bytes.begin(), bytes.end());
    }

    std::vector<std::byte> bytesOf(const std::vector<float>& values)
    {
        const std::span<const std::byte> bytes = std::as_bytes(std::span(values));
        return std::vector<std::byte>(bytes.begin(), bytes.end());
    }

    PointLightShadowDesc lightAt(float x, float y, float z, float farRadius = 10.0f)
    {
        PointLightShadowDesc light;
        light.position[0] = x;
        light.position[1] = y;
        light.position[2] = z;
        light.farRadius = farRadius;
        return light;
    }

    std::vector<DepthAttachment> depthAttachments(const std::vector<RecordedCommand>& records)
    {
        std::vector<DepthAttachment> attachments;
        for ( const RecordedCommand& record : records )
        {
            if ( const auto* pBegin = std::get_if<BeginPass>(&record) )
            {
                REQUIRE(pBegin->desc.depthTarget.has_value());
                attachments.push_back(*pBegin->desc.depthTarget);
            }
        }
        return attachments;
    }

    struct RecordedDraw
    {
        BufferHandle buffer;
        std::vector<std::byte> uniforms;
        Draw draw;
    };

    std::vector<RecordedDraw> drawsOf(const std::vector<RecordedCommand>& records)
    {
        std::vector<RecordedDraw> draws;
        BufferHandle buffer;
        std::vector<std::byte> uniforms;
        for ( const RecordedCommand& record : records )
        {
            if ( const auto* pBound = std::get_if<BindVertexBuffer>(&record) )
            {
                buffer = pBound->buffer;
            }
            else if ( const auto* pUniforms = std::get_if<PushUniforms>(&record) )
            {
                uniforms = pUniforms->data;
            }
            else if ( const auto* pDraw = std::get_if<Draw>(&record) )
            {
                draws.push_back({ buffer, uniforms, *pDraw });
            }
        }
        return draws;
    }

    void checkMatrix(const Matrix4& actual, const Matrix4& expected)
    {
        for ( int index = 0; index < 16; ++index )
        {
            CHECK(actual.m[index] == doctest::Approx(expected.m[index]));
        }
    }

    Matrix4 faceTextureOf(PointFace face, const float lightPos[3], float nearPlane,
        float farPlane)
    {
        Matrix4 faceClip{};
        REQUIRE(pointFaceViewProj(face, lightPos, nearPlane, farPlane, &faceClip));
        return multiply(shadowClipToTexture(), faceClip);
    }
}

TEST_CASE("PointShadowMaps opens and closes")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);

    maps.close();
    CHECK_FALSE(maps.isOpen());
    CHECK_FALSE(maps.isValid());
    CHECK(maps.texture().isNull());
    CHECK(maps.compareSampler().isNull());
    CHECK(maps.faceSize() == 0);
    CHECK(maps.numSlots() == 0);

    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));
    CHECK(maps.isOpen());
    CHECK_FALSE(maps.isValid());
    CHECK_FALSE(maps.texture().isNull());
    CHECK_FALSE(maps.compareSampler().isNull());
    CHECK(maps.faceSize() == kFaceSize);

    const std::optional<SamplerDesc> sampler = device->samplerDesc(maps.compareSampler());
    REQUIRE(sampler.has_value());
    CHECK(sampler->minFilter == Filter::Linear);
    CHECK(sampler->magFilter == Filter::Linear);
    CHECK(sampler->addressU == AddressMode::ClampToEdge);
    CHECK(sampler->addressV == AddressMode::ClampToEdge);
    REQUIRE(sampler->compare.has_value());
    CHECK(*sampler->compare == CompareOp::LessOrEqual);

    maps.close();
    CHECK_FALSE(maps.isOpen());
    CHECK(maps.texture().isNull());
    maps.close();

    const PipelineCreated* pipeline = nullptr;
    for ( const RecordedCommand& record : device->recorded() )
    {
        if ( const auto* pCreated = std::get_if<PipelineCreated>(&record) )
        {
            pipeline = pCreated;
        }
    }
    REQUIRE(pipeline != nullptr);
    CHECK(pipeline->desc.colorTargets.empty());
    REQUIRE(pipeline->desc.depthFormat.has_value());
    CHECK(*pipeline->desc.depthFormat == TextureFormat::D32F);
    CHECK(pipeline->desc.depth.testEnabled);
    CHECK(pipeline->desc.depth.writeEnabled);
    CHECK(pipeline->desc.depth.compare == CompareOp::LessOrEqual);
    CHECK(pipeline->desc.cull == CullMode::None);
    REQUIRE(pipeline->desc.vertexLayout.bufferStrides.size() == 1);
    CHECK(pipeline->desc.vertexLayout.bufferStrides[0] == 3 * sizeof(float));
}

TEST_CASE("open rejects a description out of range")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float infinity = std::numeric_limits<float>::infinity();

    const auto rejects = [&](PointShadowMapsDesc desc) {
        PointShadowMaps maps(*device);
        CHECK_FALSE(maps.open(desc));
        CHECK_FALSE(maps.isOpen());
        CHECK(maps.texture().isNull());
    };

    PointShadowMapsDesc desc;
    desc.faceSize = 32;
    rejects(desc);
    desc.faceSize = 4096;
    rejects(desc);
    desc.faceSize = kFaceSize;
    desc.nearPlane = 0.0f;
    rejects(desc);
    desc.nearPlane = -1.0f;
    rejects(desc);
    desc.nearPlane = nan;
    rejects(desc);
    desc.nearPlane = 0.005f;
    desc.depthBiasConstant = nan;
    rejects(desc);
    desc.depthBiasConstant = 1.0f;
    desc.depthBiasSlope = infinity;
    rejects(desc);
}

TEST_CASE("record fails when closed and inside a pass")
{
    PointLightShadowDesc light = lightAt(0.0f, 0.0f, 0.0f);
    const std::array<PointLightShadowDesc, 1> lights{ light };
    const std::vector<float> vertices = smallTriangle();
    const CasterBatch batch{ vertices.data(), vertices.size() / 3 };
    const std::array<CasterBatch, 1> casters{ batch };

    {
        const std::unique_ptr<NullDevice> device = createNullDevice();
        PointShadowMaps maps(*device);
        CommandList list = device->beginFrame();
        CHECK_FALSE(maps.record(list, std::span<const PointLightShadowDesc>(lights),
            std::span<const CasterBatch>(casters)));
        CHECK(list.commands().empty());
    }

    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    const TextureHandle target = device->createTexture(TextureDesc{ 8, 8, 1,
        TextureFormat::Rgba8, TextureUsage::ColorTarget });
    REQUIRE_FALSE(target.isNull());
    CommandList list = device->beginFrame();
    PassDesc pass;
    pass.colorTargets = { ColorAttachment{ target, 0, LoadOp::Clear, StoreOp::Store,
        ClearColor{ 0.0f, 0.0f, 0.0f, 1.0f } } };
    REQUIRE(list.beginPass(pass));

    CHECK_FALSE(maps.record(list, std::span<const PointLightShadowDesc>(lights),
        std::span<const CasterBatch>(casters)));
    CHECK(list.commands().size() == 1);
    CHECK_FALSE(maps.isValid());
    REQUIRE(list.endPass());
    device->destroyTexture(target);
}

TEST_CASE("record rejects a bad light count or light values")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    const auto rejects = [&](std::span<const PointLightShadowDesc> lights) {
        CommandList list = device->beginFrame();
        CHECK_FALSE(maps.record(list, lights, {}));
        CHECK(list.commands().empty());
        CHECK_FALSE(maps.isValid());
    };

    rejects({});

    const std::array<PointLightShadowDesc, 5> tooMany{ lightAt(0, 0, 0), lightAt(1, 0, 0),
        lightAt(0, 1, 0), lightAt(0, 0, 1), lightAt(1, 1, 1) };
    rejects(std::span<const PointLightShadowDesc>(tooMany));

    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float infinity = std::numeric_limits<float>::infinity();
    const float nearPlane = desc.nearPlane;

    const auto rejectsLight = [&](PointLightShadowDesc light) {
        const std::array<PointLightShadowDesc, 1> lights{ light };
        rejects(std::span<const PointLightShadowDesc>(lights));
    };

    PointLightShadowDesc light = lightAt(0, 0, 0);
    light.position[0] = nan;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.position[2] = infinity;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.farRadius = nearPlane;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.farRadius = nearPlane * 0.5f;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.farRadius = nan;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.ignoreRadius = -0.1f;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.ignoreRadius = light.farRadius;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.ignoreRadius = light.farRadius + 1.0f;
    rejectsLight(light);
    light = lightAt(0, 0, 0);
    light.ignoreRadius = nan;
    rejectsLight(light);
}

TEST_CASE("record rejects a fit-only or malformed batch without recording")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    PointLightShadowDesc light = lightAt(0, 0, 0);
    const std::array<PointLightShadowDesc, 1> lights{ light };
    const std::vector<float> vertices = smallTriangle();

    const auto rejects = [&](std::span<const CasterBatch> casters) {
        CommandList list = device->beginFrame();
        CHECK_FALSE(maps.record(list, std::span<const PointLightShadowDesc>(lights), casters));
        CHECK(list.commands().empty());
        CHECK_FALSE(maps.isValid());
    };

    CasterBatch fitOnly{ vertices.data(), vertices.size() / 3 };
    fitOnly.fitOnly = true;
    rejects(std::span<const CasterBatch>(&fitOnly, 1));

    CasterBatch noPositions{ nullptr, vertices.size() / 3 };
    rejects(std::span<const CasterBatch>(&noPositions, 1));

    StaticCasterSet set(*device);
    REQUIRE(set.upload(vertices));
    CasterBatch staticWithPositions;
    staticWithPositions.pStatic = &set;
    staticWithPositions.pPositions = vertices.data();
    staticWithPositions.numVertices = vertices.size() / 3;
    rejects(std::span<const CasterBatch>(&staticWithPositions, 1));

    CasterBatch staticFitOnly;
    staticFitOnly.pStatic = &set;
    staticFitOnly.fitOnly = true;
    rejects(std::span<const CasterBatch>(&staticFitOnly, 1));
}

TEST_CASE("record clears six faces per light on the right layers")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    const auto recordLights = [&](std::span<const PointLightShadowDesc> lights) {
        device->clearRecorded();
        CommandList list = device->beginFrame();
        REQUIRE(maps.record(list, lights, {}));
        REQUIRE(device->submit(list));
        CHECK(maps.isValid());
        return depthAttachments(device->recorded());
    };

    const std::array<PointLightShadowDesc, 1> one{ lightAt(1.0f, 2.0f, 3.0f) };
    const std::vector<DepthAttachment> oneAttachments
        = recordLights(std::span<const PointLightShadowDesc>(one));
    REQUIRE(oneAttachments.size() == kFaces);
    for ( std::uint32_t face = 0; face < kFaces; ++face )
    {
        CHECK(oneAttachments[face].target == maps.texture());
        CHECK(oneAttachments[face].layer == face);
        CHECK(oneAttachments[face].load == LoadOp::Clear);
        CHECK(oneAttachments[face].store == StoreOp::Store);
        CHECK(oneAttachments[face].clearDepth == doctest::Approx(1.0f));
    }
    CHECK(maps.numSlots() == 1);

    const std::array<PointLightShadowDesc, 4> four{ lightAt(1, 0, 0), lightAt(-1, 0, 0),
        lightAt(0, 1, 0, 20.0f), lightAt(0, 0, 1, 30.0f) };
    const std::vector<DepthAttachment> fourAttachments
        = recordLights(std::span<const PointLightShadowDesc>(four));
    REQUIRE(fourAttachments.size() == 4 * kFaces);
    for ( std::uint32_t layer = 0; layer < 4 * kFaces; ++layer )
    {
        CHECK(fourAttachments[layer].target == maps.texture());
        CHECK(fourAttachments[layer].layer == layer);
        CHECK(fourAttachments[layer].load == LoadOp::Clear);
        CHECK(fourAttachments[layer].store == StoreOp::Store);
        CHECK(fourAttachments[layer].clearDepth == doctest::Approx(1.0f));
    }
    CHECK(maps.numSlots() == 4);
}

TEST_CASE("uniforms describe only the lights of the last successful record")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    PointShadowUniforms output{};
    CHECK_FALSE(maps.uniforms(&output));

    const std::array<PointLightShadowDesc, 2> lights{ lightAt(1.0f, 2.0f, 3.0f, 10.0f),
        lightAt(-4.0f, 5.0f, -6.0f, 20.0f) };
    CommandList list = device->beginFrame();
    REQUIRE(maps.record(list, std::span<const PointLightShadowDesc>(lights), {}));
    REQUIRE(device->submit(list));

    REQUIRE(maps.uniforms(&output));
    CHECK(output.params[0] == doctest::Approx(1.0f / static_cast<float>(kFaceSize)));
    CHECK(output.params[1] == doctest::Approx(2.0f));
    CHECK(output.params[2] == 0.0f);
    CHECK(output.params[3] == 0.0f);

    for ( std::size_t slot = 0; slot < 2; ++slot )
    {
        CHECK(output.lightPositionFar[slot][0] == doctest::Approx(lights[slot].position[0]));
        CHECK(output.lightPositionFar[slot][1] == doctest::Approx(lights[slot].position[1]));
        CHECK(output.lightPositionFar[slot][2] == doctest::Approx(lights[slot].position[2]));
        CHECK(output.lightPositionFar[slot][3] == doctest::Approx(lights[slot].farRadius));
    }
    for ( std::size_t slot = 2; slot < kMaxPointShadowLights; ++slot )
    {
        for ( int component = 0; component < 4; ++component )
        {
            CHECK(output.lightPositionFar[slot][component] == 0.0f);
        }
    }

    const Matrix4 identityMatrix = identity();
    checkMatrix(output.viewToFaceAxes, identityMatrix);
    for ( std::size_t slot = 0; slot < 2; ++slot )
    {
        for ( int face = 0; face < 6; ++face )
        {
            const Matrix4 expected = faceTextureOf(static_cast<PointFace>(face),
                lights[slot].position, desc.nearPlane, lights[slot].farRadius);
            checkMatrix(output.viewToFaceTexture[slot * kFaces + static_cast<std::size_t>(face)],
                expected);
        }
    }
    for ( std::size_t layer = 2 * kFaces; layer < kPointShadowLayers; ++layer )
    {
        const Matrix4 zero{};
        checkMatrix(output.viewToFaceTexture[layer], zero);
    }
}

TEST_CASE("setViewToWorld rotates the face axes and offsets the light")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    Matrix4 viewToWorld = identity();
    viewToWorld.m[0]  = 0.0f;
    viewToWorld.m[1]  = -1.0f;
    viewToWorld.m[4]  = 1.0f;
    viewToWorld.m[5]  = 0.0f;
    viewToWorld.m[3]  = 2.0f;
    viewToWorld.m[7]  = -3.0f;
    viewToWorld.m[11] = 5.0f;
    maps.setViewToWorld(viewToWorld);

    const std::array<PointLightShadowDesc, 1> lights{ lightAt(1.0f, 2.0f, 3.0f) };
    CommandList list = device->beginFrame();
    REQUIRE(maps.record(list, std::span<const PointLightShadowDesc>(lights), {}));
    REQUIRE(device->submit(list));

    PointShadowUniforms output{};
    REQUIRE(maps.uniforms(&output));
    Matrix4 expectedAxes = viewToWorld;
    expectedAxes.m[3]  = 0.0f;
    expectedAxes.m[7]  = 0.0f;
    expectedAxes.m[11] = 0.0f;
    checkMatrix(output.viewToFaceAxes, expectedAxes);

    float lightWorld[4];
    transformPoint(viewToWorld, lights[0].position, lightWorld);
    for ( int face = 0; face < 6; ++face )
    {
        Matrix4 faceClip{};
        REQUIRE(pointFaceViewProj(static_cast<PointFace>(face), lightWorld, desc.nearPlane,
            lights[0].farRadius, &faceClip));
        const Matrix4 expected = multiply(shadowClipToTexture(),
            multiply(faceClip, viewToWorld));
        checkMatrix(output.viewToFaceTexture[static_cast<std::size_t>(face)], expected);
    }

    maps.clearViewToWorld();
    CommandList second = device->beginFrame();
    REQUIRE(maps.record(second, std::span<const PointLightShadowDesc>(lights), {}));
    REQUIRE(device->submit(second));
    REQUIRE(maps.uniforms(&output));
    checkMatrix(output.viewToFaceAxes, identity());
}

TEST_CASE("a frame with no casters still clears every face")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    const std::array<PointLightShadowDesc, 2> lights{ lightAt(0, 0, 0), lightAt(5, 5, 5) };
    device->clearRecorded();
    CommandList list = device->beginFrame();
    REQUIRE(maps.record(list, std::span<const PointLightShadowDesc>(lights), {}));
    REQUIRE(device->submit(list));

    CHECK(maps.isValid());
    CHECK(maps.numSlots() == 2);
    CHECK(depthAttachments(device->recorded()).size() == 2 * kFaces);
    CHECK(drawsOf(device->recorded()).empty());
    for ( const RecordedCommand& record : device->recorded() )
    {
        CHECK(std::get_if<UpdateBuffer>(&record) == nullptr);
    }
}

TEST_CASE("record uploads the shared and extra casters once and draws them per face")
{
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    const std::vector<float> sharedVertices = smallTriangle();
    const std::vector<float> extraVertices = { 1.0f, 2.0f, 3.0f, 4.0f, 2.0f, 3.0f, 1.0f, 5.0f,
        3.0f };
    const CasterBatch shared{ sharedVertices.data(), sharedVertices.size() / 3 };
    const std::array<CasterBatch, 1> sharedBatches{ shared };

    StaticCasterSet set(*device);
    const std::vector<float> staticVertices = { -1.0f, 0.0f, -1.0f, 1.0f, 0.0f, -1.0f, 0.0f,
        1.0f, 1.0f };
    REQUIRE(set.upload(staticVertices));
    CasterBatch staticBatch;
    staticBatch.pStatic = &set;

    PointLightShadowDesc light = lightAt(0, 0, 0);
    const std::array<CasterBatch, 2> extraBatches{ CasterBatch{ extraVertices.data(),
        extraVertices.size() / 3 }, staticBatch };
    light.extraCasters = std::span<const CasterBatch>(extraBatches);
    const std::array<PointLightShadowDesc, 1> lights{ light };

    device->clearRecorded();
    CommandList list = device->beginFrame();
    REQUIRE(maps.record(list, std::span<const PointLightShadowDesc>(lights),
        std::span<const CasterBatch>(sharedBatches)));
    REQUIRE(device->submit(list));
    CHECK(maps.isValid());

    std::vector<float> combined = sharedVertices;
    combined.insert(combined.end(), extraVertices.begin(), extraVertices.end());
    std::size_t updates = 0;
    for ( const RecordedCommand& record : device->recorded() )
    {
        if ( const auto* pUpdate = std::get_if<UpdateBuffer>(&record) )
        {
            ++updates;
            CHECK(pUpdate->offset == 0);
            CHECK(pUpdate->data == bytesOf(combined));
        }
    }
    CHECK(updates == 1);

    const std::vector<RecordedDraw> draws = drawsOf(device->recorded());
    REQUIRE(draws.size() == kFaces * 3);
    for ( std::uint32_t face = 0; face < kFaces; ++face )
    {
        const std::size_t base = face * 3;
        CHECK(draws[base + 0].buffer != set.buffer());
        CHECK(draws[base + 0].draw.vertexCount == sharedVertices.size() / 3);
        CHECK(draws[base + 0].draw.firstVertex == 0);
        CHECK(draws[base + 1].buffer != set.buffer());
        CHECK(draws[base + 1].draw.vertexCount == extraVertices.size() / 3);
        CHECK(draws[base + 1].draw.firstVertex == sharedVertices.size() / 3);
        CHECK(draws[base + 2].buffer == set.buffer());
        CHECK(draws[base + 2].draw.vertexCount == staticVertices.size() / 3);
        CHECK(draws[base + 2].draw.firstVertex == 0);
        for ( int draw = 0; draw < 3; ++draw )
        {
            CHECK(draws[base + static_cast<std::size_t>(draw)].uniforms.size() == 144);
        }
    }
}

TEST_CASE("failures warn once and isValid follows the last record")
{
    babylon::log::CaptureSink sink;
    const std::unique_ptr<NullDevice> device = createNullDevice();
    PointShadowMaps maps(*device);
    PointShadowMapsDesc desc;
    desc.faceSize = kFaceSize;
    REQUIRE(maps.open(desc));

    sink.clear();
    CommandList first = device->beginFrame();
    CHECK_FALSE(maps.record(first, {}, {}));
    CommandList second = device->beginFrame();
    CHECK_FALSE(maps.record(second, {}, {}));
    CHECK(sink.records().size() == 1);
    CHECK_FALSE(maps.isValid());

    const std::array<PointLightShadowDesc, 1> lights{ lightAt(0, 0, 0) };
    CommandList third = device->beginFrame();
    REQUIRE(maps.record(third, std::span<const PointLightShadowDesc>(lights), {}));
    CHECK(maps.isValid());
    CHECK(maps.numSlots() == 1);

    const float nan = std::numeric_limits<float>::quiet_NaN();
    PointLightShadowDesc bad = lightAt(0, 0, 0);
    bad.position[0] = nan;
    const std::array<PointLightShadowDesc, 1> badLights{ bad };
    CommandList fourth = device->beginFrame();
    CHECK_FALSE(maps.record(fourth, std::span<const PointLightShadowDesc>(badLights), {}));
    CHECK_FALSE(maps.isValid());
    CHECK(maps.numSlots() == 0);

    maps.close();
    CHECK_FALSE(maps.isValid());
    CHECK(maps.numSlots() == 0);
    CHECK(maps.texture().isNull());
}
