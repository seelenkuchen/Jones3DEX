// An Hdr effect of the output chain that draws with any fragment shader of the tests.
// Part of the std3D Babylon adapter tests; see std3DBabylonTest.cpp for the fixture overview.
#ifndef STD_STD3DBABYLONTESTEFFECT_H
#define STD_STD3DBABYLONTESTEFFECT_H

#include <babylon/render/Pipeline.h>

namespace std3DBabylonTest
{
    // Adds an effect to the chain of the open renderer, after the game's Hdr effects and those added before.
    // It is always on and draws one pass with fragmentShader, which has no uniforms and reads 1 to 3 textures
    // with the nearest, clamping sampler: its input, the normals and the depth. False when not open.
    bool AddTestEffect(const babylon::render::ShaderDesc& fragmentShader);

    // Takes all of them out of the chain and destroys them. The fixtures do it before they close the renderer.
    void RemoveTestEffects();
}

#endif
