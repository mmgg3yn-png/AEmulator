# ARM32 Host Port — Phases 1–3 Status

Branch: `arm32-engine-port`

## Phase 1 — Repository and host-binary audit
Completed. The existing engine host binaries are packaged under `arm64-v8a`. The ARMv7 files produced by the original guest shim build are guest-side components, not a complete ARM32 Android host runtime.

## Phase 2 — ARM32 toolchain bootstrap
Implemented and CI-verified. The workflow now locates the preinstalled Android NDK on GitHub Actions instead of invoking the deprecated SDK `tools` package.

## Phase 3 — Source-backed host port
The following components were compiled for `armv7a-linux-androideabi26`:
- `libaemuhost.so` — JNI helper
- `libdhdrun_kk.so` — launcher helper
- `libdhdslot.so` — slot process launcher
- `libaemugl.so` — host GLES renderer

CI run [47418916873](https://github.com/mmgg3yn-png/AEmulator/actions/runs/47418916873) completed successfully. Its ELF verification reported `ELF32` and `Machine: ARM` for all four outputs; artifact `arm32-host-bootstrap` was uploaded.

The host ABI gate was updated so direct native ARM32 execution does not incorrectly require the QEMU translator when the user's native32 setting and AArch32 capability are both present.

## What is still missing
Phases 1–3 are **not complete as a bootable engine port**:
- This checkout contains no source/build recipe for the legacy `libbinderd_kk.so`.
- This checkout contains no source/build recipe for the standalone `libglserverd_kk.so`. The compiled `libaemugl.so` is a host renderer and is not a drop-in replacement for the standalone server protocol.
- `libqemu_kk.so` is prebuilt-only in this checkout. Direct ARM32 execution can bypass it only when that path is genuinely usable; the fallback translator is not ported.
- `app/build.gradle.kts` still filters to `arm64-v8a`; packaging changes are deferred until the required runtime components exist.
- No 32-bit device boot test has been performed.

No APK was built. The four verified helper libraries must not be represented as a complete emulator engine.
