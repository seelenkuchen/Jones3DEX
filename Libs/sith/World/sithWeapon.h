#ifndef SITH_SITHWEAPON_H
#define SITH_SITHWEAPON_H
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>
#include <sith/Main/sithMain.h>

#include <std/types.h>
#include <std/General/stdConffile.h>

J3D_EXTERN_C_START

#define SITHWEAPON_HOLSTWEWHIP   1
#define SITHWEAPON_HOLSTERPISTOL 2
#define SITHWEAPON_HOLSTERBACK   3

#define SITHWEAPON_CFG_GAMEPLAY_BLOODSPLATTER                       "gameplay.bloodSplatter"
#define SITHWEAPON_CFG_GAMEPLAY_QUICKWHIP                           "gameplay.quickWhip"
#define SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_ENABLED   "engine.renderer.vfx.weapon.fireFlash.enabled"
#define SITHWEAPON_CFG_ENGINERENDERER_VFX_WEAPONFIREFLASH_THRESHOLD "engine.renderer.vfx.weapon.fireFlash.ambientThreshold"

#define SITHWEAPON_NOWEAPONSELECTED   -1
#define SITHWEAPON_NOWEAPONDESELECTED -1

void sithWeapon_Open(void);
void sithWeapon_Close(void); // Added

void J3DAPI sithWeapon_InitalizeActorWeapon(SithThing* pThing);
void J3DAPI sithWeapon_UpdateActorWeapon(SithThing* pThing);
void J3DAPI sithWeapon_Update(SithThing* pThing, float secDeltaTime);

int J3DAPI sithWeapon_SelectWeapon(SithThing* pThing, SithWeaponId typeId);

int J3DAPI sithWeapon_ParseArg(const StdConffileArg* pArg, SithThing* pThing, int adjNum);

void J3DAPI sithWeapon_DamageWeapon(SithThing* pThing, const SithThing* pPurpetrator, float damage);
int J3DAPI sithWeapon_ThingCollisionHandler(SithThing* pWeapon, SithThing* pThing, SithCollision* pCollision, int a5);
int J3DAPI sithWeapon_SurfaceCollisionHandler(SithThing* pThing, SithSurface* pSurf, SithCollision* pStack);

void J3DAPI sithWeapon_DestroyWeapon(SithThing* pWeapon);
SithThing* J3DAPI sithWeapon_CreateWeaponExplosion(SithThing* pWeapon, SithThing* pExplosionTemplate, const rdVector3* pDir, int bRotate);

float sithWeapon_GetMountWait(void);
void J3DAPI sithWeapon_SetMountWait(float secWait);

void J3DAPI sithWeapon_SetFireWait(SithThing* pThing, float waitTime);
void J3DAPI sithWeapon_SetAimWait(SithThing* pThing, float waitTime);

void J3DAPI sithWeapon_ActivateWeapon(SithThing* pThing, SithCog* pCog, float waitTime);
float J3DAPI sithWeapon_DeactivateWeapon(SithThing* pThing);

int J3DAPI sithWeapon_ProcessWeaponControls(SithThing* pThing, float secDeltaTime);

void J3DAPI sithWeapon_DeselectWeapon(SithThing* pThing);
int sithWeapon_IsLocalPlayerUnableToUseWeapon(void); // Added: shared with the weapon wheel's allowed state
int J3DAPI sithWeapon_IsMountingWeapon(const SithThing* pThing);
int J3DAPI sithWeapon_HasWeaponSelected(const SithThing* pThing);

SithThing* J3DAPI sithWeapon_WeaponFire(SithThing* pShooter, const SithThing* pProjectileTemplate, const rdVector3* pFireDir, rdVector3* pFirePos, tSoundHandle hFireSnd, SithPuppetSubMode submode, float extra, SithFireProjectileFlags projectileFlags, float secDeltaTime);
int J3DAPI sithWeapon_GetAimOrient(rdMatrix34* pOutOrient, SithThing* pShooter, const rdMatrix34* pStartOrient, const rdVector3* pFireOffset, float autoAimFovX, float autoAimFovZ);
SithThing* J3DAPI sithWeapon_FireProjectile(SithThing* pShooter, const SithThing* pProjectile, tSoundHandle hFireSnd, SithPuppetSubMode submode, rdVector3* pFireOffset, rdVector3* pAimError, float extra, SithFireProjectileFlags flags, float autoAimFovX, float autoAimFovZ);

void J3DAPI sithWeapon_DeactivateCurrentWeapon(SithThing* pThing);

// Added: how a next/previous weapon key resolves a press. The key handlers and the quick-select
// queries share this decision, so the display and the press read the same weapon list and guards.
typedef enum eSithWeaponSelectAction
{
    SITHWEAPON_SELECTACTION_NOTFOUND = 0, // no weapon to select; the key changes nothing
    SITHWEAPON_SELECTACTION_DESELECT,     // the key puts the current weapon away
    SITHWEAPON_SELECTACTION_SELECT,       // the key asks sithWeapon_SelectWeapon for weaponID
} SithWeaponSelectAction;

typedef struct sSithWeaponSelectDecision
{
    SithWeaponSelectAction action;
    SithWeaponId weaponID; // SELECT: the weapon to pass to sithWeapon_SelectWeapon
} SithWeaponSelectDecision;

// Added: decides what a next (bNext true) or previous (bNext false) weapon key does for a player
// thing, using weaponInHand as the weapon in hand and lastWeapon as the last player weapon,
// without changing anything. The caller still runs the action and keeps its return value.
void J3DAPI sithWeapon_DecideWeaponSelect(const SithThing* pThing, int bNext, SithWeaponId weaponInHand, SithWeaponId lastWeapon, SithWeaponSelectDecision* pOut);

// Added: what a next/previous weapon key would leave in hand for the quick-select display: the
// weapon it would draw, SITHWEAPON_NO_WEAPON when it would put the current weapon away, or the
// current weapon id when it would change nothing. While a weapon change is in progress it answers
// as if that change had finished (the selected weapon is in hand and a deselected player weapon
// becomes the last weapon). It changes no state.
SithWeaponId J3DAPI sithWeapon_QueryWeaponSelect(const SithThing* pThing, int bNext);

int J3DAPI sithWeapon_SelectNextWeapon(SithThing* pThing);
int J3DAPI sithWeapon_SelectPreviousWeapon(SithThing* pThing);

void J3DAPI sithWeapon_SetWeaponModel(SithThing* pThing, SithWeaponId weaponID);

void J3DAPI sithWeapon_ResetWeaponModel(SithThing* pThing);
void J3DAPI sithWeapon_SetHolsterModel(SithThing* pThing, SithWeaponId weaponID, signed int meshNum);
void J3DAPI sithWeapon_ResetHolsterModel(SithThing* pThing, int holsterNum);

bool sithWeapon_IsBloodSplatterEnabled(void); // Added
void J3DAPI sithWeapon_EnableBloodSplatter(bool bEnable); // Added, found in debug version

void J3DAPI sithWeapon_SendMessageAim(SithThing* pThing, int bAim);
void J3DAPI sithWeapon_SetActorKilledCallback(SithWeaponActorKilledCallback pfCallback);
int J3DAPI sithWeapon_IsAiming(SithThing* pThing);

SithWeaponId sithWeapon_GetLastWeapon(void);
void J3DAPI sithWeapon_SetLastWeapon(SithWeaponId weaponNum);

float J3DAPI sithWeapon_GetWeaponMaxAimDistance(SithWeaponId weaponId);
float J3DAPI sithWeapon_GetWeaponCollideSize(SithWeaponId typeId);

int J3DAPI sithWeapon_Save(tFileHandle fh);
int J3DAPI sithWeapon_Restore(tFileHandle fh);

SithWeaponId J3DAPI sithWeapon_GetWeaponForControlKey(SithControlFunction keyID);

// Added: the select key that picks this weapon, the inverse of sithWeapon_GetWeaponForControlKey.
// Returns -1 when no select key maps to the weapon.
SithControlFunction J3DAPI sithWeapon_GetControlKeyForWeapon(SithWeaponId weaponID);

SithThing* J3DAPI sithWeapon_FireProjectileEx(SithThing* pShooter, const SithThing* pProjectile, tSoundHandle hSndFire, SithPuppetSubMode submode, rdVector3* pFirePos, const rdVector3* pTargetPos, float extra, SithFireProjectileFlags flags, float autoAinFovX, float autoAimFovZ, const rdVector3* pFireOffset, int bUseFireOffset);
void J3DAPI sithWeapon_CreateWeaponFireFx(SithThing* pThing, rdVector3* pos);
SithThing* J3DAPI sithWeapon_WeaponFireProjectile(SithThing* pShooter, const SithThing* pProjectileTemplate, const rdVector3* pFireDir, rdVector3* pFirePos, tSoundHandle hFireSnd, SithPuppetSubMode submode, float extra, SithFireProjectileFlags flags, float secDeltaTime);
int J3DAPI sithWeapon_ActivateWhip(SithThing* pThing, SithCog* pCog);

// Added: 1 when a press of the activation key would start a whip swing (*pbSwing = 1) or whip
// climb (*pbSwing = 0) right now, 0 otherwise. It uses the press's own guards (whip drawn, the
// activation wait passed, not already activated, the inventory flag, moveStatus at most RUNNING,
// controls enabled) and the same target choice, and changes no state.
int J3DAPI sithWeapon_QueryWhipPress(const SithThing* pThing, int* pbSwing);

// Added: the Modern quick whip option (W10d). It defaults off in a non-QOL build, where the
// setter does nothing and sithWeapon_IsQuickWhipEnabled always returns 0. The whip's own select
// key (keyboard 1) quick-whips at a swing or climb target and otherwise selects the whip; a
// select press queued by the weapon wheel only selects the whip and never quick-whips.
void J3DAPI sithWeapon_SetQuickWhipEnabled(int bEnabled);
int sithWeapon_IsQuickWhipEnabled(void);

// Added: all the quick whip availability conditions. Returns 1 when the quick whip binding would
// act, wherever the whip can be used normally, with or without a target. The optional outputs
// report the target and kind at a whip-aim point and stay empty elsewhere. It changes no state.
int J3DAPI sithWeapon_CanQuickWhip(SithThing* pThing, SithThing** ppTarget, int* pbSwing);

void sithWeapon_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // SITH_SITHWEAPON_H
