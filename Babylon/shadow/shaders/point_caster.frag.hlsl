// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// A depth-only point caster writes no color output. It discards fragments
// within the light's ignore radius, so a caster holding the light does not
// swallow it. The render module's pipelines always carry a fragment stage, so
// this empty one satisfies it while the pass has only a depth attachment.

struct Input
{
    float3 relative : TEXCOORD0;
    float ignoreRadius : TEXCOORD1;
};

void main(Input input)
{
    if ( dot(input.relative, input.relative) < input.ignoreRadius * input.ignoreRadius )
    {
        discard;
    }
}
