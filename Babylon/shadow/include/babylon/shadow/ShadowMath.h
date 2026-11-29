// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <cstdint>

namespace babylon::shadow
{

    // A 4x4 matrix, row-major: m[row * 4 + column]; transforms column
    // vectors: p' = M * (x, y, z, 1).
    struct Matrix4
    {
        float m[16];
    };

    // The matrix that leaves a point unchanged.
    Matrix4 identity();

    // a * b: the transform of b followed by the transform of a.
    Matrix4 multiply(const Matrix4& a, const Matrix4& b);

    // p' = m * (x, y, z, 1). out has all four components, w included.
    void transformPoint(const Matrix4& m, const float in[3], float out[4]);

    // A view-space axis-aligned box.
    struct Bounds
    {
        float min[3];
        float max[3];
    };

    // The light's view and orthographic projection that cover bounds, looking
    // along -towardLight. The result maps view-space positions to shadow clip
    // space: x and y in -1..1 across the map (y up), z in 0..1 depth (0 at the
    // surface nearest the light). The box is expanded by margin on every side;
    // towardLightReach extends the depth range toward the light beyond that
    // box, so a tall static caster can sit between the light and the dynamic
    // casters without being clipped. The larger range spends depth precision
    // over a bigger span, so a D32F map is recommended. The x/y extent is
    // quantized to one square extent, the larger axis rounded up to a step of
    // a geometric ladder with ratio 2^(1/4) (E_q = 2^(ceil(4*log2(E))/4)), so
    // a slightly resized caster keeps the same texel size; E_q is never smaller
    // than the real extent, so every corner stays inside -1..1. The
    // projection's x/y origin is snapped to whole shadow-map texels (mapSize)
    // so a moving camera does not make the shadow edges shimmer. towardLight
    // need not be normalized; a zero vector, a non-finite or empty box, a
    // negative margin, a negative or non-finite towardLightReach or a mapSize
    // of 2 or less returns false.
    [[nodiscard]] bool fitDirectional(const float towardLight[3], const Bounds& casters,
        float margin, std::uint32_t mapSize, Matrix4* pViewToShadowClip,
        float towardLightReach = 0.0f);

    // fitDirectional() in a fixed world-anchored basis: towardLight and
    // casters are in world space and the light's up axis is worldUp instead of
    // the view's +Y, so the texel grid stays fixed in the world as the camera
    // turns. worldUp need not be normalized; when it is parallel to the light,
    // another world axis is used. The result maps world-space positions to
    // shadow clip space, with the same extent ladder, texel snapping, margin
    // and towardLightReach as fitDirectional(). A zero or non-finite worldUp,
    // or any input fitDirectional() rejects, returns false.
    [[nodiscard]] bool fitDirectionalWorld(const float towardLight[3], const Bounds& casters,
        float margin, std::uint32_t mapSize, const float worldUp[3],
        Matrix4* pWorldToShadowClip, float towardLightReach = 0.0f);

    // The six cube faces of a point light, in this order. A direction
    // belongs to the face of its major axis and sign.
    enum class PointFace : std::uint8_t
    {
        PositiveX = 0,
        NegativeX = 1,
        PositiveY = 2,
        NegativeY = 3,
        PositiveZ = 4,
        NegativeZ = 5,
    };

    // The face a direction from the light falls on: the axis with the largest
    // absolute component, ties broken toward X, then Y; the sign picks
    // Positive or Negative (a zero component counts as positive). A zero or
    // non-finite direction returns false.
    [[nodiscard]] bool pointFaceOf(const float direction[3], PointFace* pFace);

    // The 90-degree square perspective view of one cube face of a point light
    // at lightPos, in the axes of the space lightPos is given in. The result
    // maps positions of that space to the face's clip space: x and y in -1..1
    // across the face, z in 0..1 from nearPlane to farPlane (depth grows with
    // distance along the face axis), w the distance along the face axis. Every
    // point that pointFaceOf() assigns to the face, between the planes, lands
    // inside -1..1 in x and y. The faces' up vectors are fixed, as in the common cube-map
    // convention: -Y for +X, -X, +Z and -Z, +Z for +Y and -Z for -Y, so adjacent
    // faces meet with no gap. A non-finite lightPos, nearPlane <= 0 or
    // farPlane <= nearPlane returns false.
    [[nodiscard]] bool pointFaceViewProj(PointFace face, const float lightPos[3],
        float nearPlane, float farPlane, Matrix4* pToFaceClip);

    // The shadow clip to texture transform: u = x * 0.5 + 0.5,
    // v = 0.5 - y * 0.5, z unchanged.
    Matrix4 shadowClipToTexture();

}
