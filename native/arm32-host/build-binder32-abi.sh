#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
NDK="${NDK:-${ANDROID_NDK_HOME:-}}"
[ -n "$NDK" ] || { echo "ERROR: set NDK or ANDROID_NDK_HOME" >&2; exit 2; }
case "$(uname -s)" in Linux*) HOST_TAG=linux-x86_64 ;; Darwin*) HOST_TAG=darwin-x86_64 ;; *) echo "Unsupported host" >&2; exit 2 ;; esac
BIN="$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin"
OUT="${1:-$ROOT/build/arm32-host}"
mkdir -p "$OUT"

build_test() {
    name="$1"
    source="$2"
    host="$OUT/$name-host"
    arm="$OUT/$name"
    "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$ROOT/native/arm32-host/binder64" -o "$host" "$ROOT/native/arm32-host/binder64/$source"
    "$host"
    "$BIN/clang" --target=armv7a-linux-androideabi26 -march=armv7-a -std=c11 -Wall -Wextra -Werror -fPIE -pie -I"$ROOT/native/arm32-host/binder64" -o "$arm" "$ROOT/native/arm32-host/binder64/$source"
    "$BIN/llvm-readelf" -h "$arm" | grep -q 'ELF32'
    "$BIN/llvm-readelf" -h "$arm" | grep -q 'Machine:.*ARM'
}

build_test binder32-abi-test binder32_abi_test.c
build_test binder-uapi-matrix-test binder_uapi_matrix_test.c
echo "Binder32 UAPI and Binder32/Binder64 command compatibility tests passed; ARM32 test ELFs verified."
