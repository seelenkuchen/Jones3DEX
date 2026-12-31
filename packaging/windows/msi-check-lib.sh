# Shared helpers for the MSI check scripts.
#
# Sourced after MSYS2_ARG_CONV_EXCL="*" is exported; callers set $work and
# pass the msiexec log path to the functions that need it.

# Windows Installer registers the per-user product under
# HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\{ProductCode} on
# the runner, not HKCU, so count both hives (64-bit view).
count_uninstall_entries()
{
    hkcu=$(reg query "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /v DisplayName 2>/dev/null | tr -d '\r' | grep -cE '^[[:space:]]*DisplayName[[:space:]]+REG_SZ[[:space:]]+Jones3D EX[[:space:]]*$' || true)
    hklm=$(reg query "HKLM\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /v DisplayName 2>/dev/null | tr -d '\r' | grep -cE '^[[:space:]]*DisplayName[[:space:]]+REG_SZ[[:space:]]+Jones3D EX[[:space:]]*$' || true)
    echo $((hkcu + hklm))
}

print_msi_log()
{
    log=$1
    if [ -f "$log" ]; then
        iconv -f UTF-16LE -t UTF-8 "$log" >&2 || cat "$log" >&2 || true
    else
        echo "(no msiexec log at $log)" >&2
    fi
}

dump_uninstall_diagnostics()
{
    log=$1
    echo "--- reg query HKCU Uninstall ---" >&2
    reg query "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /f "Jones3D EX" /d >&2 2>&1 || true
    echo "--- reg query HKLM Uninstall ---" >&2
    reg query "HKLM\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /f "Jones3D EX" /d >&2 2>&1 || true
    echo "--- reg query HKLM WOW6432Node Uninstall ---" >&2
    reg query "HKLM\\Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall" /s /f "Jones3D EX" /d >&2 2>&1 || true
    echo "--- install log lines ---" >&2
    if [ -f "$log" ]; then
        iconv -f UTF-16LE -t UTF-8 "$log" 2>&1 | grep -E 'ALLUSERS|MSIINSTALLPERUSER|ProductCode|RegisterProduct|Uninstall' | head -n 60 >&2 || true
    fi
}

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

check_uninstall_entries()
{
    expected=$1
    log=$2
    found=$(count_uninstall_entries)
    if [ "$found" -ne "$expected" ]; then
        echo "error: expected $expected Jones3D EX uninstall entries, found $found" >&2
        dump_uninstall_diagnostics "$log"
        exit 1
    fi
}

# run_msiexec <log> <ok|fail> <msiexec args...>
# Runs msiexec with /l*v <log>. On an unexpected result, prints the log
# converted from UTF-16LE to UTF-8 and fails.
run_msiexec()
{
    log=$1
    expect=$2
    shift 2
    log_win=$(cygpath -w "$log")
    status=0
    msiexec "$@" /l*v "$log_win" || status=$?
    if [ "$expect" = ok ] && [ "$status" -ne 0 ]; then
        echo "error: msiexec $* failed (status $status), log:" >&2
        print_msi_log "$log"
        return "$status"
    fi
    if [ "$expect" = fail ] && [ "$status" -eq 0 ]; then
        echo "error: msiexec $* unexpectedly succeeded, log:" >&2
        print_msi_log "$log"
        return 1
    fi
    return 0
}
