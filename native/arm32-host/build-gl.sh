#!/bin/sh
# Build source-backed ARM32 host components only. Does not fabricate QEMU or Binder daemons.
set -eu
NDK="${NDK:-${ANDROID_NDK_HOME:-}}"
[ -n "$NDK" ] || { echo "ERROR: set NDK or ANDROID_NDK_HOME" >&2; exit 2; }
BIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
[ -x "$BIN/clang" ] || BIN="$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin"
[ -x "$BIN/clang" ] || BIN="$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin"
[ -x "$BIN/clang" ] || { echo "NDK clang not found" >&2; exit 2; }
ROOT="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/build/arm32-host}"
mkdir -p "$OUT"
COMMON="--target=armv7a-linux-androideabi26 -march=armv7-a -mthumb -Os -fPIC -shared -Wl,--no-undefined"

# Native slot launcher used by the binder/GL service processes.
"$BIN/clang" $COMMON -Wl,-soname,libdhdslot.so -o "$OUT/libdhdslot.so" \
  "$ROOT/native/hostjni/slot.c" -llog
"$BIN/llvm-strip" "$OUT/libdhdslot.so"

# Host-side GLES renderer; guest-side ARMv7 bridge is already built separately by build32.sh.
"$BIN/clang" --target=armv7a-linux-androideabi26 -march=armv7-a -mthumb -O2 -fPIC -shared \
  -Wall -Wno-unused-function -Wl,--no-undefined -Wl,-soname,libaemugl.so \
  -o "$OUT/libaemugl.so" "$ROOT/native/glbridge/host.c" \
  -lEGL -lGLESv3 -llog -lnativewindow -landroid -pthread
"$BIN/llvm-strip" "$OUT/libaemugl.so"

"$BIN/llvm-readelf" -h "$OUT/libdhdslot.so" > "$OUT/libdhdslot.elf.txt"
"$BIN/llvm-readelf" -h "$OUT/libaemugl.so" > "$OUT/libaemugl.elf.txt"
for f in "$OUT/libdhdslot.elf.txt" "$OUT/libaemugl.elf.txt"; do
  grep -q 'ELF32' "$f"
  grep -q 'Machine:.*ARM' "$f"
done
echo "ARM32 slot and GLES host helpers built and ELF-verified: $OUT"
