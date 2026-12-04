#!/bin/sh
set -eu
NDK="${NDK:-${ANDROID_NDK_HOME:-}}"
[ -n "$NDK" ] || { echo "ERROR: set NDK or ANDROID_NDK_HOME" >&2; exit 2; }
HOST_TAG=linux-x86_64
BIN="$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin"
CLANG="$BIN/clang"
STRIP="$BIN/llvm-strip"
[ -x "$CLANG" ] || { echo "NDK clang missing: $CLANG" >&2; exit 2; }
ROOT="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/build/arm32-host}"
mkdir -p "$OUT"
COMMON="--target=armv7a-linux-androideabi26 -march=armv7-a -mthumb -O2 -fno-omit-frame-pointer"
"$CLANG" $COMMON -fPIC -shared -Wl,--no-undefined -Wl,-soname,libaemu32trap.so \
  -I"$ROOT/native/arm32-host/syscall-trap" \
  -o "$OUT/libaemu32trap.so" \
  "$ROOT/native/arm32-host/syscall-trap/arm32_syscall_trap.c" \
  "$ROOT/native/arm32-host/syscall-trap/arm32_raw_syscall.S"
"$CLANG" $COMMON -I"$ROOT/native/arm32-host/syscall-trap" \
  -o "$OUT/arm32-syscall-trap-test" \
  "$ROOT/native/arm32-host/syscall-trap/arm32_syscall_trap.c" \
  "$ROOT/native/arm32-host/syscall-trap/arm32_raw_syscall.S" \
  "$ROOT/native/arm32-host/syscall-trap/arm32_syscall_test.c"
"$STRIP" "$OUT/libaemu32trap.so"
"$BIN/llvm-readelf" -h "$OUT/libaemu32trap.so" | grep -q 'ELF32'
"$BIN/llvm-readelf" -h "$OUT/libaemu32trap.so" | grep -q 'Machine:.*ARM'
"$BIN/llvm-readelf" -h "$OUT/arm32-syscall-trap-test" | grep -q 'ELF32'
"$BIN/llvm-readelf" -h "$OUT/arm32-syscall-trap-test" | grep -q 'Machine:.*ARM'
echo "Built ARM32 openat/ioctl SIGSYS dispatcher and its on-device test."
