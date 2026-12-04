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

# Exercise the real daemon on the runner before cross-compiling it. This covers a
# context-manager registration and a complete synchronous transaction/reply pair.
HOST_CC="${CC:-cc}"
HOST_TMP="$(mktemp -d)"
HOST_DAEMON="$HOST_TMP/binderd64-host"
HOST_TEST="$HOST_TMP/binder64-transaction-test"
HOST_SOCKET="$HOST_TMP/binder.sock"
cleanup() {
  if [ -n "${HOST_PID:-}" ]; then kill "$HOST_PID" 2>/dev/null || true; wait "$HOST_PID" 2>/dev/null || true; fi
  rm -rf "$HOST_TMP"
}
trap cleanup EXIT INT TERM
"$HOST_CC" -O2 -Wall -Wextra -Wno-unused-parameter -o "$HOST_DAEMON" \
  "$ROOT/native/arm32-host/binder64/binderd.c"
"$HOST_CC" -O2 -Wall -Wextra -o "$HOST_TEST" \
  "$ROOT/native/arm32-host/binder64/binder64_transaction_test.c"
"$HOST_DAEMON" "$HOST_SOCKET" >"$HOST_TMP/daemon.log" 2>&1 &
HOST_PID=$!
i=0
while [ ! -S "$HOST_SOCKET" ]; do
  i=$((i + 1)); [ "$i" -lt 100 ] || { cat "$HOST_TMP/daemon.log"; echo "daemon socket did not appear" >&2; exit 1; }
  sleep 0.05
done
"$HOST_TEST" "$HOST_SOCKET"
kill "$HOST_PID"
wait "$HOST_PID" || true
HOST_PID=""
"$CLANG" --target=armv7a-linux-androideabi26 -march=armv7-a -mthumb -O2 -Wall -Wextra \
  -Wno-unused-parameter -fPIE -pie -Wl,--no-undefined \
  -o "$OUT/libbinderd64_37.so" "$ROOT/native/arm32-host/binder64/binderd.c"
"$BIN/llvm-strip" "$OUT/libbinderd64_37.so"
"$READELF" -h "$OUT/libbinderd64_37.so" > "$OUT/libbinderd64_37.elf.txt"
grep -q 'ELF32' "$OUT/libbinderd64_37.elf.txt"
grep -q 'Machine:.*ARM' "$OUT/libbinderd64_37.elf.txt"
echo "Built ARM32-host Binder64 daemon prototype: $OUT/libbinderd64_37.so"
echo "Daemon transaction round-trip passed on runner; guest-side ARM32 syscall interception is still a separate required component."
