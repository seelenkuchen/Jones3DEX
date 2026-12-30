; Jones3D EX - Inno Setup 6 script for the Windows installer.
;
; Builds Jones3D_EX-<version>-windows-x64-setup.exe from a staging directory
; produced by `cmake --install <build> --component game` (which carries
; Jones3D.exe, Data/, README.md, CHANGELOG.md, licenses/ and, when
; JONES3D_INNOEXTRACT_DIR is set, innoextract.exe plus licenses/innoextract/).
;
; Usage (all three defines are required):
;   ISCC /DAppVersion=0.7.1 /DSourceDir=C:\path\staging /DOutputDir=C:\path\out jones3d-ex.iss
;
; The CI job that runs this is `windows-zip` in .github/workflows/release.yml.
; Keep jones3d-ex.ico next to this file; if it is absent the default Inno
; Setup icon is used.

; ---------------------------------------------------------------------------
; Required command-line defines
; ---------------------------------------------------------------------------
#ifndef AppVersion
  #error "AppVersion is not defined; pass /DAppVersion=<version>"
#endif
#ifndef SourceDir
  #error "SourceDir is not defined; pass /DSourceDir=<staging directory>"
#endif
#ifndef OutputDir
  #error "OutputDir is not defined; pass /DOutputDir=<output directory>"
#endif

; cmake --install puts the project license in licenses/LICENSE, not at the
; staging root, so look for the real path and set LicenseFile only if present.
#define LicenseSrc AddBackslash(SourceDir) + "licenses\LICENSE"

; VersionInfoVersion takes only numbers, so cut off any "-" suffix
; (for example 0.8.0-experimental-1 becomes 0.8.0).
#if Pos("-", AppVersion) > 0
  #define NumericVersion Copy(AppVersion, 1, Pos("-", AppVersion) - 1)
#else
  #define NumericVersion AppVersion
#endif

[Setup]
; Fixed application identity. Never change it once a release is published,
; or upgrades and uninstall entries break.
AppId={{598E10D7-6FD7-4BB2-AB85-F3B340E285F3}
AppName=Jones3D EX
AppVersion={#AppVersion}
AppPublisher=Jones3D EX project
AppPublisherURL=https://github.com/seelenkuchen/Jones3DEX
AppSupportURL=https://github.com/seelenkuchen/Jones3DEX
DefaultDirName={autopf}\Jones3D EX
DefaultGroupName=Jones3D EX
DisableProgramGroupPage=yes
; Per-user by default (no UAC prompt), with a dialog offering a full
; all-users install into Program Files.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
WizardStyle=modern
; Not compressed on purpose: Microsoft Defender flagged the unsigned LZMA2
; setup of v0.10.4 as a false positive but not an uncompressed test build.
; Scan on VirusTotal before changing this.
Compression=none
SolidCompression=no
VersionInfoVersion={#NumericVersion}
VersionInfoProductTextVersion={#AppVersion}
VersionInfoCopyright=Copyright (C) OpenJones3D contributors. Licensed under the GNU AGPL v3.
OutputDir={#OutputDir}
OutputBaseFilename=Jones3D_EX-{#AppVersion}-windows-x64-setup
UninstallDisplayIcon={app}\Jones3D.exe
UninstallDisplayName=Jones3D EX
#if FileExists(AddBackslash(SourcePath) + "jones3d-ex.ico")
SetupIconFile={#SourcePath}\jones3d-ex.ico
#endif
#if FileExists(LicenseSrc)
LicenseFile={#LicenseSrc}
#endif

[Files]
; The whole staged tree, layout preserved.
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Jones3D EX"; Filename: "{app}\Jones3D.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\Jones3D EX"; Filename: "{app}\Jones3D.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

; No [UninstallDelete] on purpose: the game keeps user data in %APPDATA%\Jones3DEX
; and may create GameData\ next to Jones3D.exe. Uninstall removes only the files
; this setup installed; both data locations survive it.

[Run]
Filename: "{app}\Jones3D.exe"; Description: "Launch Jones3D EX"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent
