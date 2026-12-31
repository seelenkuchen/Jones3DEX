#!/bin/sh
# Regenerates the WiX installer dialog and banner bitmaps from
# packaging/linux/jones3d-ex.svg so the Windows MSI uses the same art as the
# Linux package and the Windows icon.
#
#   packaging/windows/make-installer-art.sh
#
# rsvg-convert renders the SVG to PNGs at the two icon sizes; magick composes
# the dialog background and banner. The BMPs are committed, so a normal build
# needs neither tool: run this script only to change the art. Both files are
# uncompressed BMP3 bitmaps with an 8-bit palette, which WiX and Windows
# Installer accept for WixUIDialogBmp and WixUIBannerBmp.
#
# Needs rsvg-convert (librsvg) and magick (ImageMagick 7) on PATH. The output
# depends on both tools' versions, so regenerate with matching copies to keep
# the committed .bmp files reproducible.
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
svg="$script_dir/../linux/jones3d-ex.svg"
dialog="$script_dir/installer-dialog.bmp"
banner="$script_dir/installer-banner.bmp"

if [ ! -f "$svg" ]; then
    echo "error: no source SVG at $svg" >&2
    exit 1
fi

for tool in rsvg-convert magick; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "error: $tool is needed to build the installer art" >&2
        exit 1
    fi
done

work=$(mktemp -d "${TMPDIR:-/tmp}/jones3d-ex-installer-art.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

rsvg-convert -w 120 -h 120 -o "$work/icon-120.png" "$svg"
rsvg-convert -w 46 -h 46 -o "$work/icon-46.png" "$svg"

# Dialog: 493x312 white page, a 164x312 vertical brown strip on the left and
# the icon at 120x120 at +22+96.
magick -size 493x312 xc:white \
    \( -size 164x312 gradient:'#3a2a18-#120c06' \) -geometry +0+0 -composite \
    "$work/icon-120.png" -geometry +22+96 -composite \
    -type Palette -depth 8 -compress none "BMP3:$dialog"

# Banner: 493x58 white strip with the icon at 46x46 at +438+6.
magick -size 493x58 xc:white \
    "$work/icon-46.png" -geometry +438+6 -composite \
    -type Palette -depth 8 -compress none "BMP3:$banner"

printf '%s\n' "$dialog" "$banner"
