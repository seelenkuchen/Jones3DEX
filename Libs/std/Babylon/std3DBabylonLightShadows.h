// M11.4: point-light shadow bindings for the Babylon std3D lit draws.
// Part of the Babylon column's std3D backend; see std3DBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#pragma once

#include <std/General/std3D.h>

#include <babylon/render/Handle.h>
#include <babylon/shadow/PointShadowMaps.h>

#include <cstdint>

namespace std3DBabylonInternal
{
    // The point shadows a scene pass draws with. faces is the 2D array of
    // kPointShadowLayers depth faces, compare its comparison sampler, uniforms
    // the matrices and parameters of the frame's PointShadowMaps, strength each
    // slot's 0..1 fade, emitterStrength 0 for a real-light slot and else the
    // emitter's strength, and aLightSlot the slot + 1 of every StdLight of
    // std3D_SetLights (0 for none), all in the shader's view space.
    struct Std3DLightShadowBinding
    {
        babylon::render::TextureHandle faces;
        babylon::render::SamplerHandle compare;
        babylon::shadow::PointShadowUniforms uniforms;
        float strength[4];
        float emitterStrength[4];
        uint8_t aLightSlot[STD3D_MAXLIGHTS];
    };

    // Sets (copies) the binding used by the next recorded scene pass, or clears it with NULL. Cleared
    // automatically after each scene pass is recorded, and at std3D close. HUD passes never use it.
    void std3D_SetLightShadowBinding(const Std3DLightShadowBinding* pBinding);

    // The binding set for the pass being recorded, if any.
    bool std3D_HasLightShadowBinding();
    const Std3DLightShadowBinding& std3D_GetLightShadowBinding();
    void std3D_ClearLightShadowBinding();
}
