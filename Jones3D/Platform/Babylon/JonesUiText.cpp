// The Babylon column's menu text table; see JonesUiText.h. English is the language the menu
// screens write in code; with the German language active JonesUiText_Get answers from the table
// below. The screens resolve their labels when they are built, so a language change shows up on
// the next screen build.
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <Jones3D/Display/jonesConfig.h>
#include <Jones3D/Main/JonesData.h>
#include <Jones3D/Main/JonesMain.h>
#include <Jones3D/Main/jonesString.h>

#include <std/General/std.h>
#include <std/General/stdConfig.h>
#include <std/General/stdUtil.h>

#include <cstdio>
#include <cstring>

namespace
{
    struct JonesUiTextEntry
    {
        const char* pEnglish;  // The key: the exact literal a screen passes to JonesUiText_Get.
        const char* pGerman;   // UTF-8, \x-escaped so the source stays ASCII like its neighbours.
    };

    // The German menu texts, owner-approved 2026-12-07 (informal "du" where a text addresses the
    // player), from .claude/plans/german-menu-strings.md. It covers every screen of the column
    // except the setup wizard, which stays English. Keys that the game's string table already
    // answers (JONES_STR_* through JonesUiContext_ResolveString) are not listed here; only the
    // readable English fallbacks and the texts this column writes itself are. A text whose
    // German reads exactly like the English (OK, Sound, Controller, Modern, ...) gets no entry.
    //
    // The table must stay sorted by strcmp on the English key (the lookup binary-searches it)
    // and free of duplicate keys; JonesUiTextTest checks both, together with the UTF-8 of every
    // German value.
    const JonesUiTextEntry g_aTextTable[] =
    {
        { "  %d  (%d held)", "  %d  (%d im Besitz)" },
        { "%s custom", "%s eigene" },
        { "%s custom %d", "%s eigene %d" },
        { "%s is already assigned.", "%s ist bereits belegt." },
        { "A colour look for the picture. Neutral is the original. Takes effect after a "
            "restart.",
            "Ein Farblook f\xC3\xBCr das Bild. Neutral ist das Original. Ben\xC3\xB6tigt "
            "Neustart." },
        { "A log of this run is in:", "Das Protokoll dieses Spiellaufs liegt hier:" },
        { "A scheme with that name already exists.",
            "Ein Schema unter diesem Namen existiert bereits." },
        { "Add binding", "Belegung hinzuf\xC3\xBCgen" },
        { "Adjust brightness with a test picture.", "Helligkeit mit einem Testbild einstellen." },
        { "Adjust until the left symbol is barely visible",
            "Einstellen, bis das linke Symbol kaum noch sichtbar ist" },
        { "Adventure", "Abenteuer" },
        { "Aim Reticle", "Fadenkreuz" },
        { "Always", "Immer" },
        { "Ambient occlusion", "Umgebungsverdeckung" },
        { "Anisotropic filtering", "Anisotrope Filterung" },
        { "Anti-aliasing", "Kantengl\xC3\xA4ttung" },
        { "Apply", "\xC3\x9C" "bernehmen" },
        { "Assign using", "Zuweisen mit" },
        { "Auto-grab ladders", "Leitern automatisch greifen" },
        { "Automatic", "Automatisch" },
        { "Available from the main menu. Your settings and saves are kept.",
            "Im Hauptmen\xC3\xBC verf\xC3\xBCgbar. Einstellungen und Spielst\xC3\xA4nde "
            "bleiben erhalten." },
        { "BUTTON LAYOUT", "TASTENBELEGUNG" },
        { "Back", "Zur\xC3\xBC" "ck" },
        { "Back to the default.", "Zur\xC3\xBC" "ck zum Standard." },
        { "Big health pack", "Gro\xC3\x9F" "es Medipack" },
        { "Big herbs", "Gro\xC3\x9F" "e Kr\xC3\xA4uter" },
        { "Bind", "Belegen" },
        { "Bit depth", "Farbtiefe" },
        { "Blocky, unfiltered textures like the original. Takes effect after a restart.",
            "Pixelige, ungefilterte Texturen wie im Original. Ben\xC3\xB6tigt Neustart." },
        { "Blood Splatter Effect", "Bluteffekte" },
        { "Blur when the camera moves fast. Higher is stronger. Takes effect after a restart.",
            "Unsch\xC3\xA4rfe bei schnellen Kamerabewegungen. H\xC3\xB6her ist intensiver. "
            "Ben\xC3\xB6tigt Neustart." },
        { "Blurs the background in cutscenes. Takes effect after a restart.",
            "Zeichnet den Hintergrund in Zwischensequenzen unscharf. Ben\xC3\xB6tigt Neustart." },
        { "Blurs the far background while playing. Takes effect after a restart.",
            "Zeichnet den fernen Hintergrund beim Spielen unscharf. Ben\xC3\xB6tigt Neustart." },
        { "Brightness", "Helligkeit" },
        { "Brightness...", "Helligkeit \xE2\x80\xA6" },
        { "Camera", "Kamera" },
        { "Cancel", "Abbrechen" },
        { "Caps the frame rate. V-Sync matches your screen.",
            "Begrenzt die Bildrate. V-Sync passt sie an den Bildschirm an." },
        { "Change", "\xC3\x84ndern" },
        { "Change the gamepad button bindings.", "Die Belegung des Gamepads \xC3\xA4ndern." },
        { "Change the keyboard and mouse bindings.",
            "Die Belegung von Tastatur und Maus \xC3\xA4ndern." },
        { "Chapter", "Kapitel" },
        { "Choose a new copy of the game. Your settings and saves are kept.",
            "Eine andere Kopie des Spiels w\xC3\xA4hlen. Einstellungen und Spielst\xC3\xA4nde "
            "bleiben erhalten." },
        { "Choose automatically", "Automatisch w\xC3\xA4hlen" },
        { "Choose how hard combat and puzzles are.",
            "Wie schwer K\xC3\xA4mpfe und R\xC3\xA4tsel sind." },
        { "Choose the audio output device.", "Das Audio-Ausgabeger\xC3\xA4t w\xC3\xA4hlen." },
        { "Choose the color depth of the display mode.",
            "Die Farbtiefe des Grafikmodus w\xC3\xA4hlen." },
        { "Choose the screen resolution.", "Die Bildschirmaufl\xC3\xB6sung w\xC3\xA4hlen." },
        { "Classic", "Klassisch" },
        { "Classic keyboard and gamepad", "Tastatur und Gamepad (klassisch)" },
        { "Classic: the camera follows Indy. Modern: free camera on the right stick.",
            "Klassisch: Die Kamera folgt Indy. Modern: freie Kamera mit dem rechten Stick." },
        { "Classic: the camera follows Indy. Modern: free camera with the mouse.",
            "Klassisch: Die Kamera folgt Indy. Modern: freie Kamera mit der Maus." },
        { "Climb", "Klettern" },
        { "Climb up", "Hochklettern" },
        { "Close", "Schlie\xC3\x9F" "en" },
        { "Colour grading", "Farbgebung" },
        { "Contact shadows", "Kontaktschatten" },
        { "Continue", "Fortsetzen" },
        { "Control Options", "Steuerungsoptionen" },
        { "Controls", "Steuerung" },
        { "Cool", "K\xC3\xBChl" },
        { "Create a new custom control scheme.", "Ein neues eigenes Steuerungsschema anlegen." },
        { "Crisp pixels", "Pixeliger Look" },
        { "Crisper detail. Higher is stronger. Takes effect after a restart.",
            "Sch\xC3\xA4rfere Details. H\xC3\xB6her ist intensiver. Ben\xC3\xB6tigt Neustart." },
        { "Custom", "Eigene" },
        { "D-pad display", "Steuerkreuz-Anzeige" },
        { "Darker corners and creases. Higher is stronger and smoother. Takes effect after a "
            "restart.",
            "Dunklere Ecken und Fugen. H\xC3\xB6her ist intensiver und weicher. "
            "Ben\xC3\xB6tigt Neustart." },
        { "Default", "Standard" },
        { "Default to Run", "Immer rennen" },
        { "Delete", "L\xC3\xB6schen" },
        { "Delete the selected custom control scheme.",
            "Das gew\xC3\xA4hlte eigene Schema l\xC3\xB6schen." },
        { "Depth of field (cutscenes)", "Tiefensch\xC3\xA4rfe (Zwischensequenzen)" },
        { "Depth of field (gameplay)", "Tiefensch\xC3\xA4rfe (Spiel)" },
        { "Difficulty", "Schwierigkeitsgrad" },
        { "Display", "Grafik" },
        { "Drag until the symbol is barely visible.",
            "Ziehen, bis das Symbol kaum noch sichtbar ist." },
        { "Draw an aim reticle for the equipped weapon.",
            "Ein Fadenkreuz f\xC3\xBCr die ausger\xC3\xBCstete Waffe zeigen." },
        { "Draw weapons, crouch and move along ledges faster.",
            "Waffen ziehen, ducken und an Kanten hangeln geht schneller." },
        { "Drive", "Fahren" },
        { "EXIT GAME", "SPIEL VERLASSEN" },
        { "Easier climbing", "Leichteres Klettern" },
        { "Edit", "Bearbeiten" },
        { "Enhanced", "Erweitert" },
        { "Enhanced particles", "Verbesserte Partikel" },
        { "Enhancements", "Verbesserungen" },
        { "Exit Game", "Spiel verlassen" },
        { "Exposure", "Belichtung" },
        { "External CND keyframes", "Externe CND-Keyframes" },
        { "External CND materials", "Externe CND-Materialien" },
        { "Fade", "Abdunkeln" },
        { "Faster moves", "Schnellere Bewegungen" },
        { "Field of view", "Sichtfeld" },
        { "Film grain", "Filmkorn" },
        { "Flickering firelight", "Flackerndes Feuerlicht" },
        { "Flip left and right on the mouse camera. Needs the Modern keyboard & mouse style.",
            "Kehrt links und rechts bei der Mauskamera um. Braucht den modernen Stil "
            "f\xC3\xBCr Tastatur & Maus." },
        { "Flip left and right on the right stick's camera.",
            "Kehrt links und rechts bei der Kamera auf dem rechten Stick um." },
        { "Flip up and down on the mouse camera. Needs the Modern keyboard & mouse style.",
            "Kehrt oben und unten bei der Mauskamera um. Braucht den modernen Stil "
            "f\xC3\xBCr Tastatur & Maus." },
        { "Flip up and down on the right stick's camera.",
            "Kehrt oben und unten bei der Kamera auf dem rechten Stick um." },
        { "Fog", "Nebel" },
        { "Fog density", "Nebeldichte" },
        { "Fog in the distance.", "Nebel in der Ferne." },
        { "Folder", "Ordner" },
        { "For mods: load animations from loose files.",
            "F\xC3\xBCr Mods: Animationen aus einzelnen Dateien laden." },
        { "For mods: load textures from loose files.",
            "F\xC3\xBCr Mods: Texturen aus einzelnen Dateien laden." },
        { "Frame rate limit", "Bildratenlimit" },
        { "From: %s", "Von: %s" },
        { "Function", "Funktion" },
        { "Game data", "Spieldaten" },
        { "Gamepad style", "Stil Gamepad" },
        { "Gameplay", "Spiel" },
        { "Grab ledges and push blocks from a less exact position.",
            "Kanten greifen und Bl\xC3\xB6" "cke schieben, ohne ganz genau zu stehen." },
        { "Graphics card problem", "Problem mit der Grafikkarte" },
        { "Healing items", "Heilmittel" },
        { "Hi-poly models", "Detaillierte Objekte" },
        { "Hold draw, or Q for weapons and the Health key for healing items with Modern "
            "keyboard controls. D-pad assigns.",
            "Halte die Waffentaste, oder Q f\xC3\xBCr Waffen und die Gesundheitstaste "
            "f\xC3\xBCr Heilmittel bei moderner Tastatursteuerung. Steuerkreuz weist zu." },
        { "How bright light looks. Filmic is softer, Clamp is the original. Takes effect after "
            "a restart.",
            "Wie helles Licht aussieht. Filmisch ist weicher, Clamp ist das Original. "
            "Ben\xC3\xB6tigt Neustart." },
        { "How smooth distant textures look. Takes effect after a restart.",
            "Wie glatt entfernte Texturen aussehen. Ben\xC3\xB6tigt Neustart." },
        { "How thick the fog is.", "Wie dicht der Nebel ist." },
        { "How wide the view is.", "Wie weit das Sichtfeld ist." },
        { "Indy and other characters cast shadows.", "Indy und andere Figuren werfen Schatten." },
        { "Indy grabs ladders by himself when he walks straight into them.",
            "Indy greift Leitern von selbst, wenn er gerade auf sie zul\xC3\xA4uft." },
        { "Indy runs by default; hold Left Shift to walk.",
            "Indy rennt standardm\xC3\xA4\xC3\x9Fig; halte die linke Umschalttaste zum Gehen "
            "gedr\xC3\xBC" "ckt." },
        { "Insert CD 1", "CD 1 einlegen" },
        { "Insert CD 2", "CD 2 einlegen" },
        { "Interaction prompts", "Interaktionshinweise" },
        { "Invert X axis", "X-Achse umkehren" },
        { "Invert Y axis", "Y-Achse umkehren" },
        { "Invert mouse X axis", "Maus-X-Achse umkehren" },
        { "Invert mouse Y axis", "Maus-Y-Achse umkehren" },
        { "Jones3D EX closes the game and opens the setup.",
            "Jones3D EX beendet das Spiel und \xC3\xB6" "ffnet die Einrichtung." },
        { "KEYBOARD & MOUSE", "TASTATUR & MAUS" },
        { "Keep and close.", "\xC3\x9C" "bernehmen und schlie\xC3\x9F" "en." },
        { "Keep holding to push or pull again without a pause.",
            "Gedr\xC3\xBC" "ckt halten, um ohne Pause weiterzuschieben oder weiterzuziehen." },
        { "Keep pushing blocks", "Bl\xC3\xB6" "cke weiterschieben" },
        { "Keyboard & Mouse", "Tastatur & Maus" },
        { "Keyboard & mouse style", "Stil Tastatur & Maus" },
        { "Language of the menus. Automatic follows the game data.",
            "Sprache der Men\xC3\xBCs. Automatisch folgt den Spieldaten." },
        { "Lens flare", "Linsenreflexe" },
        { "Lens flare when looking toward the sun. Takes effect after a restart.",
            "Linsenreflexe beim Blick in die Sonne. Ben\xC3\xB6tigt Neustart." },
        { "Light shadows", "Lichtschatten" },
        { "Light shafts", "Lichtstrahlen" },
        { "Lighting", "Beleuchtung" },
        { "Lit faces (applies when the display reopens)",
            "Beleuchtete Fl\xC3\xA4" "chen (wirkt nach Grafikneustart)" },
        { "Load Game", "Spielstand laden" },
        { "Menu language", "Men\xC3\xBCsprache" },
        { "Minecar lamps", "Lorenlampen" },
        { "Minecar lamps get brighter with speed and flicker near top speed.",
            "Lorenlampen leuchten mit dem Tempo heller und flackern bei Vollgas." },
        { "Mipmap filter", "Mip Mapping" },
        { "Modern keyboard and gamepad", "Tastatur und Gamepad (modern)" },
        { "More detailed character models. Takes effect after a restart.",
            "Detailliertere Figuren. Ben\xC3\xB6tigt Neustart." },
        { "More natural snow and particle effects.",
            "Nat\xC3\xBCrlicherer Schnee und nat\xC3\xBCrlichere Partikeleffekte." },
        { "Motion blur", "Bewegungsunsch\xC3\xA4rfe" },
        { "Mouse camera", "Mauskamera" },
        { "Move", "Bewegen" },
        { "Moved with the left stick in the Modern style.",
            "Im modernen Stil mit dem linken Stick." },
        { "Moved with the right stick in the Modern style.",
            "Im modernen Stil mit dem rechten Stick." },
        { "Moving ripples on water. Takes effect after a restart.",
            "Bewegte Wellen auf dem Wasser. Ben\xC3\xB6tigt Neustart." },
        { "Muted", "Gedeckt" },
        { "Needed for Per-pixel lighting. Takes effect after a restart.",
            "N\xC3\xB6tig f\xC3\xBCr Per-Pixel-Licht. Ben\xC3\xB6tigt Neustart." },
        { "New", "Neu" },
        { "New Game", "Neues Spiel" },
        { "New inventory", "Neues Inventar" },
        { "New save", "Neuer Spielstand" },
        { "No", "Nein" },
        { "No items", "Keine Gegenst\xC3\xA4nde" },
        { "None", "Kein" },
        { "Not bound", "Nicht belegt" },
        { "Not enough memory for the control scheme.",
            "Nicht gen\xC3\xBCgend Speicher f\xC3\xBCr das Steuerungsschema." },
        { "Not poisoned", "Nicht vergiftet" },
        { "Off", "Aus" },
        { "On", "Ein" },
        { "Open setup", "Einrichtung \xC3\xB6" "ffnen" },
        { "Options", "Optionen" },
        { "Output device", "Ausgabeger\xC3\xA4t" },
        { "Overall brightness of the scene. Takes effect after a restart.",
            "Gesamthelligkeit des Bildes. Ben\xC3\xB6tigt Neustart." },
        { "Per-pixel", "Per-Pixel" },
        { "Per-pixel makes lighters and torches light surfaces smoothly.",
            "Per-Pixel l\xC3\xA4sst Feuerzeug und Fackeln Fl\xC3\xA4" "chen weich beleuchten." },
        { "Pick up", "Aufheben" },
        { "Please enter a name.", "Bitte gib einen Namen ein." },
        { "Poison kit", "Gegengift" },
        { "Press a button...", "Knopf dr\xC3\xBC" "cken \xE2\x80\xA6" },
        { "Press a key...", "Taste dr\xC3\xBC" "cken \xE2\x80\xA6" },
        { "Profile", "Profil" },
        { "Profile is fixed by this build.", "In dieser Version fest eingestellt." },
        { "Progress since your last save is lost.",
            "Der Fortschritt seit dem letzten Speichern geht verloren." },
        { "Pull", "Ziehen" },
        { "Push", "Schieben" },
        { "Push | Pull", "Schieben | Ziehen" },
        { "Put away", "Wegstecken" },
        { "QUICK SAVE", "Schnellspeichern" },
        { "Quick whip", "Direkte Peitsche" },
        { "RESUME", "FORTSETZEN" },
        { "Rays of light from the sky. Higher is stronger. Takes effect after a restart.",
            "Lichtstrahlen vom Himmel. H\xC3\xB6her ist intensiver. Ben\xC3\xB6tigt Neustart." },
        { "Real stars and shooting stars in the night sky.",
            "Echte Sterne und Sternschnuppen am Nachthimmel." },
        { "Release", "Version" },
        { "Remove", "Entfernen" },
        { "Render scale", "Renderaufl\xC3\xB6sung" },
        { "Reset to defaults", "Standard wiederherstellen" },
        { "Resolution", "Aufl\xC3\xB6sung" },
        { "Restore the default bindings of \"%s\"?",
            "Standardbelegung von \xE2\x80\x9E%s\xE2\x80\x9C wiederherstellen?" },
        { "Restore this device's default bindings?",
            "Standardbelegung dieses Ger\xC3\xA4ts wiederherstellen?" },
        { "Restore this layout's default buttons.",
            "Die Standardbelegung dieses Layouts wiederherstellen." },
        { "Retail", "Original" },
        { "Reverse stereo", "Stereo vertauschen" },
        { "Rotate Map", "Karte drehen" },
        { "Rumble", "Vibration" },
        { "Run setup again...", "Einrichtung erneut ausf\xC3\xBChren \xE2\x80\xA6" },
        { "Run setup again?", "Einrichtung erneut ausf\xC3\xBChren?" },
        { "Run the game in a window instead of fullscreen.",
            "Im Fenster statt im Vollbild spielen." },
        { "STATISTICS", "STATISTIK" },
        { "Save Game", "Spielstand speichern" },
        { "Save and close.", "Speichern und schlie\xC3\x9F" "en." },
        { "Scheme", "Schema" },
        { "Select", "Ausw\xC3\xA4hlen" },
        { "Set by this build.", "In dieser Version fest eingestellt." },
        { "Set for quick healing", "F\xC3\xBCr Schnellheilung festlegen" },
        { "Set the master sound volume.", "Die Gesamtlautst\xC3\xA4rke einstellen." },
        { "Settings", "Einstellungen" },
        { "Shadows", "Schatten" },
        { "Sharpening", "Sch\xC3\xA4rfen" },
        { "Sharper floors and walls at an angle. Higher is sharper. Takes effect after a "
            "restart.",
            "Sch\xC3\xA4rfere B\xC3\xB6" "den und W\xC3\xA4nde im flachen Winkel. H\xC3\xB6her "
            "ist sch\xC3\xA4rfer. Ben\xC3\xB6tigt Neustart." },
        { "Show Hints", "Hinweise anzeigen" },
        { "Show Text", "Text anzeigen" },
        { "Show a button hint when Indy can use something.",
            "Eine Tastenanzeige zeigen, wenn Indy etwas benutzen kann." },
        { "Show a hint when the game has one for your progress.",
            "Einen Hinweis zeigen, wenn das Spiel einen f\xC3\xBCr deinen Fortschritt hat." },
        { "Show blood splatter effects when enemies are hit.",
            "Blutspritzer zeigen, wenn Gegner getroffen werden." },
        { "Show carried items in one fast row instead of the original inventory menu. Needs the "
            "weapon wheel and Modern controls.",
            "Zeigt mitgenommene Gegenst\xC3\xA4nde in einer schnellen Reihe statt im "
            "urspr\xC3\xBCnglichen Inventarmen\xC3\xBC. Braucht Waffenrad und moderne "
            "Steuerung." },
        { "Show spoken dialogue as text on screen.", "Gesprochene Dialoge als Text anzeigen." },
        { "Show the flash at the weapon muzzle when firing.",
            "M\xC3\xBCndungsfeuer beim Schie\xC3\x9F" "en zeigen." },
        { "Show what the gamepad's quick buttons do.",
            "Zeigt, was die Schnelltasten am Gamepad tun." },
        { "Simulation tick", "Simulationstakt" },
        { "Slightly darker screen edges. Takes effect after a restart.",
            "Leicht abgedunkelte Bildr\xC3\xA4nder. Ben\xC3\xB6tigt Neustart." },
        { "Slow the game down while the weapon wheel is open.",
            "Verlangsamt das Spiel, solange das Waffenrad offen ist." },
        { "Small health pack", "Kleines Medipack" },
        { "Small herbs", "Kleine Kr\xC3\xA4uter" },
        { "Small shadows where feet and objects touch the ground.",
            "Kleine Schatten, wo F\xC3\xBC\xC3\x9F" "e und Gegenst\xC3\xA4nde den Boden "
            "ber\xC3\xBChren." },
        { "Smoother motion on fast screens. Takes effect after a restart.",
            "Fl\xC3\xBCssigere Bewegung auf schnellen Bildschirmen. Ben\xC3\xB6tigt Neustart." },
        { "Smooths jagged edges. Takes effect after a restart.",
            "Gl\xC3\xA4ttet gezackte Kanten. Ben\xC3\xB6tigt Neustart." },
        { "Soft glow around bright light. Higher is stronger. Takes effect after a restart.",
            "Weiches Leuchten um helles Licht. H\xC3\xB6her ist intensiver. Ben\xC3\xB6tigt "
            "Neustart." },
        { "Sound settings", "Soundeinstellungen" },
        { "Starry sky", "Sternenhimmel" },
        { "Strong", "Stark" },
        { "Subtle", "Dezent" },
        { "Subtle film grain. Takes effect after a restart.",
            "Dezentes Filmkorn. Ben\xC3\xB6tigt Neustart." },
        { "Swap the left and right audio channels.", "Linken und rechten Kanal vertauschen." },
        { "Swing", "Schwingen" },
        { "Swing the whip without putting your weapon away.",
            "Die Peitsche schwingen, ohne die Waffe wegzustecken." },
        { "Tabs", "Reiter" },
        { "The action %s already has the maximum number of keys.",
            "F\xC3\xBCr %s sind bereits alle Tastenpl\xC3\xA4tze belegt." },
        { "The following actions have no keys assigned:",
            "Diese Funktionen m\xC3\xBCssen belegt werden:" },
        { "The graphics card stopped responding, so the game has to close.",
            "Die Grafikkarte reagiert nicht mehr. Das Spiel muss deshalb beendet werden." },
        { "The lighter and torches flicker like real flames.",
            "Feuerzeug und Fackeln flackern wie echt." },
        { "The lighter casts shadows. Needs Per-pixel lighting.",
            "Das Feuerzeug wirft Schatten. Braucht Per-Pixel-Licht." },
        { "The map turns with Indy.", "Die Karte dreht sich mit Indy." },
        { "The name \"%s\" is not a valid file name.",
            "\xE2\x80\x9E%s\xE2\x80\x9C ist kein g\xC3\xBCltiger Dateiname." },
        { "To: %s", "Nach: %s" },
        { "Tone mapping", "Tonemapping" },
        { "Torch shadows", "Fackelschatten" },
        { "Treasure", "Schatz" },
        { "Turn gamepad vibration on or off.", "Gamepad-Vibration ein- oder ausschalten." },
        { "Turn the camera with the mouse.", "Die Kamera mit der Maus drehen." },
        { "Unknown", "Unbekannt" },
        { "Unlimited", "Unbegrenzt" },
        { "Use", "Benutzen" },
        { "View", "Ansehen" },
        { "Vivid", "Lebendig" },
        { "Volume", "Lautst\xC3\xA4rke" },
        { "Wall torches and lamps cast character shadows. Needs Per-pixel lighting.",
            "Wandfackeln und Lampen werfen Figurenschatten. Braucht Per-Pixel-Licht." },
        { "Water ripples", "Wassereffekte" },
        { "Weapon fire flash", "M\xC3\xBCndungsfeuer" },
        { "Weapon wheel", "Waffenrad" },
        { "Weapon wheel slow motion", "Zeitlupe im Waffenrad" },
        { "Weapons", "Waffen" },
        { "Which button layout to use.", "Welche Tastenbelegung verwendet wird." },
        { "Windowed", "Fenstermodus" },
        { "Yes", "Ja" },
        { "You must quit and restart the game for the high poly option to take effect.",
            "Die Option f\xC3\xBCr viele Polygone wirkt erst nach Beenden und Neustart des "
            "Spiels." },
        { "Your settings and saves are kept.",
            "Einstellungen und Spielst\xC3\xA4nde bleiben erhalten." },
        { "is already assigned to", "ist schon belegt mit" },
        { "or", "oder" },
    };

    // The language JonesUiText_Get answers with. English is the state before the first
    // JonesUiText_ApplyConfig, so an untranslated or headless run shows the code text.
    JonesUiLanguage g_language = JonesUiLanguage::English;

    // The restart-chapter text of the German game's misc\jonesstrings.uni. The table stores one
    // byte per character (Latin-1); this text is plain ASCII, so the byte sequences agree.
    const char g_pGermanRestartText[] = "&Kapitel neu starten";

    const JonesUiTextEntry* LookupEntry(const char* pEnglish)
    {
        std::size_t lo  = 0;
        std::size_t num = STD_ARRAYLEN(g_aTextTable);
        while ( lo < num )
        {
            const std::size_t mid  = lo + (num - lo) / 2;
            const int comparison   = std::strcmp(g_aTextTable[mid].pEnglish, pEnglish);
            if ( comparison == 0 )
            {
                return &g_aTextTable[mid];
            }

            if ( comparison < 0 )
            {
                lo = mid + 1;
            }
            else
            {
                num = mid;
            }
        }

        return nullptr;
    }
}

const char* JonesUiText_Get(const char* pEnglish)
{
    if ( !pEnglish || g_language != JonesUiLanguage::German )
    {
        return pEnglish;
    }

    const JonesUiTextEntry* pEntry = LookupEntry(pEnglish);
    return pEntry ? pEntry->pGerman : pEnglish;
}

void JonesUiText_SetLanguage(JonesUiLanguage language)
{
    g_language = language;
}

JonesUiLanguage JonesUiText_GetLanguage(void)
{
    return g_language;
}

JonesUiLanguage JonesUiText_DetectGameLanguage(void)
{
    // The identified data release answers first: its row carries the two-letter language code.
    const char* pReleaseName = JonesMain_GetDataRelease();
    if ( pReleaseName )
    {
        const char* pLanguage = JonesData_GetReleaseLanguage(pReleaseName);
        if ( pLanguage && std::strcmp(pLanguage, "de") == 0 )
        {
            return JonesUiLanguage::German;
        }
    }

    // An unknown release: the game's own restart text tells the two languages apart. Before
    // jonesString_Startup the lookup answers NULL, which keeps the English default.
    const char* pRestart = jonesString_GetString("JONES_STR_RESTART");
    if ( pRestart && std::strcmp(pRestart, g_pGermanRestartText) == 0 )
    {
        return JonesUiLanguage::German;
    }

    return JonesUiLanguage::English;
}

void JonesUiText_ApplyConfig(void)
{
    char aLanguage[16] = { 0 };
    std::snprintf(aLanguage, sizeof(aLanguage), "%s", "auto");
    if ( stdConfig_HasStarted() )
    {
        static_cast<void>(stdConfig_GetString(JONESCONFIG_CFG_UI_LANGUAGE, aLanguage,
            sizeof(aLanguage), "auto"));
    }

    if ( std::strcmp(aLanguage, "de") == 0 )
    {
        JonesUiText_SetLanguage(JonesUiLanguage::German);
        return;
    }
    if ( std::strcmp(aLanguage, "en") == 0 )
    {
        JonesUiText_SetLanguage(JonesUiLanguage::English);
        return;
    }
    if ( std::strcmp(aLanguage, "auto") != 0 )
    {
        STDLOG_WARNING("JonesUiText: unknown ui.language value '%s', using 'auto'.\n",
            aLanguage);
    }

    JonesUiText_SetLanguage(JonesUiText_DetectGameLanguage());
}

#ifdef J3D_TEST
std::size_t JonesUiText_TableCountForTest(void)
{
    return STD_ARRAYLEN(g_aTextTable);
}

void JonesUiText_TableEntryForTest(std::size_t index, const char** pOutEnglish,
    const char** pOutGerman)
{
    if ( index < STD_ARRAYLEN(g_aTextTable) )
    {
        *pOutEnglish = g_aTextTable[index].pEnglish;
        *pOutGerman  = g_aTextTable[index].pGerman;
    }
}
#endif
