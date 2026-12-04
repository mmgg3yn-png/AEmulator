#!/bin/sh
# Build the API-37 Binder64 userspace daemon for a 32-bit Android host.
# This is a daemon-only compatibility prototype; the matching ARM32 guest shim is still required.
set -eu
NDK="${NDK:-${ANDROID_NDK_HOME:-}}"
[ -n "$NDK" ] || { echo "ERROR: set NDK or ANDROID_NDK_HOME" >&2; exit 2; }
case "$(uname -s)" in
 Linux*) HOST_TAG=linux-x86_64 ;;
 MINGW*|MSYS*|CYGWIN*) HOST_TAG=windows-x86_64 ;;
 Darwin*) HOST_TAG=darwin-x86_64 ;;
 *) echo "Unsupported build host: $(uname -s)" >&2; exit 2 ;;
esac
BIN="$NDK/toolchains/llvm/prebuilt/$HOST_TAG/bin"
CLANG="$BIN/clang"
READELF="$BIN/llvm-readelf"
ROOT="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/build/arm32-host}"
mkdir -p "$OUT"
"$CLANG" --target=armv7a-linux-androideabi26 -march=armv7-a -mthumb -O2 -Wall -Wextra \
  -Wno-unused-parameter -fPIE -pie -Wl,--no-undefined \
  -o "$OUT/libbinderd64_37.so" "$ROOT/native/arm32-host/binder64/binderd.c"
"$BIN/llvm-strip" "$OUT/libbinderd64_37.so"
"$READELF" -h "$OUT/libbinderd64_37.so" > "$OUT/libbinderd64_37.elf.txt"
grep -q 'ELF32' "$OUT/libbinderd64_37.elf.txt"
grep -q 'Machine:.*ARM' "$OUT/libbinderd64_37.elf.txt"
echo "Built ARM32-host Binder64 daemon prototype: $OUT/libbinderd64_37.so"
echo "The ARM32 guest-side Binder shim and end-to-end protocol tests are not included yet."
