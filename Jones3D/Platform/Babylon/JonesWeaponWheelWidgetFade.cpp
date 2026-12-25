// Added: the weapon wheel widget's opening and closing fade; see JonesWeaponWheelWidgetFade.h.
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidgetFade.h>

#include <Jones3D/Display/JonesWeaponWheelGame.h>

#include <std/General/stdPlatform.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
    constexpr float kOpenMs     = 120.0f;
    constexpr float kCloseMs    = 100.0f;
    constexpr float kStartScale = 0.94f;

    float g_opacity = 0.0f;
    float g_scale = 1.0f;
    bool g_bShowing = false;
    bool g_bOpenSeen = false;
    std::uint32_t g_msecOpenStart = 0;
    std::uint32_t g_msecCloseStart = 0;
    float g_openStartAlpha = 0.0f;
    float g_closeStartAlpha = 0.0f;
}

void JonesWeaponWheelWidgetFade_Update(void)
{
    const JonesWeaponWheelState* pState = JonesWeaponWheelGame_GetState();
    const JonesWeaponWheelSnapshot* pSnapshot = JonesWeaponWheelGame_GetSnapshot();
    const std::uint32_t msecNow = stdPlatform_GetTimeMsec();
    if ( !pSnapshot || !pSnapshot->bValid )
    {
        g_opacity = 0.0f;
        g_scale = 1.0f;
        g_bShowing = false;
        g_bOpenSeen = false;
        g_msecOpenStart = 0;
        g_msecCloseStart = 0;
        g_openStartAlpha = 0.0f;
        g_closeStartAlpha = 0.0f;
        return;
    }

    if ( pState && pState->bOpen )
    {
        if ( !g_bOpenSeen )
        {
            g_bOpenSeen = true;
            g_bShowing = true;
            g_openStartAlpha = g_opacity;
            g_msecOpenStart = msecNow;
        }

        const int elapsed = static_cast<int>(
            static_cast<std::int32_t>(msecNow - g_msecOpenStart));
        const float t = elapsed <= 0 ? 0.0f
            : std::min(1.0f, static_cast<float>(elapsed) / kOpenMs);
        g_opacity = g_openStartAlpha + (1.0f - g_openStartAlpha) * t;
        g_scale = kStartScale + (1.0f - kStartScale) * t;
        if ( t >= 1.0f )
        {
            g_opacity = 1.0f;
            g_scale = 1.0f;
        }
        return;
    }

    if ( g_bOpenSeen )
    {
        g_bOpenSeen = false;
        g_closeStartAlpha = g_opacity;
        g_msecCloseStart = msecNow;
        g_bShowing = g_closeStartAlpha > 0.0f;
    }

    if ( !g_bShowing )
    {
        g_opacity = 0.0f;
        return;
    }

    const int elapsed = static_cast<int>(
        static_cast<std::int32_t>(msecNow - g_msecCloseStart));
    const float t = elapsed <= 0 ? 0.0f
        : std::min(1.0f, static_cast<float>(elapsed) / kCloseMs);
    g_opacity = g_closeStartAlpha * (1.0f - t);
    if ( t >= 1.0f )
    {
        g_bShowing = false;
        g_opacity = 0.0f;
    }
}

bool JonesWeaponWheelWidgetFade_IsShowing(void)
{
    return g_bShowing;
}

float JonesWeaponWheelWidgetFade_GetOpacity(void)
{
    return g_opacity;
}

float JonesWeaponWheelWidgetFade_GetScale(void)
{
    return g_scale;
}
