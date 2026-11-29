// M11.4: picks the dynamic lights that get a shadow map this frame (adapter side, presentation only).
//
// Babylon's PointShadowMaps renders up to kMaxPointShadowLights lights; which of the frame's StdLights
// they are is a game decision, so it lives here. The choice is made once per scene pass from the light
// list of std3D_SetLights, in the same rdroid camera space (x right, y forward, z up).
//
// Rules:
// - Candidates: enabled lights (STD_LIGHT_ENABLED) with minRadius > 0 whose sphere (position, minRadius)
//   reaches within kFocusReach of the focus point. Lights without a finite position or radius are skipped.
// - Score: minRadius / (kDistanceFloor + distance from the light to the focus). A larger
//   light close to the focus wins; colour is ignored, so a flickering light keeps its rank.
// - Age: a candidate must have been matched in every pass for kMinAgeSeconds of game time before it may
//   take a slot, so a short flash (a weapon's muzzle light) never gets one. The ages of up to
//   kMaxTracked candidates without a slot are kept in State; beyond that the lowest-scored are dropped.
// - Hysteresis: a light that held a slot keeps it while its score is at least kKeepRatio times the
//   best candidate that has no slot. Lights are matched across passes by world position and radius
//   (StdLights carry no identity, and camera-space positions jump when the camera turns): the same light
//   is the candidate with the same minRadius (within 25 %) within kMatchDistance of last pass's world
//   position, with the nearest such candidate winning.
// - Strength: a slot's strength rises from 0 to 1 over kFadeSeconds of game time when its light gains
//   the slot and falls back to 0 when it loses it; the slot is freed when the strength reaches 0. A
//   newly chosen light takes a free slot, else waits. A light that is no longer in the list frees its
//   slot at once (nothing samples it any more). The fade is linear in game time, so its result
//   doesn't depend on how the time is split into steps. A zero step (paused) changes nothing.
// - Deterministic: the same inputs and history give the same output. Nothing here reaches the simulation.
//
// Slot indices are stable: a light keeps its slot index for as long as it holds the slot, so a receive
// shader's per-slot data never jumps between lights mid-fade.

#pragma once

#include <std/types.h>

#include <cstddef>
#include <cstdint>

namespace std3DLightShadowSlots
{
    constexpr std::size_t kNumSlots      = 4;      // babylon::shadow::kMaxPointShadowLights
    constexpr float       kFocusReach    = 2.0f;   // view units beyond a light's minRadius
    constexpr float       kKeepRatio     = 0.75f;  // hysteresis
    constexpr float       kMatchDistance = 0.1f;   // world units a light may move per pass and stay "the same"
    constexpr float       kFadeSeconds   = 0.15f;
    constexpr float       kDistanceFloor = 0.1f;   // keeps the score finite for a light at the focus
    constexpr float       kMinAgeSeconds = 0.2f;   // keeps muzzle flashes out (owner, 2026-11-28)
    constexpr std::size_t kMaxTracked    = 16;     // candidates without a slot whose age is tracked
    constexpr float       kIgnoreRadius  = 0.03f;  // hand of the holder: Indy's hand mesh reaches 0.0151 from the lighter, and on frames drawn between ticks the light lags the drawn hand by up to 0.011 (play-test 2026-11-29)

    // One slot after Update(): lightIndex is an index into the list passed to Update(), or -1 when the
    // slot is free (strength 0). strength is 0..1.
    struct Slot
    {
        int   lightIndex;
        float strength;
        float worldPosition[3]; // the light's world position this pass, for matching next pass
        float minRadius;
    };

    // A candidate without a slot, tracked for the age rule.
    struct Tracked
    {
        float worldPosition[3];
        float minRadius;
        float secAge;
    };

    // The selection state that carries from one pass to the next.
    struct State
    {
        Slot        slots[kNumSlots];
        Tracked     tracked[kMaxTracked];
        std::size_t numTracked;
    };

    // Empties every slot (strength 0, lightIndex -1) and forgets every tracked candidate. Call at level
    // load and when the option turns on.
    void Reset(State* pState);

    // Chooses this pass's slots from aLights[0..numLights) for a focus point in camera space (the
    // camera's focus thing, else the camera's position), advancing the fades by secStep seconds of game
    // time (>= 0; a negative or non-finite step counts as 0). viewToWorld is the camera's affine
    // camera-to-world transform, row-major (m[row * 4 + column], as stdRenderBabylon_ViewToWorld gives
    // it); it is used only to match lights across passes. pState must not be NULL; aLights may be NULL
    // when numLights is 0, which frees every slot.
    void Update(State* pState, const StdLight* aLights, std::size_t numLights, const float focus[3],
        const float viewToWorld[16], float secStep);
}
