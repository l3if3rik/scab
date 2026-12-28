# Shared POSIX helpers; callers set SCAB_ROOT before sourcing this file.
set -eu

scab_platform() {
    case "$(uname -s):$(uname -m)" in
        Linux:x86_64) SCAB_PLATFORM=linux-x86_64 ;;
        Linux:aarch64|Linux:arm64) SCAB_PLATFORM=linux-arm64 ;;
        Darwin:arm64) SCAB_PLATFORM=macos-arm64 ;;
        *) printf '%s\n' 'Supported: Linux x64/ARM64, macOS 15+ ARM64. Use the .ps1 scripts on Windows.' >&2; exit 1 ;;
    esac
    if [ "$(uname -s)" = Darwin ] && [ "$(sw_vers -productVersion | cut -d. -f1)" -lt 15 ]; then
        printf '%s\n' 'Blood requires macOS 15 or newer.' >&2; exit 1
    fi
}

scab_backend() {
    case "${1-}" in
        fltk|blood-ui) SCAB_BACKENDS=$1 ;;
        all) SCAB_BACKENDS='fltk blood-ui' ;;
        *) printf '%s\n' "Usage: $0 fltk|blood-ui|all [--verify]" >&2; exit 1 ;;
    esac
}

scab_environment() {
    # Keep Blood caches outside the Git checkout, as required by the compiler.
    BLOOD_PKG_CACHE=${BLOOD_PKG_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/blood/v1/pkgs}
    export BLOOD_PKG_CACHE
    if [ -x "$SCAB_ROOT/.tools/blood/bin/blood" ]; then
        SCAB_BLOOD="$SCAB_ROOT/.tools/blood/bin/blood"
    elif [ -x "$SCAB_ROOT/.tools/blood/blood" ]; then
        SCAB_BLOOD="$SCAB_ROOT/.tools/blood/blood"
    else SCAB_BLOOD=$(command -v blood || true)
    fi
    if [ -z "$SCAB_BLOOD" ]; then printf '%s\n' 'Blood is missing. Run scripts/setup.sh first.' >&2; exit 1; fi
    case "$("$SCAB_BLOOD" --version)" in
        'blood 0.0.25 '*) ;;
        *) printf '%s\n' 'Blood 0.0.25 is required.' >&2; exit 1 ;;
    esac
    if [ -n "${BLOOD_CC-}" ]; then SCAB_CLANG=$BLOOD_CC
    elif command -v clang-19 >/dev/null 2>&1; then SCAB_CLANG=$(command -v clang-19)
    else SCAB_CLANG=$(command -v clang || true)
    fi
    if [ -z "$SCAB_CLANG" ]; then printf '%s\n' 'Clang is missing: sudo apt-get install clang-19 lld-19 (macOS: xcode-select --install).' >&2; exit 1; fi
    export BLOOD_CC="$SCAB_CLANG"
}

scab_prepare() {
    SCAB_STAGE="$SCAB_ROOT/build/$SCAB_PLATFORM/$1/src"
    mkdir -p "$SCAB_STAGE/packages" "$SCAB_STAGE/apps"
    for scab_relative in packages/editor-core "apps/$1"; do
        if [ -d "$SCAB_STAGE/$scab_relative" ]; then
            find "$SCAB_STAGE/$scab_relative" -type f \( -name '*.blood' -o -name '*.c' -o -name '*.cpp' -o -name '*.h' -o -name CMakeLists.txt \) -print |
            while IFS= read -r scab_staged_file; do
                scab_source_file="$SCAB_ROOT/${scab_staged_file#"$SCAB_STAGE/"}"
                if [ ! -f "$scab_source_file" ]; then rm -f -- "$scab_staged_file"; fi
            done
        fi
    done
    # Only source trees are copied. Build products live beside this workspace.
    cp -R "$SCAB_ROOT/packages/editor-core" "$SCAB_STAGE/packages/"
    cp -R "$SCAB_ROOT/apps/$1" "$SCAB_STAGE/apps/"
    printf 'Workspace { members: ["packages/editor-core", "apps/%s"], toolchain: "0.0.25" }\n' "$1" > "$SCAB_STAGE/workspace.blood"
    cp "$SCAB_ROOT/locks/$1.lock" "$SCAB_STAGE/package.lock"
}

scab_download() {
    scab_url=$1; scab_file=$2; scab_hash=$3
    mkdir -p "$(dirname "$scab_file")"
    if [ -f "$scab_file" ] && scab_checksum "$scab_file" "$scab_hash"; then return; fi
    curl --fail --location --retry 3 "$scab_url" -o "$scab_file.part"
    if ! scab_checksum "$scab_file.part" "$scab_hash"; then printf '%s\n' "Invalid checksum: $scab_file" >&2; exit 1; fi
    mv "$scab_file.part" "$scab_file"
}

scab_checksum() {
    if command -v sha256sum >/dev/null 2>&1; then
        [ "$(sha256sum "$1" | cut -d' ' -f1)" = "$2" ]
    else [ "$(shasum -a 256 "$1" | cut -d' ' -f1)" = "$2" ]
    fi
}

scab_system_dependencies() {
    if [ "$(uname -s)" = Darwin ]; then
        xcrun --find clang >/dev/null 2>&1 || { printf '%s\n' 'Xcode Command Line Tools are missing: xcode-select --install' >&2; exit 1; }
        return
    fi
    if ! command -v pkg-config >/dev/null 2>&1; then printf '%s\n' 'Missing: sudo apt-get install pkg-config' >&2; exit 1; fi
    if [ "$1" = fltk ]; then
        if ! pkg-config --exists x11 xext xft xrender fontconfig; then
            printf '%s\n' 'Missing (Debian/Ubuntu): sudo apt-get install libx11-dev libxext-dev libxft-dev libxrender-dev libfontconfig1-dev' >&2; exit 1
        fi
    else
        if ! pkg-config --exists wayland-client xcb xkbcommon freetype2 harfbuzz fontconfig; then
            printf '%s\n' 'Missing (Debian/Ubuntu): sudo apt-get install libwayland-dev libxcb1-dev libxcb-randr0-dev libxkbcommon-dev libfreetype-dev libharfbuzz-dev libfontconfig1-dev mesa-vulkan-drivers' >&2; exit 1
        fi
        if [ ! -f /usr/local/include/webgpu/webgpu.h ] || [ ! -f /usr/local/include/webgpu/wgpu.h ] || [ ! -f /usr/local/lib/libwgpu_native.so ]; then
            printf '%s\n' 'wgpu-native v29 is missing from /usr/local. See README: Blood-UI on Linux.' >&2; exit 1
        fi
    fi
}
