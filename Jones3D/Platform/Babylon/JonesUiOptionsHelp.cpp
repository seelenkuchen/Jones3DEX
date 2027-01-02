// Added: the row help texts of the tabbed Options screen; see JonesUiOptionsHelp.h.
#include <Jones3D/Platform/Babylon/JonesUiOptionsHelp.h>

#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <string>

void JonesUiOptionsHelp_Gameplay(babylon::ui::Screen& screen,
    const JonesUiGameplayLayout& layout)
{
    screen.help.assign(screen.widgets.size(), std::string());
    screen.help[layout.showText] =
        JonesUiText_Get("Show spoken dialogue as text on screen.");
    screen.help[layout.showHints] =
        JonesUiText_Get("Show a hint when the game has one for your progress.");
    screen.help[layout.rotateMap] = JonesUiText_Get("The map turns with Indy.");
    screen.help[layout.difficulty] =
        JonesUiText_Get("Choose how hard combat and puzzles are.");
    screen.help[layout.defaultRun] = JonesUiText_Get(
        "Indy runs by default; hold Left Shift to walk.");
    screen.help[layout.reticle] =
        JonesUiText_Get("Draw an aim reticle for the equipped weapon.");
    screen.help[layout.blood] =
        JonesUiText_Get("Show blood splatter effects when enemies are hit.");
    screen.help[layout.interactionPrompts] =
        JonesUiText_Get("Show a button hint when Indy can use something.");
    screen.help[layout.dpadDisplay] =
        JonesUiText_Get("Show what the gamepad's quick buttons do.");
    screen.help[layout.weaponWheel] =
        JonesUiText_Get("Hold draw, or Q for weapons and the Health key for healing items "
            "with Modern keyboard controls. D-pad assigns.");
    screen.help[layout.weaponWheelSlowMotion] =
        JonesUiText_Get("Slow the game down while the weapon wheel is open.");
    screen.help[layout.newInventory] = JonesUiText_Get(
        "Show carried items in one fast row instead of the original inventory menu. Needs the "
        "weapon wheel and Modern controls.");
    screen.help[layout.quickWhip] =
        JonesUiText_Get("Swing the whip without putting your weapon away.");
    screen.help[layout.easierMoves] =
        JonesUiText_Get("Grab ledges and push blocks from a less exact position.");
    screen.help[layout.autoGrabLadders] = JonesUiText_Get(
        "Indy grabs ladders by himself when he walks straight into them.");
    screen.help[layout.keepPushing] =
        JonesUiText_Get("Keep holding to push or pull again without a pause.");
    screen.help[layout.fasterMoves] =
        JonesUiText_Get("Draw weapons, crouch and move along ledges faster.");
    screen.help[layout.profile] = JonesUiText_Get("Set by this build.");
    screen.help[layout.fireFlash] =
        JonesUiText_Get("Show the flash at the weapon muzzle when firing.");
    screen.help[layout.externalMaterials] =
        JonesUiText_Get("For mods: load textures from loose files.");
    screen.help[layout.externalKeyframes] =
        JonesUiText_Get("For mods: load animations from loose files.");
    screen.help[layout.fixedTick] =
        JonesUiText_Get("Smoother motion on fast screens. Takes effect after a restart.");
    screen.help[layout.menuLanguage] =
        JonesUiText_Get("Language of the menus. Automatic follows the game data.");
    screen.help[layout.ok] = JonesUiText_Get("Save and close.");
}

void JonesUiOptionsHelp_Controls(babylon::ui::Screen& screen,
    const JonesUiControlsLayout& layout)
{
    screen.help.assign(screen.widgets.size(), std::string());
    screen.help[layout.scheme] = JonesUiText_Get("Which button layout to use.");
    screen.help[layout.newScheme] =
        JonesUiText_Get("Create a new custom control scheme.");
    screen.help[layout.deleteScheme] =
        JonesUiText_Get("Delete the selected custom control scheme.");
    screen.help[layout.controller] =
        JonesUiText_Get("Change the gamepad button bindings.");
    screen.help[layout.keyboard] =
        JonesUiText_Get("Change the keyboard and mouse bindings.");
    screen.help[layout.mouse] = JonesUiText_Get("Turn the camera with the mouse.");
    if ( layout.keyboardStyle < screen.help.size() )
    {
        screen.help[layout.keyboardStyle] = JonesUiText_Get(
            "Classic: the camera follows Indy. Modern: free camera with the mouse.");
    }
    if ( layout.invertMouseY < screen.help.size() )
    {
        screen.help[layout.invertMouseY] = JonesUiText_Get(
            "Flip up and down on the mouse camera. Needs the Modern keyboard & mouse style.");
    }
    if ( layout.invertMouseX < screen.help.size() )
    {
        screen.help[layout.invertMouseX] = JonesUiText_Get(
            "Flip left and right on the mouse camera. Needs the Modern keyboard & mouse style.");
    }
    if ( layout.gamepadStyle < screen.help.size() )
    {
        screen.help[layout.gamepadStyle] = JonesUiText_Get(
            "Classic: the camera follows Indy. Modern: free camera on the right stick.");
    }
    if ( layout.invertY < screen.help.size() )
    {
        screen.help[layout.invertY] = JonesUiText_Get(
            "Flip up and down on the right stick's camera.");
    }
    if ( layout.invertX < screen.help.size() )
    {
        screen.help[layout.invertX] = JonesUiText_Get(
            "Flip left and right on the right stick's camera.");
    }
    screen.help[layout.rumble] = JonesUiText_Get("Turn gamepad vibration on or off.");
    if ( layout.reset < screen.help.size() )
    {
        screen.help[layout.reset] =
            JonesUiText_Get("Restore this layout's default buttons.");
    }
    screen.help[layout.ok] = JonesUiText_Get("Save and close.");
}

void JonesUiOptionsHelp_Display(babylon::ui::Screen& screen,
    const JonesUiDisplayLayout& layout)
{
    screen.help.assign(screen.widgets.size(), std::string());
    if ( layout.bitDepth )
    {
        screen.help[*layout.bitDepth] =
            JonesUiText_Get("Choose the color depth of the display mode.");
    }
    if ( layout.resolution )
    {
        screen.help[*layout.resolution] =
            JonesUiText_Get("Choose the screen resolution.");
    }
    screen.help[layout.windowed] =
        JonesUiText_Get("Run the game in a window instead of fullscreen.");
    screen.help[layout.filter] = JonesUiText_Get(
        "How smooth distant textures look. Takes effect after a restart.");
    screen.help[layout.fog] = JonesUiText_Get("Fog in the distance.");
    screen.help[layout.fogDensity] = JonesUiText_Get("How thick the fog is.");
    screen.help[layout.hiPoly] = JonesUiText_Get(
        "More detailed character models. Takes effect after a restart.");
    screen.help[layout.litFaces] = JonesUiText_Get(
        "Needed for Per-pixel lighting. Takes effect after a restart.");
    screen.help[layout.lighting] = JonesUiText_Get(
        "Per-pixel makes lighters and torches light surfaces smoothly.");
    screen.help[layout.gameplayFOV] = JonesUiText_Get("How wide the view is.");
    screen.help[layout.renderScale] = JonesUiText_Get(
        "Sharper above 100 %, faster below. Takes effect after a restart.");
    screen.help[layout.antiAliasing] =
        JonesUiText_Get("Smooths jagged edges. Takes effect after a restart.");
    screen.help[layout.bloom] = JonesUiText_Get(
        "Soft glow around bright light. Higher is stronger. Takes effect after a restart.");
    screen.help[layout.lightShafts] = JonesUiText_Get(
        "Rays of light from the sky. Higher is stronger. Takes effect after a restart.");
    screen.help[layout.ssao] = JonesUiText_Get(
        "Darker corners and creases. Higher is stronger and smoother. Takes effect after a "
        "restart.");
    screen.help[layout.shadows] =
        JonesUiText_Get("Indy and other characters cast shadows.");
    screen.help[layout.contactShadows] = JonesUiText_Get(
        "Small shadows where feet and objects touch the ground.");
    screen.help[layout.lightShadows] =
        JonesUiText_Get("The lighter casts shadows. Needs Per-pixel lighting.");
    screen.help[layout.torchShadows] = JonesUiText_Get(
        "Wall torches and lamps cast character shadows. Needs Per-pixel lighting.");
    screen.help[layout.firelightFlicker] =
        JonesUiText_Get("The lighter and torches flicker like real flames.");
    screen.help[layout.mineCarLamps] =
        JonesUiText_Get("Minecar lamps get brighter with speed and flicker near top speed.");
    screen.help[layout.motionBlur] = JonesUiText_Get(
        "Blur when the camera moves fast. Higher is stronger. Takes effect after a restart.");
    screen.help[layout.lensFlare] = JonesUiText_Get(
        "Lens flare when looking toward the sun. Takes effect after a restart.");
    screen.help[layout.starrySky] =
        JonesUiText_Get("Real stars and shooting stars in the night sky.");
    screen.help[layout.vignette] = JonesUiText_Get(
        "Slightly darker screen edges. Takes effect after a restart.");
    screen.help[layout.filmGrain] =
        JonesUiText_Get("Subtle film grain. Takes effect after a restart.");
    screen.help[layout.waterRipples] =
        JonesUiText_Get("Moving ripples on water. Takes effect after a restart.");
    screen.help[layout.particlesEnhanced] =
        JonesUiText_Get("More natural snow and particle effects.");
    screen.help[layout.dofCutscenes] = JonesUiText_Get(
        "Blurs the background in cutscenes. Takes effect after a restart.");
    screen.help[layout.dofGameplay] = JonesUiText_Get(
        "Blurs the far background while playing. Takes effect after a restart.");
    screen.help[layout.sharpening] = JonesUiText_Get(
        "Crisper detail. Higher is stronger. Takes effect after a restart.");
    screen.help[layout.toneMapping] = JonesUiText_Get(
        "How bright light looks. Filmic is softer, Clamp is the original. Takes effect "
        "after a restart.");
    screen.help[layout.exposure] = JonesUiText_Get(
        "Overall brightness of the scene. Takes effect after a restart.");
    screen.help[layout.colorGrading] = JonesUiText_Get(
        "A colour look for the picture. Neutral is the original. Takes effect after a "
        "restart.");
    screen.help[layout.anisotropic] = JonesUiText_Get(
        "Sharper floors and walls at an angle. Higher is sharper. Takes effect after a "
        "restart.");
    screen.help[layout.crispPixels] = JonesUiText_Get(
        "Blocky, unfiltered textures like the original. Takes effect after a restart.");
    screen.help[layout.frameLimit] =
        JonesUiText_Get("Caps the frame rate. V-Sync matches your screen.");
    screen.help[layout.brightness] =
        JonesUiText_Get("Adjust brightness with a test picture.");
    screen.help[layout.ok] = JonesUiText_Get("Save and close.");
}

void JonesUiOptionsHelp_Sound(babylon::ui::Screen& screen,
    const JonesUiSoundLayout& layout)
{
    screen.help.assign(screen.widgets.size(), std::string());
    screen.help[layout.volume] = JonesUiText_Get("Set the master sound volume.");
    screen.help[layout.reverse] =
        JonesUiText_Get("Swap the left and right audio channels.");
    screen.help[layout.outputDevice] =
        JonesUiText_Get("Choose the audio output device.");
    screen.help[layout.ok] = JonesUiText_Get("Save and close.");
}

void JonesUiOptionsHelp_GameData(babylon::ui::Screen& screen, std::size_t runSetup,
    std::size_t ok, bool bLevelRunning)
{
    screen.help.assign(screen.widgets.size(), std::string());
    screen.help[runSetup] = bLevelRunning
        ? JonesUiText_Get("Available from the main menu. Your settings and saves are kept.")
        : JonesUiText_Get("Choose a new copy of the game. Your settings and saves are kept.");
    screen.help[ok] = JonesUiText_Get("Save and close.");
}
