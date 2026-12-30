# ADR-0044: The Windows installer and bundled innoextract

- **Status:** Accepted
- **Date:** 2026-12-01
- **Relates to:** [ADR-0032](ADR-0032-packages-and-game-data-location.md), [ADR-0034](ADR-0034-setup-wizard.md)

## Context

The Windows release was a zip (ADR-0032). It has no installer, no Start-menu entry and no uninstall entry,
and players must find `Jones3D.exe` in a folder they extracted themselves. It also shipped without
`innoextract`, so the setup wizard (ADR-0034) could not unpack GOG installer files on Windows while the
Linux AppImage could.

## Decision

1. **Ship an Inno Setup 6 installer** as `Jones3D_EX-<version>-windows-x64-setup.exe` from 0.7.1-beta,
   next to the zip. The zip stays for players who want no install.
2. **Per-user by default:** the setup installs into `%LOCALAPPDATA%\Programs\Jones3D EX` without an
   administrator prompt. Its first page offers an all-users install instead, which needs administrator
   rights and installs into `C:\Program Files\Jones3D EX`. It shows the project licence
   (`licenses/LICENSE`, the AGPL text) before installing, adds a Start-menu entry, an optional desktop
   shortcut, a "Launch Jones3D EX" tick on the last page and an uninstall entry under Settings > Apps.
3. **Uninstall keeps user data:** it removes only the installed program files. `%APPDATA%\Jones3DEX` and a
   `GameData` folder the setup wizard put next to the game stay for the player to delete.
4. **Bundle innoextract 1.9** (zlib licence) in both the setup and the zip, so GOG installer files work on
   Windows as on Linux. Its official Windows build is downloaded at release time and pinned by SHA-256;
   the executable is never committed. Its licence files ship in `licenses/innoextract/`.
5. **No code signing yet** (owner decision pending). Until the binaries are signed, Windows SmartScreen may
   show "Windows protected your PC"; the docs tell players to choose **More info**, then **Run anyway**.
6. **The setup is not compressed and carries version details:** it uses `Compression=none`, and sets
   `VersionInfoVersion` and `VersionInfoProductTextVersion` from the app version. On 2026-12-31 Microsoft
   Defender flagged the unsigned LZMA2 setup of v0.10.4 on VirusTotal, while an uncompressed test build with
   version details was not flagged by it; some other engines still flag it. The setup grows from about 6 MB
   to about 13 MB.

## Alternatives considered

- **WiX/MSI via CPack:** rejected; the install wizard is harder to customise and MSI is
  enterprise-oriented.
- **NSIS:** viable; Inno Setup was chosen for its simpler script and built-in per-user mode.
- **Zip only:** the status quo; it keeps the missing installer, Start-menu entry, uninstall entry and
  innoextract.

## Consequences

- `release.yml` installs Inno Setup on the Windows runner and downloads the pinned innoextract archive at
  release time.
- Unsigned setup and `Jones3D.exe` may trigger SmartScreen warnings until code signing is decided.
- With an all-users install in Program Files the program folder is not writable, so the setup wizard does
  not offer **Next to the game** there; with the default per-user install it does. This follows the
  existing writability rule of ADR-0034.
