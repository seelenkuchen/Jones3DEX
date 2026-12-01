#!/bin/sh
# Regenerates packaging/windows/jones3d-ex.ico from packaging/linux/jones3d-ex.svg so the
# Windows Jones3D.exe carries the same art the Linux package uses in Explorer, the taskbar
# and installer shortcuts.
#
#   packaging/windows/make-icon.sh
#
# rsvg-convert renders the SVG to a PNG at each icon size; magick combines the PNGs into the
# multi-size .ico. The .ico is committed, so a normal build needs neither tool: run this
# script only to change the art. The sizes 16, 24, 32, 48, 64, 128 and 256 cover the small
# shell sizes and the large taskbar and installer sizes; magick stores every entry as a
# 32-bit BMP (DIB) bitmap, which is valid on Windows Vista and later.
#
# Needs rsvg-convert (librsvg) and magick (ImageMagick 7) on PATH. The output depends on both
# tools' versions, so regenerate with matching copies to keep the committed .ico reproducible.
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
svg="$script_dir/../linux/jones3d-ex.svg"
out="$script_dir/jones3d-ex.ico"

if [ ! -f "$svg" ]; then
    echo "error: no source SVG at $svg" >&2
    exit 1
fi

for tool in rsvg-convert magick; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "error: $tool is needed to build the icon" >&2
        exit 1
    fi
done

sizes="16 24 32 48 64 128 256"

work=$(mktemp -d "${TMPDIR:-/tmp}/jones3d-ex-icon.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

set --
for size in $sizes; do
    png="$work/$size.png"
    rsvg-convert -w "$size" -h "$size" -o "$png" "$svg"
    set -- "$@" "$png"
done

magick "$@" "$out"
printf '%s\n' "$out"
