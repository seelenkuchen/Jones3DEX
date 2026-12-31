# ADR-0054: The Windows MSI installer

- **Status:** Accepted
- **Date:** 2026-12-31
- **Relates to:** [ADR-0032](ADR-0032-packages-and-game-data-location.md), [ADR-0034](ADR-0034-setup-wizard.md), [ADR-0044](ADR-0044-windows-installer.md)

## Context

[ADR-0044](ADR-0044-windows-installer.md) shipped an Inno Setup installer for Windows. Antivirus engines
flagged every Inno Setup build on VirusTotal: LZMA2, zip and uncompressed builds, and Inno Setup 6.7.4 and
7.1.1 alike. It was a false positive on an unsigned installer. Download sites did not list the game because
of it, while the zip and the MSI with the same files had no detections (2026-12-31).

## Decision

1. **A WiX 3 MSI replaces the Inno Setup installer from 0.11.0** as
   `Jones3D_EX-<version>-windows-x64.msi`, built with WiX 3.14.1 from
   `packaging/windows/jones3d-ex.wxs` by `build-msi.sh`. The zip stays for players who want no install.
2. **Per-user only.** The MSI installs into `%LOCALAPPDATA%\Programs\Jones3D EX`, or into the folder of an
   existing install, without an administrator prompt. It shows the project licence (`licenses/LICENSE`, the
   AGPL text) before installing, adds a Start-menu entry, an optional desktop shortcut (an existing one is
   kept), a "Launch Jones3D EX" tick on the last page and an uninstall entry under Settings > Apps.
3. **An existing setup install is taken over.** A per-user Inno Setup install is updated by installing over
   it in the same folder; the MSI removes the Inno uninstaller files and its uninstall entry, so one entry
   stays under Settings > Apps. The Inno uninstaller is not run because it keeps deleting in the background.
   An all-users setup install in Program Files is refused with a message.
4. **MSI to MSI updates work in place.** A newer MSI replaces an older one, and hotfixes with the same
   numeric version replace the installed one. An older MSI is refused.
5. **User data is never touched.** The MSI removes only the installed program files. `%APPDATA%\Jones3DEX`
   and a `GameData` folder next to the game stay for the player to delete.
6. **Bundle innoextract 1.9** (zlib licence) in the MSI as in the zip, so GOG installer files work on Windows
   as on Linux. Its official Windows build is downloaded at release time and pinned by SHA-256; the
   executable is never committed. Its licence files ship in `licenses/innoextract/`.
7. **No code signing yet** (owner decision pending). Until the binaries are signed, Windows SmartScreen may
   show "Windows protected your PC"; the docs tell players to choose **More info**, then **Run anyway**.

## Alternatives considered

- **Inno Setup repacked or Inno Setup 7:** rejected; every tested build, repack and version was still flagged
  by antivirus engines on VirusTotal.
- **Zip only:** rejected; it loses the easy install, Start-menu entry, uninstall entry and update in place.
- **Code signing:** open; it could reduce warnings, but is no guarantee against false positives, and the owner
  has not decided on a certificate yet.

## Consequences

- Every Windows release is scanned on VirusTotal before publishing, and a detection blocks the release.
- There is no all-users install any more; an all-users Inno Setup install must be uninstalled first.
- The MSI's fixed UpgradeCode must never change, or upgrades and uninstall entries break.
- `release.yml` builds and checks the MSI and its updates on the Windows runner; Inno Setup is no longer
  installed there.
