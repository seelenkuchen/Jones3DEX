// The screen-space contact shadows of the Babylon render adapter: the settings of Babylon's effect, which runs in
// the output chain, and their option.
// Part of the Babylon column's render frame owner; see stdRenderBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include <babylon/postfx/ContactShadowEffect.h>
#include <babylon/render/Handle.h>

#include <cmath>

#include <std/General/std.h>

#include "stdBabylon.h"
#include "stdRenderBabylon.h"
#include "stdRenderBabylonInternal.h"

namespace render = babylon::render;
namespace postfx = babylon::postfx;
using namespace stdRenderBabylonInternal;

namespace
{
    // Added: the fixed overhead light of the M11.1 shadows, as an angle from vertical and an
    // azimuth in the Z-up game world. Like every value of the stage it is presentation only.
    constexpr float stdRenderBabylon_kContactLightTilt    = 35.0f; // degrees from vertical
    constexpr float stdRenderBabylon_kContactLightAzimuth = 30.0f; // degrees about the world Z axis
    constexpr float stdRenderBabylon_kContactPi           = 3.14159265358979323846f;

    // Added: M11.6b. The contact-shadow look. The game's scale has Indy about 0.2 view units tall, so
    // the shadow fades out a few body lengths away rather than across the whole level.
    constexpr float stdRenderBabylon_kContactShadowStrength  = 0.5f; // 1 - strength is a fully blocked pixel's brightness
    constexpr float stdRenderBabylon_kContactShadowFadeStart = 2.0f; // view distance where the shadow starts to fade
    constexpr float stdRenderBabylon_kContactShadowFadeEnd   = 4.0f; // view distance where it is gone

    // Added: M11.7c. The ray length and depth sample thickness in view units. Babylon's defaults,
    // 0.2 and 0.04, reached a whole character height and made large, view-dependent dark patches as
    // the camera moved; at the game's scale (Indy about 0.2 view units tall) they stay at real
    // contact range instead.
    constexpr float stdRenderBabylon_kContactShadowLength    = 0.04f; // ray length in view units
    constexpr float stdRenderBabylon_kContactShadowThickness = 0.02f; // depth sample this far in front still blocks

    // The contact-shadow mask's history half life in seconds. A shadow that appears or
    // vanishes reaches about 80 percent in 0.1 s instead of switching in one frame.
    constexpr float stdRenderBabylon_kContactShadowHistoryHalfLife = 0.04f; // seconds

    // The inverse of stdRenderBabylon_WorldToView: a view-space point back to the world.
    void stdRenderBabylon_ContactViewToWorld(const float aCamera[12],
        babylon::shadow::Matrix4* pOut)
    {
        const float* pRight   = &aCamera[0];
        const float* pUp      = &aCamera[4];
        const float* pForward = &aCamera[8];

        pOut->m[0]  = pRight[0];
        pOut->m[1]  = pUp[0];
        pOut->m[2]  = pForward[0];
        pOut->m[3]  = aCamera[3];
        pOut->m[4]  = pRight[1];
        pOut->m[5]  = pUp[1];
        pOut->m[6]  = pForward[1];
        pOut->m[7]  = aCamera[7];
        pOut->m[8]  = pRight[2];
        pOut->m[9]  = pUp[2];
        pOut->m[10] = pForward[2];
        pOut->m[11] = aCamera[11];
        pOut->m[12] = 0.0f;
        pOut->m[13] = 0.0f;
        pOut->m[14] = 0.0f;
        pOut->m[15] = 1.0f;
    }

    // The contact-shadow history reprojection from two shader cameras: WorldToView(previous)
    // * ViewToWorld(current), written as the effect's CameraMotion rows.
    void stdRenderBabylon_ContactCameraMotion(const float aCurrent[12], const float aPrevious[12],
        float aOut[12])
    {
        babylon::shadow::Matrix4 previousWorldToView;
        babylon::shadow::Matrix4 currentViewToWorld;
        stdRenderBabylon_WorldToView(aPrevious, &previousWorldToView);
        stdRenderBabylon_ContactViewToWorld(aCurrent, &currentViewToWorld);
        const babylon::shadow::Matrix4 currentToPrevious =
            babylon::shadow::multiply(previousWorldToView, currentViewToWorld);
        for ( int row = 0; row < 3; ++row )
        {
            aOut[row * 4 + 0] = currentToPrevious.m[row * 4 + 0];
            aOut[row * 4 + 1] = currentToPrevious.m[row * 4 + 1];
            aOut[row * 4 + 2] = currentToPrevious.m[row * 4 + 2];
            aOut[row * 4 + 3] = currentToPrevious.m[row * 4 + 3];
        }
    }
}

namespace stdRenderBabylonInternal
{
    // Added: the game world's direction toward the light in the shader camera's view space. aCamera
    // is the 12-float shader camera (right, up and forward in world coordinates, elements 0-2, 4-6
    // and 8-10); the result is (dot(right, Lw), dot(up, Lw), dot(forward, Lw)). Shared with the
    // character-shadow stage (M11.2d).
    void stdRenderBabylon_ContactLightDirection(const float aCamera[12], float aDirection[3])
    {
        const float tilt    = stdRenderBabylon_kContactLightTilt * stdRenderBabylon_kContactPi / 180.0f;
        const float azimuth = stdRenderBabylon_kContactLightAzimuth * stdRenderBabylon_kContactPi / 180.0f;
        const float aWorld[3] = { std::sin(tilt) * std::cos(azimuth),
            std::sin(tilt) * std::sin(azimuth), std::cos(tilt) };

        const float* pRight   = &aCamera[0];
        const float* pUp      = &aCamera[4];
        const float* pForward = &aCamera[8];
        aDirection[0] = pRight[0] * aWorld[0] + pRight[1] * aWorld[1] + pRight[2] * aWorld[2];
        aDirection[1] = pUp[0] * aWorld[0] + pUp[1] * aWorld[1] + pUp[2] * aWorld[2];
        aDirection[2] = pForward[0] * aWorld[0] + pForward[1] * aWorld[1] + pForward[2] * aWorld[2];
    }

    // The effect marches a short ray through the depth toward the fixed overhead light and darkens
    // ordinary surfaces whose path is blocked; sky, water, empty pixels and the first-person overlay
    // stay unchanged. With character shadows on, this frame's caster mask keeps the characters from
    // casting or receiving contact shadows, since the character shadows draw theirs.
    void stdRenderBabylon_SetContactShadowSettings(postfx::ContactShadowEffect& effect, bool bEnabled)
    {
        postfx::ContactShadowSettings settings;
        settings.strength        = bEnabled ? stdRenderBabylon_kContactShadowStrength : 0.0f;
        settings.length          = stdRenderBabylon_kContactShadowLength;
        settings.thickness       = stdRenderBabylon_kContactShadowThickness;
        settings.fadeStart       = stdRenderBabylon_kContactShadowFadeStart;
        settings.fadeEnd         = stdRenderBabylon_kContactShadowFadeEnd;
        settings.receiverClasses = 0x8; // only ordinary surfaces, class 3 of the surface tags
        settings.historyHalfLife = stdRenderBabylon_kContactShadowHistoryHalfLife;
        effect.setSettings(settings);

        // A frame without the mask must not reuse the handle of an earlier one.
        effect.setIgnoreMask(bEnabled && stdRenderBabylon_state.bShadowMaskRan
            ? stdRenderBabylon_state.shadowMaskTarget : render::TextureHandle{});
        if ( !bEnabled )
        {
            return;
        }

        float aLight[3];
        stdRenderBabylon_ContactLightDirection(stdRenderBabylon_state.aLastCameraMatrix, aLight);
        effect.setLightDirection(aLight[0], aLight[1], aLight[2]);

        // The mask history reprojects through the camera motion since the previous frame.
        // bMotionBlurActive is false on a cut, a teleport, a snap or the first frame, so the
        // history starts anew there. It is maintained whenever a camera transform arrives, whether
        // the motion-blur option is on or not.
        postfx::CameraMotion motion;
        if ( stdRenderBabylon_state.bMotionBlurActive )
        {
            stdRenderBabylon_ContactCameraMotion(stdRenderBabylon_state.aMotionBlurCurrent,
                stdRenderBabylon_state.aMotionBlurPrevious, motion.currentToPrevious);
            motion.valid = true;
        }
        effect.setCameraMotion(motion);
    }
}

bool stdRenderBabylon_SetContactShadows(bool bEnabled)
{
    if ( !stdRenderBabylon_state.pDevice )
    {
        STDLOG_ERROR("stdRenderBabylon_SetContactShadows: not open.\n");
        return false;
    }

    stdRenderBabylon_state.bContactShadows            = bEnabled;
    stdRenderBabylon_state.bContactShadowsSetupFailed = false;
    stdRenderBabylon_state.bContactShadowsLogged      = false;
    // Switching the effect on starts a fresh mask history.
    if ( bEnabled )
    {
        stdRenderBabylon_state.pOutput->contactShadows.resetHistory();
    }
    return true;
}

bool stdRenderBabylon_GetContactShadows()
{
    return stdRenderBabylon_state.bContactShadows;
}

#ifdef J3D_TEST
bool stdRenderBabylon_GetContactLightDirectionForTest(const float aCamera[12], float* pX,
    float* pY, float* pZ)
{
    if ( !aCamera )
    {
        return false;
    }

    float aDirection[3];
    stdRenderBabylon_ContactLightDirection(aCamera, aDirection);
    if ( pX )
    {
        *pX = aDirection[0];
    }
    if ( pY )
    {
        *pY = aDirection[1];
    }
    if ( pZ )
    {
        *pZ = aDirection[2];
    }
    return true;
}

bool stdRenderBabylon_GetContactShadowSettingsForTest(postfx::ContactShadowSettings* pSettings)
{
    if ( !stdRenderBabylon_state.pOutput )
    {
        return false;
    }
    if ( pSettings )
    {
        *pSettings = stdRenderBabylon_state.pOutput->contactShadows.settings();
    }
    return true;
}

bool stdRenderBabylon_GetContactCameraMotionForTest(const float aCurrent[12],
    const float aPrevious[12], float aOut[12])
{
    if ( !aCurrent || !aPrevious || !aOut )
    {
        return false;
    }

    stdRenderBabylon_ContactCameraMotion(aCurrent, aPrevious, aOut);
    return true;
}
#endif
