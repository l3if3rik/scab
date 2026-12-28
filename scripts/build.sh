#!/bin/sh
set -eu
SCAB_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
. "$SCAB_ROOT/scripts/common.sh"
scab_backend "${1-}"
SCAB_VERIFY=false
if [ "$#" -eq 2 ] && [ "$2" = --verify ]; then SCAB_VERIFY=true
elif [ "$#" -ne 1 ]; then printf '%s\n' 'Usage: sh scripts/build.sh fltk|blood-ui|all [--verify]' >&2; exit 1
fi
scab_platform
scab_environment
for scab_item in $SCAB_BACKENDS; do
    scab_system_dependencies "$scab_item"
    scab_prepare "$scab_item"
    scab_output="$SCAB_ROOT/dist/$SCAB_PLATFORM/$scab_item"
    mkdir -p "$scab_output"
    BLOOD_CC=$SCAB_CLANG; export BLOOD_CC
    if [ "$scab_item" = fltk ]; then
        case "$SCAB_CLANG" in *clang-*) scab_cxx="${SCAB_CLANG%clang-*}clang++-${SCAB_CLANG##*clang-}" ;; *clang) scab_cxx="${SCAB_CLANG%clang}clang++" ;; *) scab_cxx=${CXX:-clang++} ;; esac
        scab_native="$SCAB_ROOT/build/$SCAB_PLATFORM/fltk/native"
        scab_native_tests=OFF
        if "$SCAB_VERIFY"; then scab_native_tests=ON; fi
        cmake -S "$SCAB_STAGE/apps/fltk/native" -B "$scab_native" -G Ninja -DCMAKE_BUILD_TYPE=Release \
            "-DSCAB_FLTK_SOURCE=$SCAB_ROOT/.tools/fltk-1.4.5" "-DCMAKE_C_COMPILER=$SCAB_CLANG" "-DCMAKE_CXX_COMPILER=$scab_cxx" \
            "-DSCAB_BUILD_TESTS=$scab_native_tests"
        cmake --build "$scab_native" --target scab_fltk --parallel
        if "$SCAB_VERIFY"; then
            cmake --build "$scab_native" --target scab_fltk_tests --parallel
            ctest --test-dir "$scab_native" --output-on-failure
        fi
        scab_entry=scab.fltk.main
    else
        scab_entry=scab.blood_ui.main
        if [ "$(uname -s)" = Linux ]; then
            # Keep Blood's native link probe on this wrapper, including -L/rpath.
            scab_wrapper="$SCAB_ROOT/build/$SCAB_PLATFORM/blood-ui/blood-ui-cc"
            printf '#!/bin/sh\nexec "%s" -DUI_LINUX_HAS_WGPU=1 -I/usr/local/include -L/usr/local/lib -Wl,-rpath,/usr/local/lib "$@"\n' "$SCAB_CLANG" > "$scab_wrapper"
            chmod +x "$scab_wrapper"
            BLOOD_CC=$scab_wrapper; export BLOOD_CC
        fi
    fi
    (
        cd "$SCAB_STAGE"
        if "$SCAB_VERIFY"; then
            "$SCAB_BLOOD" --frozen test packages/editor-core
            "$SCAB_BLOOD" --frozen test "apps/$scab_item"
            "$SCAB_BLOOD" --frozen check
            "$SCAB_BLOOD" --frozen lint
        fi
        "$SCAB_BLOOD" --frozen build "$scab_entry" -o "$scab_output/scab-$scab_item"
    )
    mkdir -p "$scab_output/licenses"
    cp "$SCAB_ROOT/THIRD_PARTY.md" "$scab_output/"
    cp "$SCAB_ROOT"/docs/licenses/* "$scab_output/licenses/"
    printf 'Done: %s/scab-%s\n' "$scab_output" "$scab_item"
done
