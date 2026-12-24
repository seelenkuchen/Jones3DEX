// The scene's projection as the stages and effects of the Babylon render adapter that reconstruct positions
// from the depth share it.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

using namespace stdRenderBabylonInternal;

namespace
{
    // rdCamera's fov is the horizontal fov at the 4:3 reference aspect (RD_REF_APECTRATIO);
    // rdCamera_BuildFOV makes the picture Hor+ by scaling the focal length for the real aspect, so
    // the reconstruction derives the vertical tangent first and the horizontal one from it.
    constexpr float stdRenderBabylon_kSsaoReferenceAspect = 640.0f / 480.0f;
}

namespace stdRenderBabylonInternal
{
    void stdRenderBabylon_SsaoProjection(uint32_t width, uint32_t height, float* pTanHalfX,
        float* pTanHalfY)
    {
        const float fov = std::clamp(stdRenderBabylon_state.projectionFovDegrees, 1.0f, 179.0f);
        const float tanHalfReference = std::tan(fov * 0.5f * 3.14159265358979323846f / 180.0f);
        const float tanHalfY = tanHalfReference / stdRenderBabylon_kSsaoReferenceAspect;
        const float tanHalfX = tanHalfY * ((width > 0 && height > 0)
            ? (float)width / (float)height : stdRenderBabylon_kSsaoReferenceAspect);
        if ( pTanHalfX )
        {
            *pTanHalfX = tanHalfX;
        }
        if ( pTanHalfY )
        {
            *pTanHalfY = tanHalfY;
        }
    }
}

#ifdef J3D_TEST
bool stdRenderBabylon_GetSsaoProjectionForTest(float* pTanHalfX, float* pTanHalfY)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        return false;
    }

    stdRenderBabylon_SsaoProjection(stdRenderBabylon_state.width,
        stdRenderBabylon_state.height, pTanHalfX, pTanHalfY);
    return true;
}
#endif
