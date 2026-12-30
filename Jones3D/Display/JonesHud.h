#ifndef JONES3D_JONESHUD_H
#define JONES3D_JONESHUD_H
#include <Jones3D/types.h>
#include <j3dcore/j3d.h>
#include <rdroid/types.h>
#include <sith/types.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Config key macros
#define JONESHUD_CFG_MENU_ITEM_SCALE                    "ui.menu.item.scale"
#define JONESHUD_CFG_MENU_ITEM_TEXT_POS_Y               "ui.menu.item.textPosY"
#define JONESHUD_CFG_MENU_ITEM_TEXT_SIZE                "ui.menu.item.textSize"
#define JONESHUD_CFG_MENU_ITEM_FONT_FILENAME            "ui.menu.item.font"
#define JONESHUD_CFG_MENU_ITEM_MOVEDURATION             "ui.menu.item.moveDuration"
#define JONESHUD_CFG_MENU_COLUMN_HEIGHT                 "ui.menu.column.height"
#define JONESHUD_CFG_MENU_COLUMN_SPACING                "ui.menu.column.spacing"
#define JONESHUD_CFG_MENU_COLUMN_HORIZONTAL_SPACING     "ui.menu.column.horizontalSpacing"
#define JONESHUD_CFG_MENU_COLUMN_EXPAND_DURATION        "ui.menu.column.expandDuration"
#define JONESHUD_CFG_MENU_COLUMN_COLLAPSE_DURATION      "ui.menu.column.collapseDuration"
#define JONESHUD_CFG_MENU_OPEN_START_SLIDE_DURATION     "ui.menu.openStartSlideDuration"
#define JONESHUD_CFG_MENU_OPEN_SLIDE_DURATION           "ui.menu.openSlideDuration"
#define JONESHUD_CFG_MENU_CLOSE_START_SLIDE_DURATION    "ui.menu.closeStartSlideDuration"
#define JONESHUD_CFG_MENU_CLOSE_SLIDE_DURATION          "ui.menu.closeSlideDuration"
#define JONESHUD_CFG_MENU_MUSICENABLED                  "ui.menu.music.enabled"
#define JONESHUD_CFG_MENU_MUSICFILENAME                 "ui.menu.music.music"
#define JONESHUD_CFG_MENU_MUSICEVOLUME                  "ui.menu.music.file"
#define JONESHUD_CFG_MENU_FADEDURATION                  "ui.menu.music.fade"

// Added: presentation only (both profiles). Defaults to false: the pause menu on Escape/Start
// replaces the HUD menu's system items and still opens every one of them; true brings them back.
#define JONESHUD_CFG_HUD_SYSTEMICONS                    "engine.ui.hud.systemIcons"

// Added: the interaction prompt (Use / Pick up). Presentation only; Enhanced defaults to on and
// the Retail profile keeps it off. The Gameplay screen writes it.
#define JONESHUD_CFG_HUD_INTERACTIONPROMPTS             "ui.hud.interactionPrompts"

#define JONESHUD_CFG_ITEM_CHANGED_SHOW_DURATION         "ui.hud.itemChanged.showDuration"
#define JONESHUD_CFG_ITEM_CHANGED_SLIDE_EASE_IN_RATE    "ui.hud.itemChanged.slideEaseInRate"
#define JONESHUD_CFG_ITEM_CHANGED_SLIDE_SPEED_RATE      "ui.hud.itemChanged.slideSpeedRate"

#define JONESHUD_CFG_HEALTH_IND_SIZE                    "ui.hud.indicators.health.size"
#define JONESHUD_CFG_HEALTH_IND_POS_X                   "ui.hud.indicators.health.posX"
#define JONESHUD_CFG_HEALTH_IND_POS_Y                   "ui.hud.indicators.health.posY"
#define JONESHUD_CFG_HEALTH_IND_FADE                    "ui.hud.indicators.health.fade"
#define JONESHUD_CFG_HEALTH_IND_FADE_TIME               "ui.hud.indicators.health.fadeTime"
#define JONESHUD_CFG_HEALTH_IND_BASE_MAT                "ui.hud.indicators.health.textures.base"
#define JONESHUD_CFG_HEALTH_IND_OVERLAY_MAT             "ui.hud.indicators.health.textures.overlay"
#define JONESHUD_CFG_HEALTH_IND_HIT_OVERLAY_MAT         "ui.hud.indicators.health.textures.overlayHit"
#define JONESHUD_CFG_HEALTH_IND_POISONED_OVERLAY_MAT    "ui.hud.indicators.health.textures.overlayPoisoned"
#define JONESHUD_CFG_HEALTH_IND_COLOR_FULL              "ui.hud.indicators.health.colors.full"
#define JONESHUD_CFG_HEALTH_IND_COLOR_MED               "ui.hud.indicators.health.colors.medium"
#define JONESHUD_CFG_HEALTH_IND_COLOR_LOW               "ui.hud.indicators.health.colors.low"
#define JONESHUD_CFG_HEALTH_IND_COLOR_CRITICAL          "ui.hud.indicators.health.colors.critical"

#define JONESHUD_CFG_ENDURANCE_IND_SIZE                 "ui.hud.indicators.endurance.size"
#define JONESHUD_CFG_ENDURANCE_IND_POS_X                "ui.hud.indicators.endurance.posX"
#define JONESHUD_CFG_ENDURANCE_IND_POS_Y                "ui.hud.indicators.endurance.posY"
#define JONESHUD_CFG_ENDURANCE_IND_FADE                 "ui.hud.indicators.endurance.fade"
#define JONESHUD_CFG_ENDURANCE_IND_FADE_TIME            "ui.hud.indicators.endurance.fadeTime"
#define JONESHUD_CFG_ENDURANCE_IND_OVERLAY_MAT          "ui.hud.indicators.endurance.textures.overlay"
#define JONESHUD_CFG_ENDURANCE_IND_COLOR_OXYGEN         "ui.hud.indicators.endurance.colors.oxygen"
#define JONESHUD_CFG_ENDURANCE_IND_COLOR_RAFT           "ui.hud.indicators.endurance.colors.raft"
#define JONESHUD_CFG_ENDURANCE_IND_COLOR_IMP_ENERGY     "ui.hud.indicators.endurance.colors.impEnergy"


int JonesHud_Startup(void);
void JonesHud_Shutdown(void);

int JonesHud_Open(void);
void JonesHud_Close(void);
// TODO: Add function that will discard current state i.e. current item change animation, when loading game

void JonesHud_ToggleMenu(void);
// Added: toggles the inventory with the device that pressed the menu key (true = gamepad), so
// the new inventory row's keyboard and gamepad Modern styles are decided on the opener.
void JonesHud_ToggleMenuFromDevice(bool bFromGamepad);
void J3DAPI JonesHud_EnableMenu(int bEnable);
int JonesHud_IsMenuEnabled(void);

// Added: the close end shared by the original inventory and the new row: clear the opened state,
// close the save restore, stop the menu theme, resume the game and reticle and restore the map.
void JonesHud_FinishInventoryClose(void);

// Added: the hand-held menu items (the weapons, the lighter, the mirror and the Infernal Machine
// parts) shared by the original menu and the new row.
static inline bool JonesHud_IsWeaponMenuItem(int menuId)
{
    return menuId <= JONESHUD_MENU_WEAP_BAZOOKA
        || menuId == JONESHUD_MENU_INVITEM_WEAP_MIRROR
        || menuId == JONESHUD_MENU_INVITEM_ZIPPO
        || (menuId >= JONESHUD_MENU_INVITEM_IMP1 && menuId <= JONESHUD_MENU_INVITEM_IMP5);
}

// Added: true when this menu item is one Indy holds in hand and this inventory id is the weapon
// id in his hand, not empty. Enhanced builds only; QOL-off builds select it again. Shared by the
// menu action and the new row's in-hand flag and hint.
static inline bool JonesHud_IsMenuItemInHand(const SithThing* pThing, int menuId,
    int inventoryID)
{
#ifdef J3D_QOL_IMPROVEMENTS
    if ( !pThing || !pThing->thingInfo.actorInfo.pPlayer
        || !JonesHud_IsWeaponMenuItem(menuId) )
    {
        return false;
    }

    const int curWeaponID = pThing->thingInfo.actorInfo.pPlayer->curWeaponID;
    return curWeaponID != SITHWEAPON_NO_WEAPON && inventoryID == curWeaponID;
#else
    J3D_UNUSED(pThing);
    J3D_UNUSED(menuId);
    J3D_UNUSED(inventoryID);
    return false;
#endif
}

// Added: uses one inventory item for the original menu and the new row, with the fixed-tick draw
// guards, weapon mounting wait, raft repair sound and Indy's refusal voice.
void JonesHud_UseInventoryItem(int menuId, int inventoryID);

// Added: plays the short existing menu sound for a blocked new-row item, which leaves the row open.
void JonesHud_PlayBlockedItemSound(void);

// Added: reads engine.ui.hud.systemIcons, writes the default (false) when the key is absent, and
// returns whether the HUD menu should show its system items. JonesHud_Open calls it; tests call it
// without loading the HUD's assets.
bool JonesHud_LoadSystemIconsConfig(void);

// Added: reads ui.hud.interactionPrompts, with the Enhanced default on and Retail always off,
// and writes the default when the key is absent. The Gameplay Options row sets it.
bool JonesHud_LoadInteractionPromptsConfig(void);
void JonesHud_EnableInteractionPrompts(int bEnable);
bool JonesHud_IsInteractionPromptsEnabled(void);

// Added: updates the cached Use/Pick up target once per game frame. Called by JonesMain_ProcessGame
// after the HUD and before the present, so the headless, Null and windowed runs all run the query
// even when no HUD frame is drawn, and logs a line when the target changes.
void JonesHud_UpdateInteractionPrompt(void);

// Added: true while the HUD presentation overlays must stay hidden: the inventory menu or
// game-over state, an opening/visible menu, or the item-changed animation. Shared by the
// interaction prompt and D-pad display, which hide in the same HUD states and inventory.
bool JonesHud_IsOverlaySuppressed(void);

// Added: the menu, inventory and game-over part of the overlay suppression, without the
// item-changed animation. The weapon wheel uses it so an open inventory, menu or game-over
// state stops it while a popup does not.
bool JonesHud_IsOverlaySuppressedByMenu(void);

// Added: the HUD menu's system-column item id after engine.ui.hud.systemIcons is applied. -1
// hides the column, which is what JonesHud_ResetMenuItems uses to leave it out of the menu ring.
int JonesHud_SystemMenuItemID(int selectedMenuItemID);

// Added: the bodies of the HUD menu's system items, shared with the pause menu so both take the
// same path and handle their results the same way. Each returns the original dialog's answer.
int JonesHud_ShowStatistics(void);
int JonesHud_ShowSaveGame(void);
int JonesHud_ShowLoadGame(void);
int JonesHud_ShowGamePlaySettings(void);
int JonesHud_ShowControlSettings(void);
int JonesHud_ShowDisplaySettings(void);
int JonesHud_ShowSoundSettings(void);
int JonesHud_ShowExitGame(void);

void JonesHud_Process(void);

void J3DAPI JonesHud_BindActivateControlKeys(const size_t* aKeyIds, size_t numKeys);
void J3DAPI JonesHud_InventoryItemChanged(int typeId);

// Returns menu item by index or NULL if index >= JONESHUD_MAX_MENU_ITEMS
const JonesHudMenuItem* J3DAPI JonesHud_GetMenuItem(size_t index); // new

// Added: the JONES_STR_ key of a HUD menu item's name, or NULL out of range. Read-only access
// to the original menu's name table for the new inventory row.
const char* J3DAPI JonesHud_GetMenuItemNameKey(int menuId);

// Added: the number of treasures found in the current level, shown in the new inventory header.
int J3DAPI JonesHud_GetNumFoundTreasures(void);

// Added: read-only accessors for the item icon maker. JonesHud_GetMenuItemIcon gives one HUD menu
// item's icon thing and its default orientation, false when the HUD or item is not open. The HUD
// camera accessor gives the HUD camera and its world matrix while the HUD is open, false otherwise.
bool J3DAPI JonesHud_GetMenuItemIcon(int menuId, rdThing** ppIcon, rdVector3* pOutDefaultPyr);
bool J3DAPI JonesHud_GetHudCamera(rdCamera** ppCamera, rdMatrix34* pOutMatrix);

// Returns 1 when bonus map was bought
int JonesHud_ShowLevelCompleted(void);

void J3DAPI JonesHud_ShowGameOverDialog(int bPlayDiedMusic);

void J3DAPI JonesHud_SetFadeHealthHUD(int bShow, int bFade);
float JonesHud_GetHealthBarAlpha(void);
// Added: the health indicator's resting alpha: the smaller of its configured fade level and its
// current alpha, clamped to 0..1. Read-only.
float JonesHud_GetHealthIndicatorRestAlpha(void);
void J3DAPI JonesHud_SetHealthBarAlpha(float a1);

void J3DAPI JonesHud_CutsceneStart(int a1);
int J3DAPI JonesHud_EnableInterface(int bEnable);

int J3DAPI JonesHud_DrawCredits(int bEndCredits, tSoundChannelHandle hSndChannel);

void JonesHud_RestoreGameStatistics(void);
void JonesHud_RestoreTreasuresStatistics(void);

void JonesHud_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // JONES3D_JONESHUD_H
