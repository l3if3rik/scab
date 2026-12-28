#!/bin/sh
set -eu
SCAB_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
. "$SCAB_ROOT/scripts/common.sh"
scab_backend "${1-}"
[ "$#" -eq 1 ] || { printf '%s\n' 'Usage: sh scripts/setup.sh fltk|blood-ui|all' >&2; exit 1; }
scab_platform
scab_installed=$(command -v blood || true)
if [ -x "$SCAB_ROOT/.tools/blood/blood" ]; then scab_installed="$SCAB_ROOT/.tools/blood/blood"
elif [ -x "$SCAB_ROOT/.tools/blood/bin/blood" ]; then scab_installed="$SCAB_ROOT/.tools/blood/bin/blood"; fi
scab_blood_ready=false
if [ -n "$scab_installed" ]; then
    case "$("$scab_installed" --version 2>/dev/null || true)" in 'blood 0.0.25 '*) scab_blood_ready=true ;; esac
fi
if ! "$scab_blood_ready"; then
    case "$SCAB_PLATFORM" in
        linux-x86_64) scab_sha=0c5e90877eda2a174500dbe02f37b35b0c5e771a7e60919b3eb42cb517fd7e84 ;;
        linux-arm64) scab_sha=68a0dd09f4386ee8a39c4120857e015fc94afa1830ca98341bb7a0fb294b2249 ;;
        macos-arm64) scab_sha=d480f13c805a11a829297fd5dcc9cb0cef71fbcbbacae87725dd3edaabdbe566 ;;
    esac
    scab_archive="blood-0.0.25-$SCAB_PLATFORM.tar.gz"
    scab_download "https://github.com/anomalyco/blood/releases/download/v0.0.25/$scab_archive" "$SCAB_ROOT/.tools/downloads/$scab_archive" "$scab_sha"
    mkdir -p "$SCAB_ROOT/.tools/blood"
    tar -xzf "$SCAB_ROOT/.tools/downloads/$scab_archive" -C "$SCAB_ROOT/.tools/blood"
fi
scab_environment
for scab_item in $SCAB_BACKENDS; do
    scab_system_dependencies "$scab_item"
    if [ "$scab_item" = fltk ]; then
        for scab_command in cmake ninja; do command -v "$scab_command" >/dev/null 2>&1 || { printf '%s\n' "Missing: $scab_command. Debian/Ubuntu: sudo apt-get install cmake ninja-build" >&2; exit 1; }; done
        if [ ! -f "$SCAB_ROOT/.tools/fltk-1.4.5/CMakeLists.txt" ]; then
            scab_archive=fltk-1.4.5-source.tar.gz
            scab_download "https://github.com/fltk/fltk/releases/download/release-1.4.5/$scab_archive" "$SCAB_ROOT/.tools/downloads/$scab_archive" eede1fb2b8e9c2e581e77082e15252145855c79aad30070ee3b24aabe2f926f1
            tar -xzf "$SCAB_ROOT/.tools/downloads/$scab_archive" -C "$SCAB_ROOT/.tools"
        fi
    fi
    scab_prepare "$scab_item"
    (cd "$SCAB_STAGE" && "$SCAB_BLOOD" pkg fetch)
    printf 'Ready: %s\n' "$scab_item"
done
