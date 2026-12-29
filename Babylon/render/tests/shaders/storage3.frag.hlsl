// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Test shader: storage.frag.hlsl with three textures. Red comes from texture
// slot 0, green from slot 1 and blue from slot 2, times element 1 of the
// storage buffer in slot 0, which follows the textures: register t3, space2.

Texture2D<float4> gRed : register(t0, space2);
SamplerState gRedSampler : register(s0, space2);
Texture2D<float4> gGreen : register(t1, space2);
SamplerState gGreenSampler : register(s1, space2);
Texture2D<float4> gBlue : register(t2, space2);
SamplerState gBlueSampler : register(s2, space2);

StructuredBuffer<float4> gData : register(t3, space2);

float4 main(float2 uv : TEXCOORD0) : SV_Target0
{
    const float4 color = float4(gRed.Sample(gRedSampler, uv).r, gGreen.Sample(gGreenSampler, uv).g,
        gBlue.Sample(gBlueSampler, uv).b, 1.0);
    return color * gData[1];
}
