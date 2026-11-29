// Torch shadow-emitter storage of the Babylon std3D backend (M11.4b).
// Part of the Babylon column's std3D backend; see std3DBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <std/General/stdRenderBackend.h>
#include <std/General/std3D.h>

#include <cmath>
#include <cstddef>
#include <vector>

#include "std3DBabylonInternal.h"

using namespace std3DBabylonInternal;

namespace std3DBabylonInternal
{
    // The frame's emitters. The game replaces the list once per frame; a later stage reads it to
    // darken the baked light. Nothing draws them yet.
    std::vector<StdShadowEmitter> std3D_shadowEmitters;

    size_t std3D_GetShadowEmitters(const StdShadowEmitter** ppOut)
    {
        if ( ppOut )
        {
            *ppOut = std3D_shadowEmitters.empty() ? nullptr : std3D_shadowEmitters.data();
        }
        return std3D_shadowEmitters.size();
    }
}

void J3DAPI std3D_SetShadowEmitters(const StdShadowEmitter* aEmitters, size_t numEmitters)
{
    std3D_shadowEmitters.clear();

    if ( !aEmitters || numEmitters == 0u )
    {
        return;
    }

    std3D_shadowEmitters.reserve(numEmitters < STD3D_MAXSHADOWEMITTERS ? numEmitters : STD3D_MAXSHADOWEMITTERS);

    for ( size_t i = 0; i < numEmitters && std3D_shadowEmitters.size() < STD3D_MAXSHADOWEMITTERS; ++i )
    {
        StdShadowEmitter emitter = aEmitters[i];
        if ( !std::isfinite(emitter.x) || !std::isfinite(emitter.y) || !std::isfinite(emitter.z)
            || !std::isfinite(emitter.reach) || !std::isfinite(emitter.strength)
            || emitter.reach <= 0.0f )
        {
            continue;
        }

        if ( emitter.strength < 0.0f )
        {
            emitter.strength = 0.0f;
        }
        else if ( emitter.strength > 1.0f )
        {
            emitter.strength = 1.0f;
        }

        std3D_shadowEmitters.push_back(emitter);
    }
}
