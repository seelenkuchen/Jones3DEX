#ifndef JONES3D_JONESFIXEDTICK_H
#define JONES3D_JONESFIXEDTICK_H

#include <j3dcore/j3d.h>

#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>

#include <sith/types.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

J3D_EXTERN_C_START

// Added: M9.20 fixed simulation tick with interpolated things and camera (ADR-0039). The option is
// either off (0, the measured frame time) or on at 50 Hz. The 50 Hz rate matches the game's fixed
// physics step (ADR-0030). A hand-edited old rate (30, 60 or 120) maps to 50, and a negative value
// keeps the build's default. QOL-off/Retail builds ignore the option.
#define JONESFIXEDTICK_CFG_ENGINE_SIM_FIXEDTICK "engine.sim.fixedTick"

// Added: the only rate the option runs at. The simulation integrates in 20 ms (50 Hz) physics
// steps, so any other tick makes some ticks run no physics step (ADR-0030, ADR-0039).
#define JONESFIXEDTICK_RATE_HZ 50

// Added: the rate a missing engine.sim.fixedTick selects: on in Enhanced, off in Retail and
// QOL-off builds.
#define JONESFIXEDTICK_DEFAULT_RATE J3D_QOL_VALUE(JONESFIXEDTICK_RATE_HZ, 0)

// Added: the maximum number of catch-up ticks one rendered frame may run. A longer stall drops the
// remaining accumulator instead of spiralling.
#define JONESFIXEDTICK_MAX_CATCHUP 5

// Added: a thing that moves farther than this many world units in one tick is treated as a teleport
// and is drawn at the post-tick state instead of being interpolated across the level.
#define JONESFIXEDTICK_TELEPORT_DISTANCE 5.0f

// Added: eye movement per tick above which the camera cut; 50 units/s, faster than any camera follows.
#define JONESFIXEDTICK_CAMERA_CUT_DISTANCE 1.0f

// Added: FOV change in degrees per tick above which it was set, not animated; a COG FOV animation of
// 45 degrees over 4 s moves 0.225 per tick.
#define JONESFIXEDTICK_CAMERA_CUT_FOV 10.0f

// Added: the accumulator state is exposed so the tick-count and alpha rules can be tested without a
// running game. The module owns one instance internally.
typedef struct sJonesFixedTickAccumulator
{
    bool     bHaveClock;
    uint32_t lastClockMsec;
    double   accumMsec;
    double   timeScale; // Added: measured-delta scale, 1 normal; outside (0, 1] means 1
} JonesFixedTickAccumulator;

// Added: M9.22. One track's tick state for draw-time pose interpolation. The keyframe pointer
// identifies the track, so a replaced track is never sampled at the other track's frame; the
// complete tick poses are crossfaded instead.
typedef struct sJonesFixedTickPuppetTrackState
{
    bool              valid;
    const rdKeyframe* pKFTrack;
    float             curFrame;
    float             blendWeight;
    int               lowPriority;  // Added: preserved for building a complete tick pose
    int               highPriority;
} JonesFixedTickPuppetTrackState;

typedef struct sJonesFixedTickPuppetState
{
    bool                           valid;
    rdPuppet*                      pPuppet;
    JonesFixedTickPuppetTrackState aTracks[RDPUPPET_MAX_TRACKS];
} JonesFixedTickPuppetState;

// Added: one active thing's previous or current tick state. renderFrame and flags are included
// because the draw used to write them; the draw now only reads them, but restoring them keeps a
// drawn frame from leaking any future draw-side change into the simulation.
typedef struct sJonesFixedTickThingState
{
    bool                        valid;
    SithThingType               type;
    uint32_t                    signature;
    SithThingFlag               flags;
    size_t                      renderFrame;
    rdVector3                   pos;
    rdMatrix34                  orient;
    const rdModel3*             pModel3; // Added: a model swap between ticks cannot be pose-blended
    JonesFixedTickPuppetState   puppet;
    bool                        bSkipBuildingJoints; // Added: the tick's joints carry consumed root motion
    bool                        bParticle;
    float                       particleRadius;
    float                       particleAge; // Added: enhanced particle age in seconds at the tick
    float                       particleLife; // Added: enhanced particle life in seconds at the tick
    rdVector4                   lightColor;
    float                       lightMinRadius;
    float                       lightMaxRadius;
} JonesFixedTickThingState;

// Added: M9.22 surface, sky and sector light scroll values captured at the tick.
typedef struct sJonesFixedTickSurfaceState
{
    bool       valid;
    bool       scrolling;
    rdVector2  texVertOffset;
    rdVector4  extraLight;
} JonesFixedTickSurfaceState;

typedef struct sJonesFixedTickSkyState
{
    bool      valid;
    rdVector2 horizonOffset;
    rdVector2 ceilingOffset;
} JonesFixedTickSkyState;

typedef struct sJonesFixedTickSectorState
{
    bool      valid;
    rdVector4 extraLight;
} JonesFixedTickSectorState;

// Added: M9.22. The scroll offsets wrap at this period (sithAnimate uses fmodf 1024).
#define JONESFIXEDTICK_SCROLL_PERIOD 1024.0f

typedef struct sJonesFixedTickCameraState
{
    bool       valid;
    const SithCamera* pCamera; // Added: which camera was current at the tick; a different one is a cut.
    rdVector3  pos;
    rdMatrix34 orient;
    float      fov;
    float      aspectRatio;

    // Added: the world current at the tick; the sector pointer belongs to it.
    const SithWorld* pWorld;

    // Added: the camera sector at the tick. A drawn frame moves the camera to an interpolated pose
    // that may lie in the sector the camera just left, so the draw resolves the interpolated eye's
    // (lookPos) sector and the restore puts the tick's sector back.
    SithSector* pSector;

    // Added: M9.24 (jitter). The draw reads lookPos for the sky, backface culling and the DoF
    // focus distance, and camSpot/camLookSpot are exposed to the frame. Blend them with the pose.
    rdVector3  lookPos;
    rdVector3  focusPos;
    rdVector3  camSpot;
    rdVector3  camLookSpot;
} JonesFixedTickCameraState;

// Configuration and lifecycle.
int JonesFixedTick_ClampRate(int rateHz);         // 0 stays off, every positive rate is 50
int JonesFixedTick_ResolveConfigRate(int rateHz); // ClampRate, but a negative value keeps the default
int JonesFixedTick_DefaultRate(void);             // JONESFIXEDTICK_DEFAULT_RATE
uint32_t JonesFixedTick_RateToStepMsec(int rateHz); // 1000 / rate, 0 when rate is 0
void JonesFixedTick_SetRateOverride(int rateHz);  // dev/headless --fixed-tick; -1 keeps the cfg
void JonesFixedTick_Configure(void);              // read the cfg (or the override) and enable/disable
bool JonesFixedTick_IsEnabled(void);
int JonesFixedTick_GetRateHz(void);
uint32_t JonesFixedTick_GetStepMsec(void);

// Exact stop for the headless runner: at most limit ticks in total; 0 means no limit.
void JonesFixedTick_SetTickLimit(size_t limit);

// Accumulator core (testable without a game). AccumReset clears the clock and backlog and sets
// timeScale to 1 (normal speed). AccumAdvance records nowMsec; an unpaused advance adds the
// clamped 1..200 ms delta scaled by timeScale (outside (0, 1] treated as 1, so a zeroed
// accumulator runs at normal speed), returns the whole steps run up to maxTicks and drops any
// remaining backlog. AccumAlpha returns the leftover backlog as a fraction of stepMsec in 0..1.
void JonesFixedTick_AccumReset(JonesFixedTickAccumulator* pAccum);
int JonesFixedTick_AccumAdvance(JonesFixedTickAccumulator* pAccum, uint32_t nowMsec, bool bPaused,
    uint32_t stepMsec, int maxTicks);
float JonesFixedTick_AccumAlpha(const JonesFixedTickAccumulator* pAccum, uint32_t stepMsec);

// Added: ask for a slowed fixed tick for the next rendered frame only. scale is clamped to
// 0.05..1 and NaN means 1. BeginFrame uses the request once (a paused BeginFrame uses it up too)
// and returns to normal speed, so callers that want slow motion ask again on every drawn frame;
// nothing can stay slowed after the asker disappears. Ignored while the fixed tick is off;
// JonesFixedTick_ResetGlobals and JonesFixedTick_Configure drop a pending request.
void JonesFixedTick_RequestTimeScale(float scale);

// Per rendered frame. Consumes any pending time scale (even while paused), advances the
// accumulator from the measured clock and returns the number of fixed ticks to run, with GetAlpha
// set to the leftover fraction. Returns 0 and changes nothing while the fixed tick is off.
int JonesFixedTick_BeginFrame(bool bPaused); // measured delta -> number of ticks to run
float JonesFixedTick_GetAlpha(void);
// Added: set the interpolation alpha for the next BeginDraw. The frame loop derives it from the
// accumulator; tests and the headless analysis set it directly to sample a drawn frame.
void JonesFixedTick_SetDrawAlpha(float alpha);
size_t JonesFixedTick_GetTickCount(void);

// Added: the level-start autosave must wait for the first tick. sithOpenPostProcess requests the
// save (sithGamesave_Save) and resets game time before the frame loop runs, so the first
// fixed-tick frame would process the save with zero ticks done: its user0 to the master cog
// reaches the level while the startup cogs still sleep (07_tem's intro takes its player only
// after Sleep(0.001), then asserted in SelectWeapon). Retail ran one sithUpdate before the save;
// this restores that order. Returns true only when the fixed tick is enabled (IsEnabled),
// gamesaveState is SITHGAMESAVE_SAVE and msecGameTime is 0, i.e. no simulation tick
// has run since the level's time reset; false otherwise (restores, saves later in the level,
// fixed tick off). Call from the rendered frame before JonesMain_ProcessGamesaveState; the save
// request stays pending, so it runs unchanged on the first frame that has ticked. Reads only.
bool JonesFixedTick_ShouldDeferGamesave(int gamesaveState, uint32_t msecGameTime);

// Per simulation tick.
void JonesFixedTick_BeforeTick(void);
void JonesFixedTick_AfterTick(void);

// Per drawn frame: swap the world and camera to the interpolated pose, draw, then restore the exact
// post-tick values.
void JonesFixedTick_BeginDraw(void);
// Added: EndDraw may be called early by code that is about to change simulation state during the
// drawn frame (the HUD inventory-menu actions, the deferred weapon select); the restore is
// idempotent, so the frame loop's later EndDraw is a no-op. Ending the draw alone only protects
// that one frame: while the game is paused no tick runs, so no AfterTick re-captures the snapshots
// and the next drawn frame restores the stale pre-change state again. After the change, call
// JonesFixedTick_SyncToSimulation(). Never change simulation state between BeginDraw and EndDraw.
void JonesFixedTick_EndDraw(void);
// Added: for simulation changes made outside a tick (the HUD inventory menu, the deferred weapon
// select). Ends the drawn pose if a draw is in progress (EndDraw first, so the change applies to
// the exact post-tick values), then re-captures both the previous and the current snapshots (things,
// tick joints, camera, surfaces, sectors, sky, game time) from the live simulation, so later
// BeginDraw/EndDraw pairs neither blend toward nor restore the stale pre-change state: prev == cur
// draws the new state exactly. Does not advance the tick count; no-op when the fixed tick is
// disabled (Retail profile / option off), so traces stay identical.
void JonesFixedTick_SyncToSimulation(void);

// Added: dev-only --draw-trace (Frame-Time.md). Opens a trace file every drawn frame writes one
// line into after the scene draw: tick, alpha, player and camera pose, three player joints and the
// active tracks. Inert unless a path was opened; works with the fixed tick off too.
bool JonesFixedTick_OpenDrawTrace(const char* pPath);
void JonesFixedTick_CloseDrawTrace(void);
void JonesFixedTick_TraceDraw(void);

// Snapshot and interpolation helpers (also used by the unit tests).
void JonesFixedTick_CaptureThing(JonesFixedTickThingState* pDst, const SithThing* pThing);
void JonesFixedTick_CaptureCamera(JonesFixedTickCameraState* pDst, const SithCamera* pCamera);
bool JonesFixedTick_BlendThing(const JonesFixedTickThingState* pPrev,
    JonesFixedTickThingState* pCur, SithThing* pThing, float alpha);
void JonesFixedTick_RestoreThing(const JonesFixedTickThingState* pCur, SithThing* pThing);
void JonesFixedTick_BlendCamera(const JonesFixedTickCameraState* pPrev,
    const JonesFixedTickCameraState* pCur, SithCamera* pCamera, float alpha);
void JonesFixedTick_RestoreCamera(const JonesFixedTickCameraState* pCur, SithCamera* pCamera);

// Added: resolve the sector a drawn camera pose lies in. Returns the sector containing pPos, walking
// from pFromSector at pFromPos through adjoins. Returns pFromSector when either sector argument is
// NULL, the positions are equal, or the walk is blocked before reaching pPos. Reads the world only;
// no simulation state changes.
SithSector* JonesFixedTick_ResolveCameraSector(SithSector* pFromSector, const rdVector3* pFromPos, const rdVector3* pPos);

void JonesFixedTick_LerpVector(rdVector3* pOut, const rdVector3* pA, const rdVector3* pB, float alpha);
void JonesFixedTick_LerpOrient(rdMatrix34* pOut, const rdMatrix34* pA, const rdMatrix34* pB, float alpha);

// Added: M9.22 interpolated animation helpers (also used by the unit tests).
void JonesFixedTick_CapturePuppet(JonesFixedTickPuppetState* pDst, const rdPuppet* pPuppet);
void JonesFixedTick_BlendPuppet(const JonesFixedTickPuppetState* pPrev,
    JonesFixedTickPuppetState* pCur, rdPuppet* pPuppet, float alpha);
void JonesFixedTick_RestorePuppet(const JonesFixedTickPuppetState* pCur, rdPuppet* pPuppet);

// Added: M9.24b. A track replaced, removed, appeared or looped between two ticks is a pose
// discontinuity. It is crossfaded in world space between the complete previous- and current-tick
// skeletons, so every drawn joint stays on the segment between the two tick poses. These predicates
// decide whether that is needed and possible; an impossible case snaps to the current tick.
bool JonesFixedTick_PuppetNeedsPoseCrossfade(const JonesFixedTickPuppetState* pPrev,
    const JonesFixedTickPuppetState* pCur);
bool JonesFixedTick_PuppetCanPoseCrossfade(const JonesFixedTickPuppetState* pPrev,
    const JonesFixedTickPuppetState* pCur);
void JonesFixedTick_BlendJointMatrix(rdMatrix34* pOut, const rdMatrix34* pPrev,
    const rdMatrix34* pCur, float alpha);

void JonesFixedTick_CaptureSurface(JonesFixedTickSurfaceState* pDst, const SithSurface* pSurface);
void JonesFixedTick_BlendSurface(const JonesFixedTickSurfaceState* pPrev,
    const JonesFixedTickSurfaceState* pCur, SithSurface* pSurface, float alpha);
void JonesFixedTick_RestoreSurface(const JonesFixedTickSurfaceState* pCur, SithSurface* pSurface);

void JonesFixedTick_CaptureSky(JonesFixedTickSkyState* pDst, const SithWorld* pWorld);
void JonesFixedTick_BlendSky(const JonesFixedTickSkyState* pPrev,
    const JonesFixedTickSkyState* pCur, SithWorld* pWorld, float alpha);
void JonesFixedTick_RestoreSky(const JonesFixedTickSkyState* pCur, SithWorld* pWorld);

void JonesFixedTick_CaptureSector(JonesFixedTickSectorState* pDst, const SithSector* pSector);
void JonesFixedTick_BlendSector(const JonesFixedTickSectorState* pPrev,
    const JonesFixedTickSectorState* pCur, SithSector* pSector, float alpha);
void JonesFixedTick_RestoreSector(const JonesFixedTickSectorState* pCur, SithSector* pSector);

// Added: blends a value that wraps at period, choosing the short path across a wrap.
float JonesFixedTick_LerpWrapped(float prev, float cur, float alpha, float period);

void JonesFixedTick_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // JONES3D_JONESFIXEDTICK_H
