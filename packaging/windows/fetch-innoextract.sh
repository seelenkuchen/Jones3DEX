#!/bin/sh
# Fetches the official innoextract 1.9 Windows binary for the Windows package.
#
#   packaging/windows/fetch-innoextract.sh build/innoextract-windows
#
# The game's setup wizard unpacks the GOG Inno Setup installer with innoextract,
# looking for it next to Jones3D.exe first, so the Windows package carries it as
# a separate program. This is the upstream release build for Windows; nothing is
# compiled here. It runs on Linux and in Git Bash on a Windows runner.
#
# The URL and the SHA-256 below describe the exact release asset. Bump both when
# changing versions.
set -eu

usage()
{
    echo "usage: $0 <out-dir>" >&2
    exit 2
}

if [ "$#" -ne 1 ]; then
    usage
fi

out_dir=$1
if [ -z "$out_dir" ]; then
    usage
fi

innoextract_version=1.9
innoextract_url="https://github.com/dscharrer/innoextract/releases/download/${innoextract_version}/innoextract-${innoextract_version}-windows.zip"
innoextract_sha256="6989342c9b026a00a72a38f23b62a8e6a22cc5de69805cf47d68ac2fec993065"

mkdir -p "$out_dir"
out_dir=$(CDPATH= cd -- "$out_dir" && pwd)

work=$(mktemp -d "${TMPDIR:-/tmp}/jones3d-ex-innoextract-win.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

archive="$work/innoextract-${innoextract_version}-windows.zip"
if command -v curl >/dev/null 2>&1; then
    curl -fL --retry 3 -o "$archive" "$innoextract_url"
elif command -v wget >/dev/null 2>&1; then
    wget -O "$archive" "$innoextract_url"
else
    echo "error: curl or wget is needed to download innoextract" >&2
    exit 1
fi
echo "${innoextract_sha256}  ${archive}" | sha256sum -c -

unpacked="$work/unpacked"
mkdir -p "$unpacked"
if command -v unzip >/dev/null 2>&1; then
    unzip -q "$archive" -d "$unpacked"
elif command -v python3 >/dev/null 2>&1; then
    python3 -m zipfile -e "$archive" "$unpacked"
elif command -v python >/dev/null 2>&1; then
    python -m zipfile -e "$archive" "$unpacked"
else
    echo "error: unzip or python (zipfile module) is needed to extract the innoextract archive" >&2
    exit 1
fi

if [ ! -f "$unpacked/innoextract.exe" ]; then
    echo "error: innoextract.exe not found in $innoextract_url" >&2
    exit 1
fi
if [ ! -d "$unpacked/license" ]; then
    echo "error: the license/ directory is missing from $innoextract_url" >&2
    exit 1
fi

cp "$unpacked/innoextract.exe" "$out_dir/innoextract.exe"
chmod +x "$out_dir/innoextract.exe"

licenses="$out_dir/license"
mkdir -p "$licenses"
for license_file in "$unpacked"/license/*; do
    if [ -f "$license_file" ]; then
        cp "$license_file" "$licenses/$(basename "$license_file")"
    fi
done
if [ -z "$(ls -A "$licenses")" ]; then
    echo "error: no license files copied from $innoextract_url" >&2
    exit 1
fi

printf '%s\n' "$out_dir/innoextract.exe"
