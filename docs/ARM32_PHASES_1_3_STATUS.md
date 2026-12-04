# ARM32 Host Port — Phases 1–3 Status

Branch: `arm32-engine-port`

## Phase 1 — Repository and host-binary audit

Completed as an audit, not as an implementation. The repository currently packages its engine host executables under `arm64-v8a`. The Android 5+ / GSI runtime is AArch64-native. ARMv7 guest HAL/shim outputs in `native/build_all.py` are guest-side artifacts and cannot be reused as ARM32 host executables.

## Phase 2 — ARM32 toolchain bootstrap

Bootstrap files added:
- `native/arm32-host/build.sh`: compiles the existing host JNI helper and `dhdrun` source for `armv7a-linux-androideabi26`, then checks ELF32/ARM headers.
- `.github/workflows/arm32-host-bootstrap.yml`: builds the two bootstrap outputs on GitHub Actions and uploads them as an artifact.

This is deliberately a bootstrap, not a complete host toolchain port. The repository does not yet provide a proven ARMv7 build path for the QEMU user emulator, legacy binder daemon, or GL server/bridge host processes. Those are still required before the legacy runtime can boot.

## Phase 3 — Host ABI selection and safe startup gate

Added `HostAbi.kt` and wired it into normal boot and recovery startup in `GuestVm.kt`.

Behavior:
- A 32-bit app process rejects an ARM64 guest/runtime instead of trying to execute AArch64 binaries.
- A 32-bit app process checks for the required legacy QEMU, binder, GL server and runner executables before boot.
- Missing host artifacts produce a clear error instead of a misleading boot attempt.
- 64-bit host behavior remains unchanged.

## Verification status

- Source edits committed to this branch.
- ARM32 bootstrap CI has been added; its result must be checked before calling the bootstrap binaries verified.
- No APK build was started.
- No guest boot test was claimed.
- Phases 1–3 are **not fully complete yet**: Phase 2/3 scaffolding is in place, but the missing ARMv7 QEMU/binder/GL host runtime prevents a working ARM32 legacy engine. The Android 10+ GSI architecture remains a separate later phase.
