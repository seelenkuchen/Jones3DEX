#!/bin/sh
# Checks a fresh per-user install and uninstall of the Jones3D EX MSI.
#
#   packaging/windows/check-msi.sh <msi> <staging-dir>
#
# Installs silently into %LOCALAPPDATA%\Programs\Jones3D EX, compares the
# installed tree with the staging directory, checks the Start-menu shortcut
# and the uninstall registry entry, runs Jones3D.exe --version, keeps a file
# in GameData across the uninstall and verifies everything else is removed.
#
# Runs in Git Bash on the Windows runner. MSYS2_ARG_CONV_EXCL is exported so
# msiexec switches are not rewritten, and every path passed to a tool goes
# through cygpath -w.
set -eu

usage()
{
    echo "usage: $0 <msi> <staging-dir>" >&2
    exit 2
}

if [ "$#" -ne 2 ]; then
    usage
fi

msi=$1
staging_dir=$2
if [ -z "$msi" ] || [ -z "$staging_dir" ]; then
    usage
fi
if [ ! -f "$msi" ]; then
    echo "error: MSI not found: $msi" >&2
    exit 1
fi
if [ ! -d "$staging_dir" ]; then
    echo "error: staging directory not found: $staging_dir" >&2
    exit 1
fi

# Keep Windows-style switches (/i, /qn, /norestart, /l*v) intact.
export MSYS2_ARG_CONV_EXCL="*"

msi=$(CDPATH= cd -- "$(dirname -- "$msi")" && pwd)/$(basename -- "$msi")
staging_dir=$(CDPATH= cd -- "$staging_dir" && pwd)
msi_win=$(cygpath -w "$msi")

installed="$LOCALAPPDATA/Programs/Jones3D EX"
shortcut="$APPDATA/Microsoft/Windows/Start Menu/Programs/Jones3D EX.lnk"

if [ -e "$installed" ]; then
    echo "error: $installed already exists; remove it before running this check" >&2
    exit 1
fi

work=$(mktemp -d "${TMPDIR:-/tmp}/jones3d-ex-msi-check.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

install_log="$work/install.log"
install_log_win=$(cygpath -w "$install_log")
if ! msiexec /i "$msi_win" /qn /norestart /l*v "$install_log_win"; then
    echo "Silent install failed, install log:" >&2
    cat "$install_log" >&2 || echo "(no install log)" >&2
    exit 1
fi

if ! diff -r "$installed" "$staging_dir"; then
    echo "error: installed tree differs from $staging_dir" >&2
    exit 1
fi

if [ ! -f "$shortcut" ]; then
    echo "error: Start-menu shortcut missing: $shortcut" >&2
    exit 1
fi

# Windows Installer registers the per-user product under
# HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\{ProductCode} on
# the runner, not HKCU, so count both hives (64-bit view).
count_uninstall_entries()
{
    hkcu=$(reg query "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /v DisplayName 2>/dev/null | tr -d '\r' | grep -cE '^[[:space:]]*DisplayName[[:space:]]+REG_SZ[[:space:]]+Jones3D EX[[:space:]]*$' || true)
    hklm=$(reg query "HKLM\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /v DisplayName 2>/dev/null | tr -d '\r' | grep -cE '^[[:space:]]*DisplayName[[:space:]]+REG_SZ[[:space:]]+Jones3D EX[[:space:]]*$' || true)
    echo $((hkcu + hklm))
}

dump_uninstall_diagnostics()
{
    echo "--- reg query HKCU Uninstall ---" >&2
    reg query "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /f "Jones3D EX" /d >&2 2>&1 || true
    echo "--- reg query HKLM Uninstall ---" >&2
    reg query "HKLM\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /f "Jones3D EX" /d >&2 2>&1 || true
    echo "--- reg query HKLM WOW6432Node Uninstall ---" >&2
    reg query "HKLM\\Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /f "Jones3D EX" /d >&2 2>&1 || true
    echo "--- install log lines ---" >&2
    iconv -f UTF-16LE -t UTF-8 "$install_log" 2>&1 | grep -E 'ALLUSERS|MSIINSTALLPERUSER|ProductCode|RegisterProduct|Uninstall' | head -n 60 >&2 || true
}

check_uninstall_entries()
{
    expected=$1
    found=$(count_uninstall_entries)
    if [ "$found" -ne "$expected" ]; then
        echo "error: expected $expected Jones3D EX uninstall entries, found $found" >&2
        dump_uninstall_diagnostics
        exit 1
    fi
}

check_uninstall_entries 1

"$installed/Jones3D.exe" --version

mkdir -p "$installed/GameData"
printf 'keep\n' > "$installed/GameData/keep.txt"

if ! msiexec /x "$msi_win" /qn /norestart; then
    echo "error: silent uninstall failed" >&2
    exit 1
fi

check_uninstall_entries 0

if [ -e "$shortcut" ]; then
    echo "error: Start-menu shortcut still exists after uninstall: $shortcut" >&2
    exit 1
fi

if [ ! -f "$installed/GameData/keep.txt" ]; then
    echo "error: user data was removed by uninstall: $installed/GameData/keep.txt" >&2
    exit 1
fi

remaining=$(find "$installed" -mindepth 1 | LC_ALL=C sort)
expected=$(printf '%s\n%s' "$installed/GameData" "$installed/GameData/keep.txt")
if [ "$remaining" != "$expected" ]; then
    echo "error: unexpected files left after uninstall:" >&2
    printf '%s\n' "$remaining" >&2
    exit 1
fi

rm -rf "$installed/GameData"
rmdir "$installed" 2>/dev/null || true
