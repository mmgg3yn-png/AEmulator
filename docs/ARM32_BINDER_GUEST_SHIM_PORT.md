# ARM32 Binder guest shim: implementation boundary

## Finding

The API-37 userspace Binder daemon is now cross-compiled for an ARMv7 Android host. Its transport is a private Unix SOCK_SEQPACKET protocol defined in native/arm32-host/binder64/bproto.h.

That daemon is not itself the guest shim. The existing guest-side implementation is native/guest64/37/run64.c, a freestanding AArch64 syscall-interposition runtime. It uses AArch64 syscall numbers, AArch64 signal context/register layouts, and AArch64 startup/linker assumptions. Rebuilding that file for armv7a-linux-androideabi would not produce a valid ARM32 guest runtime.

## What a real ARM32 guest shim must do

1. Intercept guest open/openat("/dev/binder") and create one SOCK_SEQPACKET connection per guest thread.
2. Send the exact HELLO record (PID, TID, process-main marker and stable process key).
3. Translate Binder ioctl(BINDER_WRITE_READ) buffers, including command streams, transaction payloads, offsets, FD passing and large payload memfds.
4. Preserve the selected guest Binder ABI exactly: pointer width, binder_size_t, binder_uintptr_t, transaction struct layout, ioctl encodings and alignment must be derived from the actual Android guest headers/configuration. The label ARM32-BINDER64 alone is not enough to infer every userspace structure.
5. Convert daemon replies back into the guest's expected BR_* stream and implement buffer-free notifications.
6. Intercept close, poll/epoll and process/thread teardown so daemon state is released correctly.

## Why no fake shim is being added

A small library that only connects to the socket and sends HELLO can pass a transport smoke test, but it cannot make Android Binder work. Calling that a completed guest shim would be misleading and could break guest startup. The current daemon's smoke test proves only HELLO + nonblocking READ/F_AGAIN; it does not validate real Binder transactions.

## Required inputs for a correct port

- The exact guest image's linux/android/binder.h (or equivalent AOSP header revision).
- The guest build's Binder ABI configuration, including BINDER_IPC_32BIT if present.
- A real ARM32 guest process/runtime entry point that can intercept syscalls, or a designed ARM32 equivalent of run64.c.


## ABI compatibility correction (2026-12-04)

The first Binder32 ABI helper was only a model of the `BINDER_IPC_32BIT`
UAPI. It must not be interpreted as the ABI consumed by the API-37 daemon.
The daemon and `native/guest64/37/bclient.c` currently use the 64-bit Binder
command stream (`BINDER_WRITE_READ=0xc0306201`,
`BC_TRANSACTION=0x40406300`, `BR_TRANSACTION=0x80407202`) and 64-bit
transaction pointers/sizes. A true `BINDER_IPC_32BIT` stream instead has
`BINDER_WRITE_READ=0xc0186201`, `BC_TRANSACTION=0x40286300`, and
`BR_TRANSACTION=0x80287202`.

The ABI matrix test now checks both layouts and proves these command streams
are different. It also exposed and corrected two bad encodings in the initial
32-bit helper: `BINDER_SET_CONTEXT_MGR` and `BINDER_THREAD_EXIT` are
write-direction ioctls with a 4-byte argument, not no-argument ioctls.
`BINDER_SET_CONTEXT_MGR_EXT` is size-dependent too. The UAPI protocol
version is 7 when `BINDER_IPC_32BIT` is enabled (versus 8 for the default
64-bit mode).

This is a correctness guard, not an implementation of the missing guest shim.
The ARM32 host ELF target does not determine the guest Binder UAPI. Before
selecting the 32-bit or 64-bit mode, the guest image's Binder header/build
configuration must be read. The API-37 daemon currently has no 32-bit command
stream decoder, so a 32-bit Binder guest cannot use it directly.

## Current status

- ARM32 host daemon: built and ELF-verified.
- Daemon basic socket handshake: CI smoke test passed.
- ARM32 guest syscall interposer: not implemented.
- Binder transaction/FD/large-buffer round trip: not tested.
- Android guest boot: not tested.

Do not enable the ARM32 APK ABI or mark phase 3 complete until the guest-side interposer and end-to-end tests exist.