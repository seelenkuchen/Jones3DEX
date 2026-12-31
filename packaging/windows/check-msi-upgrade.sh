#!/bin/sh
# Checks MSI to newer MSI upgrades, including taking over an Inno install.
#
#   packaging/windows/check-msi-upgrade.sh <old.msi> <old-staging>
#       <same-version.msi> <new.msi> <new-staging> <inno-setup.exe>
#
# Scenarios, each starting clean and cleaning up after itself:
#   a) default folder: old.msi, same-version.msi, new.msi, then old.msi must
#      fail; uninstall new.msi and keep user data
#   b) old.msi with INSTALLDIR on the command line, then new.msi without it
#   c) Inno setup in a folder with a space, then old.msi, then new.msi
#
# Runs in Git Bash on the Windows runner. MSYS2_ARG_CONV_EXCL is exported so
# installer switches are not rewritten, and every path passed to a tool goes
# through cygpath -w.
set -eu

usage()
{
    echo "usage: $0 <old.msi> <old-staging> <same-version.msi> <new.msi> <new-staging> <inno-setup.exe>" >&2
    exit 2
}

if [ "$#" -ne 6 ]; then
    usage
fi

old_msi=$1
old_staging=$2
same_msi=$3
new_msi=$4
new_staging=$5
setup=$6
if [ -z "$old_msi" ] || [ -z "$old_staging" ] || [ -z "$same_msi" ] || [ -z "$new_msi" ] || [ -z "$new_staging" ] || [ -z "$setup" ]; then
    usage
fi
if [ ! -f "$old_msi" ]; then
    echo "error: old MSI not found: $old_msi" >&2
    exit 1
fi
if [ ! -d "$old_staging" ]; then
    echo "error: old staging directory not found: $old_staging" >&2
    exit 1
fi
if [ ! -f "$same_msi" ]; then
    echo "error: same-version MSI not found: $same_msi" >&2
    exit 1
fi
if [ ! -f "$new_msi" ]; then
    echo "error: new MSI not found: $new_msi" >&2
    exit 1
fi
if [ ! -d "$new_staging" ]; then
    echo "error: new staging directory not found: $new_staging" >&2
    exit 1
fi
if [ ! -f "$setup" ]; then
    echo "error: Inno setup not found: $setup" >&2
    exit 1
fi

# Keep Windows-style switches (/i, /qn, /VERYSILENT, /DIR=...) intact.
export MSYS2_ARG_CONV_EXCL="*"

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$script_dir/msi-check-lib.sh"

old_msi=$(CDPATH= cd -- "$(dirname -- "$old_msi")" && pwd)/$(basename -- "$old_msi")
old_staging=$(CDPATH= cd -- "$old_staging" && pwd)
same_msi=$(CDPATH= cd -- "$(dirname -- "$same_msi")" && pwd)/$(basename -- "$same_msi")
new_msi=$(CDPATH= cd -- "$(dirname -- "$new_msi")" && pwd)/$(basename -- "$new_msi")
new_staging=$(CDPATH= cd -- "$new_staging" && pwd)
setup=$(CDPATH= cd -- "$(dirname -- "$setup")" && pwd)/$(basename -- "$setup")

old_msi_win=$(cygpath -w "$old_msi")
same_msi_win=$(cygpath -w "$same_msi")
new_msi_win=$(cygpath -w "$new_msi")

default_installed="$LOCALAPPDATA/Programs/Jones3D EX"
shortcut="$APPDATA/Microsoft/Windows/Start Menu/Programs/Jones3D EX.lnk"
desktop_shortcut="$USERPROFILE/Desktop/Jones3D EX.lnk"

work=$(mktemp -d "${TMPDIR:-/tmp}/jones3d-ex-msi-upgrade.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

check_installed_tree()
{
    target=$1
    expected=$2
    log=$3

    if ! diff -r --exclude=GameData "$target" "$expected"; then
        echo "error: installed tree differs from $expected" >&2
        exit 1
    fi
    check_uninstall_entries 1 "$log"
    if [ ! -f "$target/GameData/keep.txt" ]; then
        echo "error: user data missing: $target/GameData/keep.txt" >&2
        exit 1
    fi
}

scenario_default_folder()
{
    echo "--- Scenario a: default folder upgrades ---"
    require_clean

    log="$work/old-a.log"
    run_msiexec "$log" ok /i "$old_msi_win" /qn /norestart
    mkdir -p "$default_installed/GameData"
    printf 'keep\n' > "$default_installed/GameData/keep.txt"
    check_installed_tree "$default_installed" "$old_staging" "$log"

    log="$work/same-a.log"
    run_msiexec "$log" ok /i "$same_msi_win" /qn /norestart
    check_installed_tree "$default_installed" "$new_staging" "$log"

    log="$work/new-a.log"
    run_msiexec "$log" ok /i "$new_msi_win" /qn /norestart
    check_installed_tree "$default_installed" "$new_staging" "$log"

    log="$work/old-again-a.log"
    run_msiexec "$log" fail /i "$old_msi_win" /qn /norestart
    check_installed_tree "$default_installed" "$new_staging" "$log"

    log="$work/uninstall-a.log"
    run_msiexec "$log" ok /x "$new_msi_win" /qn /norestart
    check_uninstall_entries 0 "$log"
    if [ ! -f "$default_installed/GameData/keep.txt" ]; then
        echo "error: user data was removed by uninstall" >&2
        exit 1
    fi
    cleanup_installed_dir "$default_installed"
}

scenario_custom_folder()
{
    echo "--- Scenario b: old MSI with INSTALLDIR on the command line ---"
    require_clean
    target="$work/msi-custom-folder"
    target_win=$(cygpath -w "$target")

    log="$work/old-b.log"
    run_msiexec "$log" ok /i "$old_msi_win" /qn /norestart "INSTALLDIR=$target_win"
    if [ -e "$default_installed" ]; then
        echo "error: MSI created the default folder $default_installed" >&2
        exit 1
    fi
    mkdir -p "$target/GameData"
    printf 'keep\n' > "$target/GameData/keep.txt"
    check_installed_tree "$target" "$old_staging" "$log"

    log="$work/new-b.log"
    run_msiexec "$log" ok /i "$new_msi_win" /qn /norestart
    if [ -e "$default_installed" ]; then
        echo "error: MSI created the default folder $default_installed" >&2
        exit 1
    fi
    check_installed_tree "$target" "$new_staging" "$log"

    log="$work/uninstall-b.log"
    run_msiexec "$log" ok /x "$new_msi_win" /qn /norestart
    check_uninstall_entries 0 "$log"
    cleanup_installed_dir "$target"
}

scenario_inno_folder()
{
    echo "--- Scenario c: Inno install in a folder with a space ---"
    require_clean
    target="$work/Inno Folder With Space"
    target_win=$(cygpath -w "$target")

    "$setup" /VERYSILENT /SUPPRESSMSGBOXES /CURRENTUSER /NORESTART "/DIR=$target_win"
    if [ ! -f "$target/Jones3D.exe" ]; then
        echo "error: Inno setup did not install to $target" >&2
        exit 1
    fi

    log="$work/old-c.log"
    run_msiexec "$log" ok /i "$old_msi_win" /qn /norestart
    if [ -e "$default_installed" ]; then
        echo "error: MSI created the default folder $default_installed" >&2
        exit 1
    fi
    mkdir -p "$target/GameData"
    printf 'keep\n' > "$target/GameData/keep.txt"
    check_installed_tree "$target" "$old_staging" "$log"

    log="$work/new-c.log"
    run_msiexec "$log" ok /i "$new_msi_win" /qn /norestart
    if [ -e "$default_installed" ]; then
        echo "error: MSI created the default folder $default_installed" >&2
        exit 1
    fi
    check_installed_tree "$target" "$new_staging" "$log"

    log="$work/uninstall-c.log"
    run_msiexec "$log" ok /x "$new_msi_win" /qn /norestart
    check_uninstall_entries 0 "$log"
    cleanup_installed_dir "$target"
}

scenario_desktop_shortcut_msi()
{
    echo "--- Scenario d: MSI desktop shortcut option ---"
    require_clean
    if [ -e "$desktop_shortcut" ]; then
        echo "error: $desktop_shortcut already exists; remove it before running this check" >&2
        exit 1
    fi

    log="$work/old-d.log"
    run_msiexec "$log" ok /i "$old_msi_win" /qn /norestart "INSTALLDESKTOPSHORTCUT=1"
    if [ ! -f "$desktop_shortcut" ]; then
        echo "error: old MSI did not create desktop shortcut: $desktop_shortcut" >&2
        exit 1
    fi
    mkdir -p "$default_installed/GameData"
    printf 'keep\n' > "$default_installed/GameData/keep.txt"
    check_installed_tree "$default_installed" "$old_staging" "$log"

    log="$work/new-d.log"
    run_msiexec "$log" ok /i "$new_msi_win" /qn /norestart
    check_installed_tree "$default_installed" "$new_staging" "$log"
    if [ ! -f "$desktop_shortcut" ]; then
        echo "error: new MSI did not keep desktop shortcut: $desktop_shortcut" >&2
        exit 1
    fi

    log="$work/uninstall-d.log"
    run_msiexec "$log" ok /x "$new_msi_win" /qn /norestart
    check_uninstall_entries 0 "$log"
    if [ -e "$desktop_shortcut" ]; then
        echo "error: uninstall did not remove desktop shortcut: $desktop_shortcut" >&2
        exit 1
    fi
    cleanup_installed_dir "$default_installed"
}

scenario_desktop_shortcut_inno()
{
    echo "--- Scenario e: Inno desktop shortcut task ---"
    require_clean
    if [ -e "$desktop_shortcut" ]; then
        echo "error: $desktop_shortcut already exists; remove it before running this check" >&2
        exit 1
    fi

    "$setup" /VERYSILENT /SUPPRESSMSGBOXES /CURRENTUSER /NORESTART /TASKS=desktopicon
    if [ ! -f "$default_installed/Jones3D.exe" ]; then
        echo "error: Inno setup did not install to $default_installed" >&2
        exit 1
    fi
    if [ ! -f "$desktop_shortcut" ]; then
        echo "error: Inno setup did not create desktop shortcut: $desktop_shortcut" >&2
        exit 1
    fi

    log="$work/old-e.log"
    run_msiexec "$log" ok /i "$old_msi_win" /qn /norestart
    mkdir -p "$default_installed/GameData"
    printf 'keep\n' > "$default_installed/GameData/keep.txt"
    check_installed_tree "$default_installed" "$old_staging" "$log"
    if [ ! -f "$desktop_shortcut" ]; then
        echo "error: old MSI did not keep desktop shortcut: $desktop_shortcut" >&2
        exit 1
    fi

    log="$work/uninstall-e.log"
    run_msiexec "$log" ok /x "$old_msi_win" /qn /norestart
    check_uninstall_entries 0 "$log"
    if [ -e "$desktop_shortcut" ]; then
        echo "error: uninstall did not remove desktop shortcut: $desktop_shortcut" >&2
        exit 1
    fi
    cleanup_installed_dir "$default_installed"
}

scenario_default_folder
scenario_custom_folder
scenario_inno_folder
scenario_desktop_shortcut_msi
scenario_desktop_shortcut_inno
