# ARM32 Host Engine Port Audit

Status: investigation branch; no APK build is authorized until an ARM32 host engine is implemented and validated.

## Target

The target is an Android application process running as `armeabi-v7a` on a 32-bit Android userspace. This is distinct from:
- a 64-bit device running a 32-bit guest app;
- a 32-bit Android guest running on an ARM64 host; and
- a 64-bit ARM guest running on a 32-bit host.

The last combination cannot run natively. It requires full CPU emulation and is not solved by changing Gradle ABI filters.

## Findings in this repository

1. `app/build.gradle.kts` filters the APK to `arm64-v8a` only.
2. All host JNI executables are currently stored in `app/src/main/jniLibs/arm64-v8a/`, including:
   - `libaemuhost.so`
   - `libaemu64_<api>.so`
   - `libbinderd64_<api>.so`
   - `libqemu_arm.so`, `libqemu_kk.so`, `libqemu_gb.so`
   - the GL bridge and legacy runner processes.
3. `native/guest64/build.sh` explicitly targets `aarch64-linux-android26` for the API-specific runner and binder daemon. Its optional gralloc builds include both AArch64 and ARMv7, but those ARMv7 gralloc files are guest-side libraries, not an ARM32 host runtime.
4. `native/build_all.py` builds ARMv7 guest shims/HAL libraries (for example `libaemushim.so`, audio, camera, lights and sensors). It does not build the app's host JNI engine.
5. `Engine.KK` is documented as a legacy 32-bit guest engine for Android 2.3–7.x. Its current QEMU/runner/binder/GL host executables are still packaged only in the ARM64 JNI directory. The native-32 guest fast path does not create a complete ARM32 host port.
6. The Android 5–17 GSI path selects `Engine.N64` and uses the API-specific AArch64 runner and binder daemon. That path cannot execute on a 32-bit Android userspace without a separate full AArch64 CPU-emulation architecture.

## Candidate projects assessed

### VineOS

VineOS builds a runtime for `armeabi-v7a`, but it is a container-oriented design rather than a drop-in replacement for this emulator's guest-kernel/binder/graphics engine. Its published ROM table lists Android 7.1.2 as in progress and Android 9/11/12 as planned; it does not provide an arbitrary Android 10 GSI import-and-boot path. Its own no-root research says the required namespace/mount path still needs empirical device validation. Therefore it is not safe to wire into this app as if it already solved the target.

### AEmulator / AEmulator Plus

Their modern Android 5+ / GSI runtime is still documented as requiring an ARM64 host. The presence of 32-bit guest binaries or 32-bit guest-app translation does not imply an ARM32 host build.

## Compatibility gate

| Capability | Current repository state | ARM32-host status |
|---|---|---|
| APK package ABI | arm64-v8a only | Not supported |
| API 21–28 legacy KK guest | ARM64 host helpers only | Not yet supported |
| API 29+ Android 10+ GSI | AArch64 native engine | Not supported |
| ARM32 guest helper libraries | Some are built for ARMv7 | Guest-side only |
| ARM64 guest on ARM32 host | No full CPU emulator path | Not supported |

## Required engineering sequence

1. Inventory every host executable and JNI library loaded by the application, recording ELF class, machine type, dependencies and required Android API.
2. Build and test an ARMv7 host toolchain output for the legacy runner, binder daemon, QEMU components and graphics bridge. Do not reuse guest-side ARMv7 assets as host binaries.
3. Add a separate ARM32 legacy runtime selection path, with explicit guest ABI checks and a hard rejection of unsupported 64-bit guests.
4. Establish an actual Android 10 ARM32/binder64 GSI strategy. This is a separate engine project, not a Gradle packaging change; it must include CPU execution, binder, process startup, graphics and system-service compatibility.
5. Add ABI/ELF validation and smoke tests to CI. A successful APK build alone is not evidence that a guest boots.
6. Only after the ARM32 engine smoke tests pass, enable the ARM32 APK ABI and run a device boot test.

## Current decision

Do not change `abiFilters` yet and do not start an APK build. No complete, tested ARM32-host engine for Android 10 GSI has been found or implemented in this audit. The next code milestone is the host-binary inventory and a separately testable ARMv7 legacy runtime; Android 10 GSI support remains blocked until its 32-bit-host execution architecture is proven.
