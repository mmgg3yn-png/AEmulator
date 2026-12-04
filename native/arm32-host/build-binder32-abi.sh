#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
NDK="${NDK:-${ANDROID_NDK_HOME:-}}"
[ -n "$NDK" ] || { echo "ERROR: set NDK or ANDROID_NDK_HOME" >&2; exit 2; }
case "$(uname -s)" in Linux*) HOST_TAG=linux-x86_64 ;; Darwin*) HOST_TAG=darwin-x86_64 ;; *) echo "Unsupported host" >&2; exit 2 ;; esac
BIN="$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin"
OUT="${1:-$ROOT/build/arm32-host}"
mkdir -p "$OUT"
HOST_TEST="$OUT/binder32-abi-test-host"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$ROOT/native/arm32-host/binder64" -o "$HOST_TEST" "$ROOT/native/arm32-host/binder64/binder32_abi_test.c"
"$HOST_TEST"
"$BIN/clang" --target=armv7a-linux-androideabi26 -march=armv7-a -std=c11 -Wall -Wextra -Werror -fPIE -pie -I"$ROOT/native/arm32-host/binder64" -o "$OUT/binder32-abi-test" "$ROOT/native/arm32-host/binder64/binder32_abi_test.c"
"$BIN/llvm-readelf" -h "$OUT/binder32-abi-test" | grep -q 'ELF32'
"$BIN/llvm-readelf" -h "$OUT/binder32-abi-test" | grep -q 'Machine:.*ARM'
"$BIN/clang" --target=armv7a-linux-androideabi26 -march=armv7-a -std=c11 -Wall -Wextra -Werror -fPIE -pie -I"$ROOT/native/arm32-host/binder64" -o "$OUT/binder-uapi-matrix-test" "$ROOT/native/arm32-host/binder64/binder_uapi_matrix_test.c"\n"$BIN/llvm-readelf" -h "$OUT/binder-uapi-matrix-test" | grep -q "ELF32"\n"$BIN/llvm-readelf" -h "$OUT/binder-uapi-matrix-test" | grep -q "Machine:.*ARM"\necho "Binder32 UAPI layout and Binder32/Binder64 command compatibility matrix passed; ARM32 test ELFs verified."
