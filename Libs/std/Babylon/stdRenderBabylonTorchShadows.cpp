// The torch shadow emitters as synthetic lights for the point-shadow slot selection (M11.4b).
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "stdRenderBabylonTorchShadows.h"

namespace stdRenderBabylonInternal
{
    std::size_t stdRenderBabylon_AppendEmitterLights(const StdShadowEmitter* aEmitters,
        std::size_t numEmitters, const float worldToRdroid[16], StdLight* aOut, std::size_t numIn,
        std::size_t capacity)
    {
        if ( !aOut || !aEmitters || !worldToRdroid )
        {
            return numIn;
        }

        std::size_t num = numIn;
        for ( std::size_t i = 0; i < numEmitters && num < capacity; ++i )
        {
            const StdShadowEmitter& emitter = aEmitters[i];
            StdLight& light = aOut[num];

            light.vx = worldToRdroid[0] * emitter.x + worldToRdroid[1] * emitter.y
                + worldToRdroid[2] * emitter.z + worldToRdroid[3];
            light.vy = worldToRdroid[4] * emitter.x + worldToRdroid[5] * emitter.y
                + worldToRdroid[6] * emitter.z + worldToRdroid[7];
            light.vz = worldToRdroid[8] * emitter.x + worldToRdroid[9] * emitter.y
                + worldToRdroid[10] * emitter.z + worldToRdroid[11];

            light.minRadius      = emitter.reach;
            light.maxRadius      = emitter.reach;
            light.red            = emitter.strength;
            light.green          = 0.0f;
            light.blue           = 0.0f;
            light.alpha          = 0.0f;
            light.attenuationMin = 0.0f;
            light.attenuationMax = 0.0f;
            light.flags          = STD_LIGHT_ENABLED;

            ++num;
        }

        return num;
    }
}
