#!/bin/sh
# Builds the Jones3D EX Windows MSI with WiX 3.14.1.
#
#   packaging/windows/build-msi.sh <version> <staging-dir> <out-dir>
#
# The staging directory is the tree produced by
# `cmake --install <build> --component game`. It is harvested with heat into
# files.wxs, combined with jones3d-ex.wxs, and linked into
# <out-dir>/Jones3D_EX-<version>-windows-x64.msi.
#
# Runs in Git Bash on the Windows runner. WIX must point to the WiX folder;
# its tools are in $WIX/bin. MSYS2_ARG_CONV_EXCL is exported so tool options
# are not rewritten, and every path passed to a tool goes through cygpath -w.
set -eu

usage()
{
    echo "usage: $0 <version> <staging-dir> <out-dir>" >&2
    exit 2
}

if [ "$#" -ne 3 ]; then
    usage
fi

version=$1
staging_dir=$2
out_dir=$3
if [ -z "$version" ] || [ -z "$staging_dir" ] || [ -z "$out_dir" ]; then
    usage
fi
if [ -z "${WIX:-}" ]; then
    echo "error: WIX is not set; it must point to the WiX installation folder" >&2
    exit 1
fi

# Keep Windows-style options (/nologo, -sice:...) and paths intact.
export MSYS2_ARG_CONV_EXCL="*"

numeric_version=${version%%-*}

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
wix_dir=$(cygpath -u "$WIX")
wix_dir="${wix_dir%/}"
if [ ! -d "$staging_dir" ]; then
    echo "error: staging directory not found: $staging_dir" >&2
    exit 1
fi
staging_dir=$(CDPATH= cd -- "$staging_dir" && pwd)
mkdir -p "$out_dir"
out_dir=$(CDPATH= cd -- "$out_dir" && pwd)

icon_file="$script_dir/jones3d-ex.ico"
if [ ! -f "$icon_file" ]; then
    echo "error: icon not found: $icon_file" >&2
    exit 1
fi
dialog_bmp="$script_dir/installer-dialog.bmp"
if [ ! -f "$dialog_bmp" ]; then
    echo "error: installer dialog bitmap not found: $dialog_bmp" >&2
    exit 1
fi
banner_bmp="$script_dir/installer-banner.bmp"
if [ ! -f "$banner_bmp" ]; then
    echo "error: installer banner bitmap not found: $banner_bmp" >&2
    exit 1
fi

work=$(mktemp -d "${TMPDIR:-/tmp}/jones3d-ex-msi.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM

# Make the RichEdit license page text from the plain LICENSE file. Escape
# backslash and braces, end each line with \par, turn the UTF-8 copyright sign
# into \'a9 and drop any other non-ASCII byte.
license_rtf="$work/license.rtf"
LC_ALL=C awk '
BEGIN {
    printf "%s", "{\\rtf1\\ansi\\ansicpg1252\\deff0{\\fonttbl{\\f0 Consolas;}}\\fs16 "
}
{
    sub(/\r$/, "")
    line = $0
    out = ""
    n = length(line)
    for (i = 1; i <= n; i++) {
        c = substr(line, i, 1)
        if (c == "\\") {
            out = out "\\\\"
        } else if (c == "{") {
            out = out "\\{"
        } else if (c == "}") {
            out = out "\\}"
        } else if (c == "\302") {
            if (i < n && substr(line, i + 1, 1) == "\251") {
                out = out "\\'\''a9"
                i++
            }
        } else if (c >= " " && c <= "~") {
            out = out c
        }
    }
    printf "%s\\par\n", out
}
END {
    printf "}\n"
}
' "$staging_dir/licenses/LICENSE" > "$license_rtf"

if [ ! -s "$license_rtf" ]; then
    echo "error: failed to build $license_rtf from $staging_dir/licenses/LICENSE" >&2
    exit 1
fi

staging_win=$(cygpath -w "$staging_dir")
icon_win=$(cygpath -w "$icon_file")
license_win=$(cygpath -w "$license_rtf")
dialog_bmp_win=$(cygpath -w "$dialog_bmp")
banner_bmp_win=$(cygpath -w "$banner_bmp")
files_wxs="$work/files.wxs"
files_wxs_win=$(cygpath -w "$files_wxs")
work_win=$(cygpath -w "$work")

"$wix_dir/bin/heat.exe" dir "$staging_win" \
    -nologo \
    -cg GameFiles \
    -ag \
    -srd \
    -sreg \
    -scom \
    -sfrag \
    -dr INSTALLDIR \
    -var var.SourceDir \
    -out "$files_wxs_win"

# Trailing backslash makes candle treat -out as an output directory for both
# source files.
wixobj_dir="${work_win}\\"
"$wix_dir/bin/candle.exe" \
    -nologo \
    -arch x64 \
    -ext WixUIExtension \
    -dAppVersion="$version" \
    -dNumericVersion="$numeric_version" \
    -dSourceDir="$staging_win" \
    -dIconFile="$icon_win" \
    -dLicenseRtf="$license_win" \
    -dDialogBmp="$dialog_bmp_win" \
    -dBannerBmp="$banner_bmp_win" \
    -out "$wixobj_dir" \
    "$(cygpath -w "$script_dir/jones3d-ex.wxs")" \
    "$files_wxs_win"

# ICE38/ICE64/ICE91: per-user install into the profile, where the shortcut
# component is keyed by HKCU and the install directory lives under LocalAppData.
# ICE61: same-version upgrades are allowed (AllowSameVersionUpgrades).
msi_file="$out_dir/Jones3D_EX-$version-windows-x64.msi"
"$wix_dir/bin/light.exe" \
    -nologo \
    -ext WixUIExtension \
    -cultures:en-us \
    -sice:ICE38 \
    -sice:ICE64 \
    -sice:ICE91 \
    -sice:ICE61 \
    -spdb \
    -out "$(cygpath -w "$msi_file")" \
    "$(cygpath -w "$work/jones3d-ex.wixobj")" \
    "$(cygpath -w "$work/files.wixobj")"

printf '%s\n' "$msi_file"
