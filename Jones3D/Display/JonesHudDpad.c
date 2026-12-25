// Added: the D-pad display's cached state and fade timing; see JonesHudDpad.h. It reads what Indy
// carries and what each quick button does through sithQuickSelect and the active HUD state, so the
// overlay shows the carried items steady while the real presses keep their own rules. In Fade mode
// its unused state rests at the health indicator's level. It changes no simulation state.
#include "JonesHudDpad.h"

#include <Jones3D/Display/JonesHud.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h> // Added: the wheel slots' active state
#include <Jones3D/Play/jonesCog.h>

#include <sith/Gameplay/sithInventory.h>
#include <sith/Gameplay/sithPlayer.h>
#include <sith/Gameplay/sithPlayerControls.h>
#include <sith/Gameplay/sithQuickSelect.h>
#include <sith/Gameplay/sithTime.h>
#include <sith/Gameplay/sithWeaponSlots.h>

#include <std/General/stdConfig.h>

#include <string.h>

// Added: fade timings in milliseconds of game time, the clock menus and pause stop.
#define JONESHUDPAD_FADE_IN_MS  120u
#define JONESHUDPAD_HOLD_MS     3000u
#define JONESHUDPAD_FADE_OUT_MS 500u

static JonesHudDpadMode JonesHudDpad_mode = J3D_QOL_VALUE(JONESHUD_DPADMODE_FADE,
    JONESHUD_DPADMODE_OFF);
static JonesHudDpadState JonesHudDpad_state;
static JonesHudDpadState JonesHudDpad_lastState;
static bool JonesHudDpad_bHasLastSnapshot = false;
static bool JonesHudDpad_bHidden = false;
static bool JonesHudDpad_bShowing = false;
static float JonesHudDpad_opacity = 0.0f;
static float JonesHudDpad_fadeInStartOpacity = 0.0f;
static uint32_t JonesHudDpad_msecTrigger = 0;

static JonesHudDpadMode JonesHudDpad_DefaultMode(void)
{
    return J3D_QOL_VALUE(JONESHUD_DPADMODE_FADE, JONESHUD_DPADMODE_OFF);
}

static JonesHudDpadMode JonesHudDpad_ParseMode(const char* pValue)
{
    if ( pValue )
    {
        if ( strcmp(pValue, "off") == 0 )
        {
            return JONESHUD_DPADMODE_OFF;
        }
        if ( strcmp(pValue, "fade") == 0 )
        {
            return JONESHUD_DPADMODE_FADE;
        }
        if ( strcmp(pValue, "always") == 0 )
        {
            return JONESHUD_DPADMODE_ALWAYS;
        }
    }

    return JonesHudDpad_DefaultMode();
}

static const char* JonesHudDpad_ModeName(JonesHudDpadMode mode)
{
    switch ( mode )
    {
        case JONESHUD_DPADMODE_OFF:    return "off";
        case JONESHUD_DPADMODE_ALWAYS: return "always";
        default:                       return "fade";
    }
}

static bool JonesHudDpad_SlotEquals(const JonesHudDpadSlot* pA, const JonesHudDpadSlot* pB)
{
    return pA->assignedInventoryId == pB->assignedInventoryId
        && pA->inventoryId == pB->inventoryId
        && pA->count == pB->count
        && pA->bAvailable == pB->bAvailable
        && pA->bInHand == pB->bInHand;
}

static bool JonesHudDpad_StateEquals(const JonesHudDpadState* pA,
    const JonesHudDpadState* pB)
{
    return JonesHudDpad_SlotEquals(&pA->lighter, &pB->lighter)
        && JonesHudDpad_SlotEquals(&pA->health, &pB->health)
        && JonesHudDpad_SlotEquals(&pA->previousWeapon, &pB->previousWeapon)
        && JonesHudDpad_SlotEquals(&pA->nextWeapon, &pB->nextWeapon)
        && JonesHudDpad_SlotEquals(&pA->weaponInHand, &pB->weaponInHand);
}

static float JonesHudDpad_OpacityAt(uint32_t msecNow)
{
    if ( !JonesHudDpad_bShowing )
    {
        return 0.0f;
    }

    const float rest = JonesHud_GetHealthIndicatorRestAlpha();
    const uint32_t elapsed = msecNow - JonesHudDpad_msecTrigger;
    if ( elapsed < JONESHUDPAD_FADE_IN_MS )
    {
        const float t = (float)elapsed / (float)JONESHUDPAD_FADE_IN_MS;
        return JonesHudDpad_fadeInStartOpacity
            + (1.0f - JonesHudDpad_fadeInStartOpacity) * t;
    }

    if ( elapsed < JONESHUDPAD_HOLD_MS )
    {
        return 1.0f;
    }

    if ( elapsed < JONESHUDPAD_HOLD_MS + JONESHUDPAD_FADE_OUT_MS )
    {
        const float t = (float)(elapsed - JONESHUDPAD_HOLD_MS)
            / (float)JONESHUDPAD_FADE_OUT_MS;
        return 1.0f - (1.0f - rest) * t;
    }

    return rest;
}

static void JonesHudDpad_Trigger(uint32_t msecNow, float curOpacity)
{
    JonesHudDpad_bShowing           = true;
    JonesHudDpad_msecTrigger        = msecNow;
    JonesHudDpad_fadeInStartOpacity = curOpacity;
}

static JonesHudDpadSlot JonesHudDpad_TakeAssignedSlot(SithThing* pThing,
    SithWeaponSlot slot, SithWeaponId inHand)
{
    JonesHudDpadSlot out;
    memset(&out, 0, sizeof(out));

    const SithWeaponId weapon = sithWeaponSlots_Get(slot);
    out.assignedInventoryId = (int)weapon;
    if ( !sithWeaponSlots_IsValidWeapon(weapon)
        || sithInventory_GetInventory(pThing, weapon) == 0.0f )
    {
        return out; // free or not owned: shown empty
    }

    out.inventoryId = (int)weapon;
    out.bInHand = weapon == inHand;
    // owned but unavailable is dimmed; temporary disabling stays at full strength.
    out.bAvailable = out.bInHand
        || sithInventory_IsInventoryAvailableOrDisabled(pThing, weapon) != 0;
    return out;
}

static JonesHudDpadState JonesHudDpad_TakeSnapshot(SithThing* pThing)
{
    JonesHudDpadState snapshot;
    memset(&snapshot, 0, sizeof(snapshot));

    const bool bLighterInHand = sithQuickSelect_IsLighterInHand(pThing);
    // the display shows a temporarily disabled lighter as normal.
    const bool bCarriesLighter = sithQuickSelect_CarriesLighter(pThing);
    if ( bCarriesLighter || bLighterInHand )
    {
        snapshot.lighter.inventoryId = SITHWEAPON_ZIPPO;
    }
    snapshot.lighter.bAvailable = bCarriesLighter || bLighterInHand;
    snapshot.lighter.bInHand    = bLighterInHand;

    // the display shows a temporarily disabled health item as normal.
    const int healthItem = sithQuickSelect_GetCarriedHealthItem(pThing);
    snapshot.health.inventoryId = healthItem;
    if ( healthItem )
    {
        const float amount = sithInventory_GetInventory(pThing, healthItem);
        snapshot.health.count = amount > 0.0f ? (int)amount : 0;
        snapshot.health.bAvailable = true;
    }

    const SithWeaponId inHand = sithQuickSelect_GetWeaponInHand(pThing);
    snapshot.weaponInHand.inventoryId  = (int)inHand;
    snapshot.weaponInHand.bAvailable   = inHand != SITHWEAPON_NO_WEAPON;
    snapshot.weaponInHand.bInHand      = inHand != SITHWEAPON_NO_WEAPON;

    if ( JonesWeaponWheelGame_IsPadActive() ) // Added: assigned slots only for the pad part
    {
        snapshot.previousWeapon = JonesHudDpad_TakeAssignedSlot(pThing,
            SITHWEAPONSLOT_LEFT, inHand);
        snapshot.nextWeapon = JonesHudDpad_TakeAssignedSlot(pThing,
            SITHWEAPONSLOT_RIGHT, inHand);
    }
    else if ( JonesHudDpad_bHasLastSnapshot
        && JonesHudDpad_lastState.previousWeapon.assignedInventoryId == 0
        && JonesHudDpad_lastState.nextWeapon.assignedInventoryId == 0
        && sithQuickSelect_AreWeaponsDisabled(pThing) )
    {
        // Added: keep the arms steady while the game temporarily disables the weapons.
        snapshot.previousWeapon = JonesHudDpad_lastState.previousWeapon;
        snapshot.nextWeapon     = JonesHudDpad_lastState.nextWeapon;
    }
    else
    {
        const SithWeaponId previous = sithQuickSelect_GetPreviousWeapon(pThing);
        snapshot.previousWeapon.inventoryId = (int)previous;
        snapshot.previousWeapon.bAvailable  = previous != SITHWEAPON_NO_WEAPON
            && previous != inHand;

        const SithWeaponId next = sithQuickSelect_GetNextWeapon(pThing);
        snapshot.nextWeapon.inventoryId = (int)next;
        snapshot.nextWeapon.bAvailable  = next != SITHWEAPON_NO_WEAPON && next != inHand;
    }

    return snapshot;
}

static bool JonesHudDpad_IsHidden(const SithThing* pThing)
{
    if ( !pThing
        || pThing->type != SITH_THING_PLAYER
        || !pThing->thingInfo.actorInfo.pPlayer
        || (pThing->flags & (SITH_TF_DYING | SITH_TF_DESTROYED)) != 0 )
    {
        return true;
    }

    // Added: the game hides its own HUD during level fades and with the console's hud off.
    if ( jonesCog_g_bShowHealthHUD == 0 )
    {
        return true;
    }

    // Added: ordinary moves such as climbing, whip swinging, picking up and pushing disable the
    // controls while the health indicator stays visible, so they do not hide the display.
    if ( sithPlayerControls_g_bCutsceneMode
        || JonesHud_IsOverlaySuppressed() )
    {
        return true;
    }

    return (pThing->moveInfo.physics.flags
        & (SITH_PF_JEEP | SITH_PF_RAFT | SITH_PF_MINECAR)) != 0;
}

JonesHudDpadMode JonesHudDpad_LoadConfig(void)
{
    JonesHudDpadMode mode = JonesHudDpad_DefaultMode();
    if ( stdConfig_HasStarted() )
    {
        char aValue[16] = { 0 };
        (void)stdConfig_GetString(JONESHUD_CFG_HUD_DPADDISPLAY, aValue, sizeof(aValue), "fade");
        mode = JonesHudDpad_ParseMode(aValue);
    }

    JonesHudDpad_mode = J3D_QOL_VALUE(mode, JONESHUD_DPADMODE_OFF);
    JonesHudDpad_Reset();
    return JonesHudDpad_mode;
}

void JonesHudDpad_SetMode(JonesHudDpadMode mode)
{
    if ( (int)mode < JONESHUD_DPADMODE_OFF || (int)mode > JONESHUD_DPADMODE_ALWAYS )
    {
        mode = JonesHudDpad_DefaultMode();
    }

    mode = J3D_QOL_VALUE(mode, JONESHUD_DPADMODE_OFF);
    if ( mode == JonesHudDpad_mode )
    {
        return;
    }

    JonesHudDpad_mode = mode;
    JonesHudDpad_Reset();

    if ( stdConfig_HasStarted() )
    {
        (void)stdConfig_SetString(JONESHUD_CFG_HUD_DPADDISPLAY,
            JonesHudDpad_ModeName(JonesHudDpad_mode));
    }
}

JonesHudDpadMode JonesHudDpad_GetMode(void)
{
    return JonesHudDpad_mode;
}

void JonesHudDpad_Reset(void)
{
    memset(&JonesHudDpad_state, 0, sizeof(JonesHudDpad_state));
    memset(&JonesHudDpad_lastState, 0, sizeof(JonesHudDpad_lastState));
    JonesHudDpad_bHasLastSnapshot   = false;
    JonesHudDpad_bHidden            = false;
    JonesHudDpad_bShowing           = false;
    JonesHudDpad_opacity            = 0.0f;
    JonesHudDpad_fadeInStartOpacity = 0.0f;
    JonesHudDpad_msecTrigger        = 0;
}

void JonesHudDpad_Update(void)
{
    if ( JonesHudDpad_mode == JONESHUD_DPADMODE_OFF )
    {
        return;
    }

    SithThing* pThing = sithPlayer_g_pLocalPlayerThing;
    if ( JonesHudDpad_IsHidden(pThing) )
    {
        JonesHudDpad_bHidden = true;
        JonesHudDpad_opacity = 0.0f;
        return;
    }

    const bool bWasHidden = JonesHudDpad_bHidden;
    JonesHudDpad_bHidden = false;
    const uint32_t msecNow = sithTime_g_msecGameTime;
    JonesHudDpad_state = JonesHudDpad_TakeSnapshot(pThing);

    const bool bChanged = !JonesHudDpad_bHasLastSnapshot
        || !JonesHudDpad_StateEquals(&JonesHudDpad_state, &JonesHudDpad_lastState);
    JonesHudDpad_lastState = JonesHudDpad_state;
    JonesHudDpad_bHasLastSnapshot = true;

    if ( JonesHudDpad_mode == JONESHUD_DPADMODE_ALWAYS )
    {
        JonesHudDpad_opacity = 1.0f;
        return;
    }

    if ( bChanged )
    {
        const float curOpacity = bWasHidden ? 0.0f : JonesHudDpad_OpacityAt(msecNow);
        JonesHudDpad_Trigger(msecNow, curOpacity);
    }

    JonesHudDpad_opacity = JonesHudDpad_OpacityAt(msecNow);
}

void JonesHudDpad_NotifyPress(void)
{
    if ( JonesHudDpad_mode != JONESHUD_DPADMODE_FADE || JonesHudDpad_bHidden )
    {
        return;
    }

    const uint32_t msecNow = sithTime_g_msecGameTime;
    JonesHudDpad_Trigger(msecNow, JonesHudDpad_OpacityAt(msecNow));
    JonesHudDpad_opacity = JonesHudDpad_OpacityAt(msecNow);
}

float JonesHudDpad_GetOpacity(void)
{
    if ( JonesHudDpad_mode == JONESHUD_DPADMODE_OFF )
    {
        return 0.0f;
    }

    return JonesHudDpad_opacity;
}

const JonesHudDpadState* JonesHudDpad_GetState(void)
{
    return &JonesHudDpad_state;
}
