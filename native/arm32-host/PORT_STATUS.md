# ARM32 Host Engine Port — Current Status

## Phase 1: audit
Completed. The original packaged engine binaries are under `arm64-v8a`. Guest-side ARMv7 shims are not host binaries.

## Phase 2: toolchain/bootstrap
Implemented. The CI uses the Android NDK already installed on the GitHub runner, avoiding the obsolete SDK `tools` package that broke the first workflow attempts.

## Phase 3: source-backed host port
The following source-backed components now build for `armv7a-linux-androideabi26`:
- `libaemuhost.so` — JNI helper
- `libdhdrun_kk.so` — property/socket launcher (ELF executable with .so suffix retained for existing runtime path)
- `libdhdslot.so` — slot process launcher
- `libaemugl.so` — host GLES renderer

CI run 47418678991 completed successfully. Its verification reported ELF32 / Machine ARM for all four outputs, and uploaded artifact `arm32-host-bootstrap`.

The runtime ABI gate was corrected so a direct native ARM32 guest path does not incorrectly require QEMU when `native32` is enabled and AArch32 execution is available.

## Remaining hard blockers before phases 1–3 can be called complete
- No source/build recipe for the legacy `libbinderd_kk.so` is present in this checkout.
- No source/build recipe for `libglserverd_kk.so` is present in this checkout. The available `native/glbridge/host.c` builds `libaemugl.so`, but it is not a drop-in replacement for the standalone glserverd protocol/process.
- `libqemu_kk.so` is also prebuilt-only here. It can be bypassed only for a confirmed native ARM32 guest path; fallback translation still needs a compatible build.
- The Android app's ABI filter is still ARM64-only. Packaging/variant changes are intentionally deferred until the host runtime is complete.
- No device-side ARM32 boot test has been performed.

## Scope / safety
Do not package these four helpers as a working emulator yet. They are verified ARM32 components, not a complete bootable engine. No APK build was run.
