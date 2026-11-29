// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Test shader: rasterizes a receiver quad with a face's clip matrix and
// passes its view position to the fragment stage for the point-light lookup.

struct Input
{
    [[vk::location(0)]] float3 position : TEXCOORD0;
};

struct Output
{
    float4 position : SV_Position;
    float3 viewPosition : TEXCOORD0;
};

cbuffer PointReceiveTransform : register(b0, space1)
{
    row_major float4x4 gViewToFaceClip;
};

Output main(Input input)
{
    Output output;
    output.position = mul(gViewToFaceClip, float4(input.position, 1.0));
    output.viewPosition = input.position;
    return output;
}
