// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/shadow/ShadowMath.h>

#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

namespace
{
    using namespace babylon::shadow;

    struct FaceBasis
    {
        PointFace face;
        float forward[3];
        float up[3];
        float right[3];
    };

    // The fixed cube-face bases, in PointFace order.
    const FaceBasis kFaces[6] = {
        { PointFace::PositiveX, { 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f },
            { 0.0f, 0.0f, -1.0f } },
        { PointFace::NegativeX, { -1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f } },
        { PointFace::PositiveY, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f },
            { 1.0f, 0.0f, 0.0f } },
        { PointFace::NegativeY, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f },
            { 1.0f, 0.0f, 0.0f } },
        { PointFace::PositiveZ, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f },
            { 1.0f, 0.0f, 0.0f } },
        { PointFace::NegativeZ, { 0.0f, 0.0f, -1.0f }, { 0.0f, -1.0f, 0.0f },
            { -1.0f, 0.0f, 0.0f } },
    };

    float dot3(const float a[3], const float b[3])
    {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    }

    bool sameMatrix(const Matrix4& a, const Matrix4& b)
    {
        for ( int index = 0; index < 16; ++index )
        {
            if ( a.m[index] != b.m[index] )
            {
                return false;
            }
        }
        return true;
    }
}

TEST_CASE("pointFaceOf picks the major axis and its sign")
{
    PointFace face = PointFace::NegativeZ;
    const float positiveX[3] = { 1.0f, 0.0f, 0.0f };
    const float negativeX[3] = { -1.0f, 0.0f, 0.0f };
    const float positiveY[3] = { 0.0f, 1.0f, 0.0f };
    const float negativeY[3] = { 0.0f, -1.0f, 0.0f };
    const float positiveZ[3] = { 0.0f, 0.0f, 1.0f };
    const float negativeZ[3] = { 0.0f, 0.0f, -1.0f };

    REQUIRE(pointFaceOf(positiveX, &face));
    CHECK(face == PointFace::PositiveX);
    REQUIRE(pointFaceOf(negativeX, &face));
    CHECK(face == PointFace::NegativeX);
    REQUIRE(pointFaceOf(positiveY, &face));
    CHECK(face == PointFace::PositiveY);
    REQUIRE(pointFaceOf(negativeY, &face));
    CHECK(face == PointFace::NegativeY);
    REQUIRE(pointFaceOf(positiveZ, &face));
    CHECK(face == PointFace::PositiveZ);
    REQUIRE(pointFaceOf(negativeZ, &face));
    CHECK(face == PointFace::NegativeZ);

    // Ties favor X, then Y.
    const float tieXY[3] = { 1.0f, 1.0f, 0.0f };
    REQUIRE(pointFaceOf(tieXY, &face));
    CHECK(face == PointFace::PositiveX);
    const float tieYZ[3] = { 0.0f, -1.0f, 1.0f };
    REQUIRE(pointFaceOf(tieYZ, &face));
    CHECK(face == PointFace::NegativeY);
    const float tieXZ[3] = { -1.0f, 0.0f, 1.0f };
    REQUIRE(pointFaceOf(tieXZ, &face));
    CHECK(face == PointFace::NegativeX);
    const float tieXYZ[3] = { 1.0f, -1.0f, 1.0f };
    REQUIRE(pointFaceOf(tieXYZ, &face));
    CHECK(face == PointFace::PositiveX);
}

TEST_CASE("pointFaceOf rejects a zero or non-finite direction")
{
    const float zero[3] = { 0.0f, 0.0f, 0.0f };
    const float nanDirection[3] = { std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f };
    const float infiniteDirection[3] = { 0.0f, std::numeric_limits<float>::infinity(), 0.0f };
    const float direction[3] = { 1.0f, 0.0f, 0.0f };
    const PointFace untouched = PointFace::NegativeZ;
    PointFace face = untouched;

    CHECK_FALSE(pointFaceOf(zero, &face));
    CHECK(face == untouched);
    CHECK_FALSE(pointFaceOf(nanDirection, &face));
    CHECK(face == untouched);
    CHECK_FALSE(pointFaceOf(infiniteDirection, &face));
    CHECK(face == untouched);
    CHECK_FALSE(pointFaceOf(nullptr, &face));
    CHECK(face == untouched);
    CHECK_FALSE(pointFaceOf(direction, nullptr));
}

TEST_CASE("pointFaceViewProj puts near and far on every face axis")
{
    const float lightPos[3] = { 0.0f, 0.0f, 0.0f };
    const float nearPlane = 0.5f;
    const float farPlane = 20.0f;

    for ( const FaceBasis& basis : kFaces )
    {
        Matrix4 toFaceClip{};
        REQUIRE(pointFaceViewProj(basis.face, lightPos, nearPlane, farPlane, &toFaceClip));

        const float nearPoint[3] = { basis.forward[0] * nearPlane,
            basis.forward[1] * nearPlane, basis.forward[2] * nearPlane };
        const float farPoint[3] = { basis.forward[0] * farPlane,
            basis.forward[1] * farPlane, basis.forward[2] * farPlane };

        float projected[4];
        transformPoint(toFaceClip, nearPoint, projected);
        CHECK(projected[3] == doctest::Approx(nearPlane));
        CHECK(projected[0] == doctest::Approx(0.0f));
        CHECK(projected[1] == doctest::Approx(0.0f));
        CHECK(projected[2] / projected[3] == doctest::Approx(0.0f));

        transformPoint(toFaceClip, farPoint, projected);
        CHECK(projected[3] == doctest::Approx(farPlane));
        CHECK(projected[0] == doctest::Approx(0.0f));
        CHECK(projected[1] == doctest::Approx(0.0f));
        CHECK(projected[2] / projected[3] == doctest::Approx(1.0f));
    }
}

TEST_CASE("pointFaceViewProj covers each face without gaps")
{
    const float lightPos[3] = { 0.0f, 0.0f, 0.0f };
    const float nearPlane = 0.5f;
    const float farPlane = 50.0f;

    Matrix4 toFaceClip[6];
    for ( int index = 0; index < 6; ++index )
    {
        REQUIRE(pointFaceViewProj(kFaces[index].face, lightPos, nearPlane, farPlane,
            &toFaceClip[index]));
    }

    std::mt19937 generator(0x5eed1234u);
    std::normal_distribution<float> normal(0.0f, 1.0f);
    std::uniform_real_distribution<float> depthRange(nearPlane, farPlane);

    for ( int sample = 0; sample < 10000; ++sample )
    {
        float direction[3];
        float length = 0.0f;
        do
        {
            direction[0] = normal(generator);
            direction[1] = normal(generator);
            direction[2] = normal(generator);
            length = std::sqrt(dot3(direction, direction));
        } while ( !(length > 1.0e-6f) );
        for ( int axis = 0; axis < 3; ++axis )
        {
            direction[axis] /= length;
        }

        PointFace face = PointFace::PositiveX;
        REQUIRE(pointFaceOf(direction, &face));

        // Place the point at a random distance along the face axis, so its w
        // is exactly the drawn depth in (near, far), whatever the direction.
        const float major = std::max(std::fabs(direction[0]),
            std::max(std::fabs(direction[1]), std::fabs(direction[2])));
        const float scale = depthRange(generator) / major;
        const float point[3] = { lightPos[0] + direction[0] * scale,
            lightPos[1] + direction[1] * scale, lightPos[2] + direction[2] * scale };

        float projected[4];
        transformPoint(toFaceClip[static_cast<int>(face)], point, projected);
        REQUIRE(projected[3] > 0.0f);

        const float x = projected[0] / projected[3];
        const float y = projected[1] / projected[3];
        const float z = projected[2] / projected[3];
        CHECK(x >= -1.0f - 1.0e-5f);
        CHECK(x <= 1.0f + 1.0e-5f);
        CHECK(y >= -1.0f - 1.0e-5f);
        CHECK(y <= 1.0f + 1.0e-5f);
        CHECK(z >= -1.0e-5f);
        CHECK(z <= 1.0f + 1.0e-5f);
    }
}

TEST_CASE("pointFaceViewProj meets at the edge between adjacent faces")
{
    const float lightPos[3] = { 0.0f, 0.0f, 0.0f };
    const float nearPlane = 0.5f;
    const float farPlane = 20.0f;
    const float direction[3] = { 1.0f, 0.0f, 1.0f };

    PointFace face = PointFace::NegativeZ;
    REQUIRE(pointFaceOf(direction, &face));
    CHECK(face == PointFace::PositiveX);

    for ( const PointFace edgeFace : { PointFace::PositiveX, PointFace::PositiveZ } )
    {
        Matrix4 toFaceClip{};
        REQUIRE(pointFaceViewProj(edgeFace, lightPos, nearPlane, farPlane, &toFaceClip));
        float projected[4];
        transformPoint(toFaceClip, direction, projected);
        REQUIRE(projected[3] > 0.0f);

        const float x = projected[0] / projected[3];
        const float y = projected[1] / projected[3];
        const bool atEdge = std::fabs(std::fabs(x) - 1.0f) <= 1.0e-5f
            || std::fabs(std::fabs(y) - 1.0f) <= 1.0e-5f;
        CHECK(atEdge);
    }
}

TEST_CASE("pointFaceViewProj moves with the light position")
{
    const float origin[3] = { 0.0f, 0.0f, 0.0f };
    const float lightPos[3] = { 3.0f, -2.0f, 5.0f };
    const float nearPlane = 0.5f;
    const float farPlane = 20.0f;
    const float offset[3] = { 0.3f, -0.5f, 0.8f };

    PointFace face = PointFace::NegativeZ;
    REQUIRE(pointFaceOf(offset, &face));

    Matrix4 originMatrix{};
    Matrix4 movedMatrix{};
    REQUIRE(pointFaceViewProj(face, origin, nearPlane, farPlane, &originMatrix));
    REQUIRE(pointFaceViewProj(face, lightPos, nearPlane, farPlane, &movedMatrix));

    const float originPoint[3] = { origin[0] + offset[0], origin[1] + offset[1],
        origin[2] + offset[2] };
    const float movedPoint[3] = { lightPos[0] + offset[0], lightPos[1] + offset[1],
        lightPos[2] + offset[2] };
    float originProjected[4];
    float movedProjected[4];
    transformPoint(originMatrix, originPoint, originProjected);
    transformPoint(movedMatrix, movedPoint, movedProjected);
    for ( int index = 0; index < 4; ++index )
    {
        CHECK(movedProjected[index] == doctest::Approx(originProjected[index]));
    }

    // The +Z face still starts at the near plane through the moved light.
    Matrix4 plusZ{};
    REQUIRE(pointFaceViewProj(PointFace::PositiveZ, lightPos, nearPlane, farPlane, &plusZ));
    const float aheadNear[3] = { lightPos[0], lightPos[1], lightPos[2] + nearPlane };
    const float aheadFar[3] = { lightPos[0], lightPos[1], lightPos[2] + farPlane };
    float projected[4];
    transformPoint(plusZ, aheadNear, projected);
    CHECK(projected[2] / projected[3] == doctest::Approx(0.0f));
    transformPoint(plusZ, aheadFar, projected);
    CHECK(projected[2] / projected[3] == doctest::Approx(1.0f));
}

TEST_CASE("pointFaceViewProj rejects invalid inputs and leaves the output untouched")
{
    const float lightPos[3] = { 0.0f, 0.0f, 0.0f };
    const float nanLight[3] = { std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f };
    const float infiniteLight[3] = { std::numeric_limits<float>::infinity(), 0.0f, 0.0f };
    const float nearPlane = 0.5f;
    const float farPlane = 10.0f;
    const float nanPlane = std::numeric_limits<float>::quiet_NaN();
    const float infinitePlane = std::numeric_limits<float>::infinity();

    const Matrix4 sentinel = identity();
    Matrix4 output = sentinel;

    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, lightPos, 0.0f, farPlane, &output));
    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, lightPos, -1.0f, farPlane, &output));
    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, lightPos, nearPlane, nearPlane, &output));
    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, lightPos, farPlane, nearPlane, &output));
    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, lightPos, nanPlane, farPlane, &output));
    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, lightPos, nearPlane, infinitePlane, &output));
    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, nanLight, nearPlane, farPlane, &output));
    CHECK_FALSE(
        pointFaceViewProj(PointFace::PositiveX, infiniteLight, nearPlane, farPlane, &output));
    CHECK_FALSE(pointFaceViewProj(PointFace::PositiveX, lightPos, nearPlane, farPlane, nullptr));

    CHECK(sameMatrix(output, sentinel));
}
