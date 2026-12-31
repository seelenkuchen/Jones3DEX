#!/bin/sh
# Checks that the Jones3D EX MSI takes over an existing Inno Setup install.
#
#   packaging/windows/check-msi-update.sh <msi> <staging-dir> <inno-setup.exe>
#
# Scenarios, each starting clean and cleaning up after itself:
#   a) per-user update in the default %LOCALAPPDATA%\Programs\Jones3D EX folder
#   b) per-user update in another folder whose path contains a space
#   c) refusal to update an all-users install in Program Files
#
# The Inno uninstaller is never run for the takeover scenarios because it
# keeps deleting in the background; scenario c runs it only to clean up.
#
# Runs in Git Bash on the Windows runner. MSYS2_ARG_CONV_EXCL is exported so
# installer switches are not rewritten, and every path passed to a tool goes
# through cygpath -w.
set -eu

usage()
{
    echo "usage: $0 <msi> <staging-dir> <inno-setup.exe>" >&2
    exit 2
}

if [ "$#" -ne 3 ]; then
    usage
fi

msi=$1
staging_dir=$2
setup=$3
if [ -z "$msi" ] || [ -z "$staging_dir" ] || [ -z "$setup" ]; then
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
if [ ! -f "$setup" ]; then
    echo "error: Inno setup not found: $setup" >&2
    exit 1
fi

# Keep Windows-style switches (/i, /qn, /VERYSILENT, /DIR=...) intact.
export MSYS2_ARG_CONV_EXCL="*"

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$script_dir/msi-check-lib.sh"

msi=$(CDPATH= cd -- "$(dirname -- "$msi")" && pwd)/$(basename -- "$msi")
staging_dir=$(CDPATH= cd -- "$staging_dir" && pwd)
setup=$(CDPATH= cd -- "$(dirname -- "$setup")" && pwd)/$(basename -- "$setup")
msi_win=$(cygpath -w "$msi")

default_installed="$LOCALAPPDATA/Programs/Jones3D EX"
shortcut="$APPDATA/Microsoft/Windows/Start Menu/Programs/Jones3D EX.lnk"
inno_key_hkcu="HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{598E10D7-6FD7-4BB2-AB85-F3B340E285F3}_is1"
program_files=$(cygpath -u "${PROGRAMFILES:-/c/Program Files}")
allusers_installed="$program_files/Jones3D EX"

work=$(mktemp -d "${TMPDIR:-/tmp}/jones3d-ex-msi-update.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

require_clean()
{
    if [ -e "$default_installed" ]; then
        echo "error: $default_installed already exists; remove it before running this check" >&2
        exit 1
    fi
}

cleanup_installed_dir()
{
    rm -rf "$1"
    rm -f "$shortcut"
}

# Checks the tree after the MSI takeover and prints files not in staging.
check_updated_tree()
{
    target=$1
    log=$2

    find "$staging_dir" -type f -print > "$work/staging-files.txt"
    while IFS= read -r src; do
        rel=${src#"$staging_dir"/}
        if [ ! -f "$target/$rel" ]; then
            echo "error: missing installed file: $rel" >&2
            exit 1
        fi
        if ! cmp -s "$src" "$target/$rel"; then
            echo "error: installed file differs from staging: $rel" >&2
            exit 1
        fi
    done < "$work/staging-files.txt"

    leftover=$(find "$target" -maxdepth 1 -name 'unins*' -print)
    if [ -n "$leftover" ]; then
        echo "error: Inno uninstaller files left after update:" >&2
        printf '%s\n' "$leftover" >&2
        exit 1
    fi

    check_uninstall_entries 1 "$log"

    if reg query "$inno_key_hkcu" >/dev/null 2>&1; then
        echo "error: Inno uninstall registry key still exists in HKCU" >&2
        exit 1
    fi

    if [ ! -f "$target/GameData/keep.txt" ]; then
        echo "error: user data missing after update: $target/GameData/keep.txt" >&2
        exit 1
    fi

    "$target/Jones3D.exe" --version

    (CDPATH= cd -- "$target" && find . -type f | LC_ALL=C sort) > "$work/target-files.txt"
    (CDPATH= cd -- "$staging_dir" && find . -type f | LC_ALL=C sort) > "$work/staging-rel.txt"
    echo "Files in $target but not in staging:"
    comm -23 "$work/target-files.txt" "$work/staging-rel.txt" | sed 's|^\./||'
}

scenario_per_user_default()
{
    echo "--- Scenario a: per-user update in the default folder ---"
    require_clean
    "$setup" /VERYSILENT /SUPPRESSMSGBOXES /CURRENTUSER /NORESTART
    if [ ! -f "$default_installed/Jones3D.exe" ]; then
        echo "error: Inno setup did not install to $default_installed" >&2
        exit 1
    fi
    mkdir -p "$default_installed/GameData"
    printf 'keep\n' > "$default_installed/GameData/keep.txt"
    if cmp -s "$default_installed/Jones3D.exe" "$staging_dir/Jones3D.exe"; then
        echo "error: Inno Jones3D.exe already equals staging; the update would prove nothing" >&2
        exit 1
    fi

    log="$work/update-a.log"
    run_msiexec "$log" ok /i "$msi_win" /qn /norestart
    check_updated_tree "$default_installed" "$log"

    uninstall_log="$work/uninstall-a.log"
    run_msiexec "$uninstall_log" ok /x "$msi_win" /qn /norestart
    if [ -e "$default_installed/Jones3D.exe" ]; then
        echo "error: Jones3D.exe still exists after uninstall" >&2
        exit 1
    fi
    if [ ! -f "$default_installed/GameData/keep.txt" ]; then
        echo "error: user data was removed by uninstall" >&2
        exit 1
    fi
    check_uninstall_entries 0 "$log"
    cleanup_installed_dir "$default_installed"
}

scenario_per_user_other_dir()
{
    echo "--- Scenario b: per-user update in another folder with a space ---"
    require_clean
    target="$work/Inno Install Folder With Space"
    if [ -e "$target" ]; then
        echo "error: $target already exists" >&2
        exit 1
    fi
    dir_win=$(cygpath -w "$target")
    "$setup" /VERYSILENT /SUPPRESSMSGBOXES /CURRENTUSER /NORESTART "/DIR=$dir_win"
    if [ ! -f "$target/Jones3D.exe" ]; then
        echo "error: Inno setup did not install to $target" >&2
        exit 1
    fi
    mkdir -p "$target/GameData"
    printf 'keep\n' > "$target/GameData/keep.txt"
    if cmp -s "$target/Jones3D.exe" "$staging_dir/Jones3D.exe"; then
        echo "error: Inno Jones3D.exe already equals staging; the update would prove nothing" >&2
        exit 1
    fi

    log="$work/update-b.log"
    run_msiexec "$log" ok /i "$msi_win" /qn /norestart
    if [ -e "$default_installed" ]; then
        echo "error: MSI created the default folder $default_installed" >&2
        exit 1
    fi
    check_updated_tree "$target" "$log"

    uninstall_log="$work/uninstall-b.log"
    run_msiexec "$uninstall_log" ok /x "$msi_win" /qn /norestart
    if [ -e "$target/Jones3D.exe" ]; then
        echo "error: Jones3D.exe still exists after uninstall" >&2
        exit 1
    fi
    if [ ! -f "$target/GameData/keep.txt" ]; then
        echo "error: user data was removed by uninstall" >&2
        exit 1
    fi
    if [ -e "$default_installed" ]; then
        echo "error: MSI created the default folder $default_installed" >&2
        exit 1
    fi
    check_uninstall_entries 0 "$log"
    cleanup_installed_dir "$target"
}

scenario_all_users()
{
    echo "--- Scenario c: refusal to update an all-users install ---"
    require_clean
    if [ -e "$allusers_installed" ]; then
        echo "error: $allusers_installed already exists" >&2
        exit 1
    fi
    "$setup" /VERYSILENT /SUPPRESSMSGBOXES /ALLUSERS /NORESTART
    if [ ! -f "$allusers_installed/Jones3D.exe" ]; then
        echo "error: Inno setup did not install to $allusers_installed" >&2
        exit 1
    fi
    before=$(sha256sum "$allusers_installed/Jones3D.exe" | cut -d' ' -f1)

    log="$work/update-c.log"
    run_msiexec "$log" fail /i "$msi_win" /qn /norestart
    if [ -e "$default_installed" ]; then
        echo "error: MSI created the default folder $default_installed" >&2
        exit 1
    fi
    after=$(sha256sum "$allusers_installed/Jones3D.exe" | cut -d' ' -f1)
    if [ "$before" != "$after" ]; then
        echo "error: all-users Jones3D.exe changed after the refused MSI install" >&2
        exit 1
    fi

    # The Inno uninstaller deletes in the background: wait until the exe is
    # gone, then let it finish removing the folder before cleaning up.
    "$allusers_installed/unins000.exe" /VERYSILENT /SUPPRESSMSGBOXES /NORESTART
    for i in $(seq 1 60); do
        if [ ! -f "$allusers_installed/Jones3D.exe" ]; then break; fi
        sleep 1
    done
    if [ -f "$allusers_installed/Jones3D.exe" ]; then
        echo "error: Inno uninstaller did not remove $allusers_installed/Jones3D.exe" >&2
        exit 1
    fi
    for i in $(seq 1 60); do
        if [ ! -e "$allusers_installed" ]; then break; fi
        sleep 1
    done
    rm -rf "$allusers_installed" 2>/dev/null || true
}

scenario_per_user_default
scenario_per_user_other_dir
scenario_all_users
