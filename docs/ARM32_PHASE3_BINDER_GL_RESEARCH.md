# ARM32 Phase 3 — Binder / GL source research

Date: 2026-12-04
Target branch: arm32-engine-port

## Result

This investigation found useful upstream material, but did **not** find a drop-in ARM32-host implementation of the legacy KK runtime's `libbinderd_kk.so` or `libglserverd_kk.so`.

### 1. AEmulator's native64 Binder daemon source

Upstream AEmulator contains `native/guest64/21/binderd.c` and `bproto.h`:
- https://github.com/uxazu/AEmulator/blob/3b97ed585e484395c455aca7338d7ddcbf955d9f/native/guest64/21/binderd.c
- https://github.com/uxazu/AEmulator/blob/3b97ed585e484395c455aca7338d7ddcbf955d9d9/native/guest64/21/bproto.h

The source is a userspace Binder implementation for the native64 guest path. Its wire structs and protocol are designed around 64-bit fields and the paired guest front-end in `bclient.c`. It is **not** the legacy KK daemon and cannot safely be renamed or dropped in as `libbinderd_kk.so`. A 32-bit-host port would need an explicit fixed-width wire ABI and matching guest-side protocol, then protocol-level tests.

### 2. SENSES

SENSES is an interesting ARM32 Android guest emulator project (its README describes Android 1.5–7.1.2 guest support):
- https://github.com/Istratii-tech/SENSES

However, its published NOTICE identifies the phone-side binaries as ARM64 (`arm64-v8a`) and explains that the QEMU source build is for an AArch64 Linux host with root. Its published `qemu/src/guest_binder.c` is the QEMU-side guest Binder shim, not a standalone ARM32-host `binderd` implementation. The NOTICE also says the phone-side program sources are outside the published source distribution. Therefore SENSES is not a ready ARM32-host source drop for this project.

### 3. Super Plus source audit

The AEmulator-Super-Plus audit explicitly lists `libbinderd_kk.so` and `libglserverd_kk.so` among inherited ARM64 binaries without matching source/build scripts in that checkout:
- https://github.com/afonsocarolas/AEmulator-Super-Plus/blob/06981970d3f15a0b1919bc98f3a3c323802c1d3e/docs/license-audit.md

This corroborates that the missing legacy engine sources are not simply hidden in that fork.

### 4. Graphics replacement candidate

AOSP's emulator graphics stack is source-available:
- https://android.googlesource.com/platform/external/qemu/+/emu-master-dev/android/docs/GPU-EMULATION.TXT
- https://android.googlesource.com/platform/external/qemu/+/emu-master-dev/docs/DEVELOPMENT.TXT

It provides a host-side GLES translator/renderer and 32-bit host library layout in the emulator architecture. It is **not binary/protocol-compatible** with AEmulator's legacy KK GL server, so adopting it means integrating the matching guest encoder protocol as a separate graphics backend, not compiling it under the old filename.

## Engineering decision

- Do not copy ARM64 binaries into an ARM32 directory.
- Do not package the native64 Binder daemon as the legacy KK daemon.
- Keep the existing ARM32 ABI gate closed until the Binder and graphics runtime are complete.
- Next implementation task: define a new ARM32-host Binder backend with a fixed-width protocol and a guest-side shim, then validate transactions, object references, file descriptors, death notifications, and thread/looper behavior. In parallel, prototype AOSP goldfish/emugl as a separate GL backend and verify guest protocol compatibility.

## Status

Research and source audit completed for this pass. No new runtime binary was built and no APK boot test was performed. Phase 3 remains open.
