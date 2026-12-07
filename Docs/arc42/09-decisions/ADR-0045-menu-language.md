# ADR-0045: The menu language follows the game data

- **Status:** Accepted
- **Date:** 2026-12-07
- **Relates to:** [ADR-0021](ADR-0021-detect-game-data.md), [ADR-0026](ADR-0026-in-game-menus.md),
  [ADR-0028](ADR-0028-modern-menu-style-and-always-on-gamepad.md), [ADR-0034](ADR-0034-setup-wizard.md)

## Context

The original dialogs took every label from the game's string table (`misc\jonesstrings.uni`), so a German
copy of the game showed German dialogs. The Babylon menus (M7 and later) added screens, rows and help texts
the original never had. They were English literals in code, so with German data players saw a mix: the
game's own entries in German, everything new in English. The German table is also Latin-1, while the menus
draw UTF-8, so its umlauts came out as `?`.

## Decision

1. **One translation table in code, keyed by the English text.** `JonesUiText_Get` (in
   `Jones3D/Platform/Babylon/JonesUiText.cpp`) returns the German UTF-8 text for an English menu text when
   the German menu language is active, and the English text otherwise. Every text the Babylon menus write
   themselves goes through it. Entries the game's string table answers (`JONES_STR_*`) keep coming from the
   game; only their English fallbacks go through the table. Formatted texts use the format string as the
   key; a sentence is one key, so a translation can reorder words.
2. **The language follows the game data.** The known-release table (ADR-0021) names each release's language.
   For unknown data the game's own `JONES_STR_RESTART` text decides: the German game's "&Kapitel neu starten"
   means German. Anything else is English.
3. **A player override:** Options > Gameplay > Menu language (`ui.language`: `auto`, `en`, `de`). Screens
   pick up a change when they are built next.
4. **Game text is converted once at the menu boundary.** Text from the game's string table is Latin-1 and is
   converted to UTF-8 (`JonesUiContext_Latin1ToUtf8`) where the menus take it; the table's own German is
   stored as UTF-8. Babylon's built-in widget words (the Toggle row's on and off values) come from the skin,
   which the game fills from the same table.
5. **The setup wizard stays English for now** (owner, 2026-12-07). It runs before any game data is known.

## Alternatives considered

- **New `JONES_STR_*` keys in a separate `.uni` file per language:** keeps the original format, but needs a
  file next to the data and a lookup per key name; the English-keyed table keeps call sites readable and the
  English text usable without any file.
- **The operating system's language:** a German player with English data would get German menus and English
  game text, the mix this decision removes.

## Consequences

- German menus with German data, with no setting. A third language is one more column in the table and one
  more language code in the release rows.
- The table's sort order, uniqueness and UTF-8 are checked by `JonesUiTextTest`, and a test builds every menu
  screen with German active and fails on any text that is still an English table key.
- German texts are longer; fixed-width spots (the Button Layout "Not bound" cell, the longest Display row
  names) need an eye on a real display.
- The wizard's English text and its toggle words stay English, also when the menu language is German.
