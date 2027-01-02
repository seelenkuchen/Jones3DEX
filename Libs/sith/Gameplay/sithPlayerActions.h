#ifndef SITH_SITHPLAYERACTIONS_H
#define SITH_SITHPLAYERACTIONS_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>
#include <sith/Main/sithMain.h>
#include <std/types.h>

J3D_EXTERN_C_START

extern int sithPlayerActions_g_jewelFlyingPuppetTrackNum;
// extern int sithPlayerActions_g_jewelFlyingPuppetTrackNum ;

extern SithSurface* sithPlayerActions_g_pCurHitLedgeSurface;
// extern SithSurface *sithPlayerActions_g_pCurHitLedgeSurface;

extern rdFace* sithPlayerActions_g_pCurHitLedgeModelFace;
// extern rdFace *sithPlayerActions_g_pCurHitLedgeModelFace;

extern rdModel3* sithPlayerActions_g_pCurHitLedgeModel;
// extern rdModel3 *sithPlayerActions_g_pCurHitLedgeModel;

extern SithThing* sithPlayerActions_g_pPlasma;
// Added: the last Activate press time, public so a test can start from a known guard window.
extern uint32_t sithPlayerActions_msecCurActivateTime;
// extern SithThing *sithPlayerActions_g_pPlasma;

extern int sithPlayerActions_g_bJewelFlying;
// extern int sithPlayerActions_g_bJewelFlying;

extern int sithPlayerActions_g_bPlayerInvisible;
// extern int sithPlayerActions_g_bPlayerInvisible;

extern SithSurface* sithPlayerActions_g_pChalkWriteSurf;
// extern SithSurface *sithPlayerActions_g_pChalkWriteSurf;

extern rdVector3 sithPlayerActions_g_chalkWritePos;
// extern rdVector3 sithPlayerActions_g_chalkWritePos;

extern SithSector* sithPlayerActions_g_pChalkWriteSector;
// extern SithSector *sithPlayerActions_g_pChalkWriteSector;

int J3DAPI sithPlayerActions_Activate(SithThing* pPlayer);

// Added: what an activation press would act on. The query runs the same guard, eligibility and
// collision search as Activate but sends no message and leaves the collision scratch unchanged, so
// a presentation prompt and the press cannot disagree. Activate is the one that acts on it.
typedef enum eSithPlayerActionsTargetKind
{
    SITHPLAYERACTIONS_TARGET_NONE = 0,
    SITHPLAYERACTIONS_TARGET_SURFACE,
    SITHPLAYERACTIONS_TARGET_THING,
} SithPlayerActionsTargetKind;

typedef struct sSithPlayerActionsTarget
{
    SithPlayerActionsTargetKind kind;
    SithSurface* pSurface; // valid for SITHPLAYERACTIONS_TARGET_SURFACE
    SithThing* pThing;     // valid for SITHPLAYERACTIONS_TARGET_THING
} SithPlayerActionsTarget;

// Returns 1 and fills pTarget when a press of Activate would act on a COG-linked surface or
// non-movable thing. Returns 0, with pTarget zeroed, when it would not: the 500 ms repeat window,
// a drawn weapon, the chalk or raft patch-kit item, AI target rules or no hit. pTarget must not be
// NULL. The call changes no game or collision state.
int sithPlayerActions_QueryActivateTarget(SithThing* pThing, SithPlayerActionsTarget* pTarget);

void J3DAPI sithPlayerActions_MoveToPlayerPosition(SithThing* pThing, size_t playerNum);
int J3DAPI sithPlayerActions_HasActiveWeapon(SithThing* pThing);

void J3DAPI sithPlayerActions_PushItem(SithThing* pThing, SithThing* pItem, const rdVector3* pDirection);
void J3DAPI sithPlayerActions_PullItem(SithThing* pThing, SithThing* pItem, const rdVector3* pDirection);

int J3DAPI sithPlayerActions_CanPullUp(SithThing* pThing);
void J3DAPI sithPlayerActions_ClimbPullUp(SithThing* pThing);

void J3DAPI sithPlayerActions_CenterOnClimbSurface(SithThing* pThing, const SithSurface* pSurface); // Centers player on climb surface and moves player to climb surface sector. No thing attachment to climb surface is made 
int J3DAPI sithPlayerActions_FindAndAttachToClimbWall(SithThing* pThing); // Finds climb world surfaces, attaches to it and makes climb mount animation
void J3DAPI sithPlayerActions_ClimbMove(SithThing* pThing, SithSurface* pSurf, int direction);
void J3DAPI sithPlayerActions_UnmountWall(SithThing* pThing, int trackNum);

// Added: what the 1 m and 2 m climb tests found. The original functions pass no probe and keep
// their old results; the easier-moves climb alignment probes from other positions and reads the
// accepted face's world normal, hit distance and the climbed surface or thing.
typedef struct sSithPlayerActionsClimbProbe
{
    int bHasNormal;        // an accepted face has a world-space normal
    rdVector3 normal;      // world-space normal of the accepted face when bHasNormal
    float distance;        // hit distance along the probe direction, -1 when refused
    SithSurface* pHitSurface; // accepted world surface, or NULL
    SithThing* pHitThing;     // accepted thing, or NULL
} SithPlayerActionsClimbProbe;

// Added: the shared 1 m and 2 m climb tests behind sithPlayerActions_CanClimbOn1m/2m. pBasePos,
// pBaseSector and pDirection are the probe base, its sector and the search direction; the
// original passes pThing's own. pProbe may be NULL. Returns 1 when climbable, 0 otherwise, with
// the same result and side effects as before for the original arguments.
int J3DAPI sithPlayerActions_CanClimbOn1mEx(SithThing* pThing, const rdVector3* pBasePos,
    SithSector* pBaseSector, const rdVector3* pDirection, SithPlayerActionsClimbProbe* pProbe);
int J3DAPI sithPlayerActions_CanClimbOn2mEx(SithThing* pThing, const rdVector3* pBasePos,
    SithSector* pBaseSector, const rdVector3* pDirection, SithPlayerActionsClimbProbe* pProbe);
int J3DAPI sithPlayerActions_CanClimbOn1m(SithThing* pThing);
void J3DAPI sithPlayerActions_ClimbOn1m(SithThing* pThing);

int J3DAPI sithPlayerActions_CanClimbOn2m(SithThing* pThing);
void J3DAPI sithPlayerActions_ClimbOn2m(SithThing* pThing);

// Returns
// 0 - none or unable to move (due to weapon other surfaces/things blocking the move)
// 1 - climb wall
// 2 - hang ledge
// 3 - angled climb wall 
int J3DAPI sithPlayerActions_CheckClimbDownWall(SithThing* pThing);
void J3DAPI sithPlayerActions_ClimbDownToClimb(SithThing* pThing, int bLedge); // Climb down to climb surface
void J3DAPI sithPlayerActions_ClimbDownToHang(SithThing* pThing); // Climb down to hang surface

float J3DAPI sithPlayerActions_FindLedge(SithThing* pThing, const rdVector3* pPYR, SithSurface** ppLedgeSurf, rdFace** ppLedgeThingFace, rdModel3Mesh** ppLedgeThingMesh, SithThing** ppLedgeThing);

// Added: the detail the easier-moves ledge help reads from the shared ledge probe.
typedef struct sSithPlayerActionsLedgeProbe
{
    int bFacingAccepted;   // a ledge passed the facing dot
    int bModelFaceRecorded; // a model face was remembered before its facing test failed
    int bGroundRefused;    // a ledge passed facing but the ground below refused it
} SithPlayerActionsLedgeProbe;

// Added: the shared ledge finder behind sithPlayerActions_FindLedge and sithMoveAssist_FindLedge.
// pBasePos is the probe base position (the original passes pThing->pos), pBaseSector the sector
// at pBasePos (the original passes pThing->pInSector), minDot the smallest facing dot (the
// original 0.949f; >= for surfaces, > for model faces) and bStopMovement whether a ledge hit may
// reset the thing's movement (the original passes 1). pProbe may be NULL. The original call gives
// the same outcome and side effects as before.
float J3DAPI sithPlayerActions_FindLedgeEx(SithThing* pThing, const rdVector3* pPYR,
    const rdVector3* pBasePos, SithSector* pBaseSector, float minDot, int bStopMovement,
    SithSurface** ppLedgeSurf, rdFace** ppLedgeThingFace, rdModel3Mesh** ppLedgeThingMesh,
    SithThing** ppLedgeThing, SithPlayerActionsLedgeProbe* pProbe);

// Added: the height of a ledge's top edge: of a surface in the world, of a thing's face relative to
// the thing's position.
float J3DAPI sithPlayerActions_GetLedgeSurfaceGrabPosZ(const SithSurface* pLedgeSurf);
float J3DAPI sithPlayerActions_GetLedgeThingGrabPosZ(const SithThing* pThing, const rdFace* pFace, const rdModel3Mesh* pMesh);

int J3DAPI sithPlayerActions_GrabLedge(SithThing* pThing, float distance, SithSurface* pLedgeSurf, rdFace* pLedgeThingFace, const rdModel3Mesh* pLedgeThingMesh, SithThing* pLedgeThing);

void J3DAPI sithPlayerActions_Jump(SithThing* pThing, float speedFactor, int jumpDirection);
void J3DAPI sithPlayerActions_LeapForward(SithThing* pThing);
void J3DAPI sithPlayerActions_JumpForward(SithThing* pThing);
void J3DAPI sithPlayerActions_HopLeft(SithThing* pThing);
void J3DAPI sithPlayerActions_HopRight(SithThing* pThing);
void J3DAPI sithPlayerActions_JumpRollBack(SithThing* pThing);
void J3DAPI sithPlayerActions_JumpRollForward(SithThing* pThing);
void J3DAPI sithPlayerActions_StrafeLeft(SithThing* pThing);
void J3DAPI sithPlayerActions_StrafeRight(SithThing* pThing);

// Added: the original sidestep's duration, measured from the StrafeLeft animation at normal
// playback speed (frames / fps), in seconds. Falls back to a fixture value without a puppet class.
float J3DAPI sithPlayerActions_GetSidestepTime(const SithThing* pThing);
// Added: the ground speed one timed step covers 0.1 units with, at the current sidestep playback
// rate (twice as fast while the Modern target lock is held).
float J3DAPI sithPlayerActions_GetTimedStepSpeed(const SithThing* pThing);

// Added: one shared Modern timed step over 0.1 units, forward or backward, through the normal
// ground movement. It plays the walk or walk-back animation, blocks other moves until it finishes,
// then returns to standing.
void J3DAPI sithPlayerActions_StartTimedStep(SithThing* pThing, bool bBackward);
// Added: the locked backpedal. It keeps the same timed-step movement and walk-back animation but
// has no end time; it runs until StopTimedStep, at the locked sidestep ground speed.
void J3DAPI sithPlayerActions_StartBackpedal(SithThing* pThing);
void J3DAPI sithPlayerActions_StopTimedStep(SithThing* pThing);
void J3DAPI sithPlayerActions_CancelTimedStep(void);
// Added: advances a running step one frame before the physics step. Called every player frame.
void J3DAPI sithPlayerActions_UpdateTimedStep(SithThing* pThing, float secDeltaTime);
bool J3DAPI sithPlayerActions_IsTimedStepActive(void);
bool J3DAPI sithPlayerActions_IsBackpedalActive(void);
// Added: true when a finite step has reached its distance and will end on the next update.
bool J3DAPI sithPlayerActions_IsTimedStepFinishing(void);
// Added: true when the last finite timed step was refused or ended blocked (wall or ledge).
bool J3DAPI sithPlayerActions_WasTimedStepBlocked(void);
// Added: ends a finite step for the slow walk hand-over. Forward opens the walk without a stand
// frame; bContinuous true keeps the step as the continuous backward walk.
void J3DAPI sithPlayerActions_HandOverTimedStep(SithThing* pThing, bool bContinuous);

// Added: playback rate for the sidestep force move. 2.0 while the local player holds the Modern
// target lock (the step covers its original distance in half the time); 1.0 otherwise.
float J3DAPI sithPlayerActions_GetSidestepPlaybackSpeed(const SithThing* pThing);
void J3DAPI sithPlayerActions_HopBack(SithThing* pThing);
void J3DAPI sithPlayerActions_JumpStart(SithThing* pThing);

void J3DAPI sithPlayerActions_Stand2Crawl(SithThing* pThing);
void J3DAPI sithPlayerActions_Crawl2Stand(SithThing* pThing);

// Added: whether nothing is in the way of distance above pThing, with its own collision size.
// Crawl2Stand asks for 0.115 from the crawl position.
bool J3DAPI sithPlayerActions_HasRoomToStand(SithThing* pThing, float distance);
void J3DAPI sithPlayerActions_MoveToCrawlPosition(SithThing* pThing);

/**
 * Checks if there is a valid walkable floor/surface or standable thing at the specified position that the player can move to.
 * Performs collision detection and surface angle validation to determine movement feasibility.
 *
 * @param pThing - The player/actor thing attempting to move
 * @param pPos   - The target position to check for valid floor
 * @param pbSurfaceChange (Optional) -  Output parameter: set to 1 if moving would change the surface/standable thing
 *                       the player is currently attached to, 0 if no change
 *
 * @return floor status:
 *         0 - No valid floor surface found (no world surface found, no standable thing found, slope or steep floor, blocked, lava, cliff wall, running in direction away of descending surface/ slope / wall)
 *         1 - Valid floor found  (walkable world surface or standable thing)
 *         2 - Non-floor world surface found (no sector found or tilted surface < 51 deg from vertical)
 *         3 - Ascending floor slope surface or non-floor steep surface (wall, cliff) found in direction of running movement (only returned when player is running)
 *             Note when running in the same direction as surface (away) e.g.: descending slope, 0 is returned instead
 */
int J3DAPI sithPlayerActions_CheckFloorAtPos(SithThing* pThing, rdVector3* pPos, int* pbSurfaceWillChange);

void sithPlayerActions_StartInvisibility(void);
void sithPlayerActions_EndInvisibility(void);
int sithPlayerActions_IsInvisible(void);

int sithPlayerActions_StartJewelFlying(void);
void J3DAPI sithPlayerActions_EnableJewelFlying(SithThing* pPlasma);
void J3DAPI sithPlayerActions_DisableJewelFlying();

void J3DAPI sithPlayerActions_QuickTurnLeft(SithThing* pThing); // Added from debug
void J3DAPI sithPlayerActions_QuickTurnRight(SithThing* pThing); // Added from debug

void sithPlayerActions_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // SITH_SITHPLAYERACTIONS_H
