#!/bin/sh
# Bootstrap only the architecture-neutral host helpers that have source in this repository.
# This deliberately does NOT package or enable an ARM32 APK: QEMU, binder and GL host daemons
# still need their own ARMv7 source/build validation before the runtime can be enabled.
set -eu

NDK="${NDK:-${ANDROID_NDK_HOME:-}}"
[ -n "$NDK" ] || { echo "ERROR: set NDK or ANDROID_NDK_HOME" >&2; exit 2; }

HOST_TAG=""
case "$(uname -s)" in
  Linux*) HOST_TAG=linux-x86_64 ;;
  MINGW*|MSYS*|CYGWIN*) HOST_TAG=windows-x86_64 ;;
  Darwin*) HOST_TAG=darwin-x86_64 ;;
  *) echo "Unsupported build host: $(uname -s)" >&2; exit 2 ;;
esac

BIN="$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin"
CLANG="$BIN/clang"
STRIP="$BIN/llvm-strip"
[ -x "$CLANG" ] || { echo "NDK clang not found: $CLANG" >&2; exit 2; }

ROOT="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/build/arm32-host}"
mkdir -p "$OUT"

COMMON="--target=armv7a-linux-androideabi26 -march=armv7-a -mthumb -Os"

# JNI helper: source is portable; compile as a 32-bit Android shared library.
"$CLANG" $COMMON -fPIC -shared -Wl,--no-undefined -Wl,-soname,libaemuhost.so \
  -o "$OUT/libaemuhost.so" "$ROOT/native/hostjni/hostjni.c" -ldl
"$STRIP" "$OUT/libaemuhost.so"

# dhdrun is a normal 32-bit Android executable, not a JNI library.
"$CLANG" $COMMON -fPIE -pie -Wl,--no-undefined \
  -o "$OUT/libdhdrun_kk.so" "$ROOT/native/hostjni/dhdrun.c"
"$STRIP" "$OUT/libdhdrun_kk.so"

# Machine-readable output for CI and the next porting stage.
"$BIN/llvm-readelf" -h "$OUT/libaemuhost.so" > "$OUT/libaemuhost.elf.txt"
"$BIN/llvm-readelf" -h "$OUT/libdhdrun_kk.so" > "$OUT/libdhdrun_kk.elf.txt"
grep -q 'ELF32' "$OUT/libaemuhost.elf.txt"
grep -q 'Machine:.*ARM' "$OUT/libaemuhost.elf.txt"
grep -q 'ELF32' "$OUT/libdhdrun_kk.elf.txt"
grep -q 'Machine:.*ARM' "$OUT/libdhdrun_kk.elf.txt"

echo "ARM32 bootstrap helpers built and ELF-verified in: $OUT"
echo "NOT YET A COMPLETE RUNTIME: qemu/binder/GL host binaries remain unported."
