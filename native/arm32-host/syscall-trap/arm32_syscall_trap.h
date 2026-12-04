#ifndef AEMU32_SYSCALL_TRAP_H
#define AEMU32_SYSCALL_TRAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Linux ARM EABI syscall numbers. */
#define AEMU32_NR_IOCTL 54
#define AEMU32_NR_OPENAT 322
#define AEMU32_SYSCALL_UNHANDLED ((long)0x7fffffffL)

/*
 * Called from the SIGSYS signal handler. The callback must be async-signal-safe:
 * no allocation, locks, stdio, or calls to syscalls trapped by this filter.
 * Return AEMU32_SYSCALL_UNHANDLED to return -ENOSYS to the guest.
 */
typedef long (*aemu32_syscall_hook_fn)(uint32_t nr, const uint32_t args[6]);

/* Install SIGSYS/seccomp interception for ARM EABI openat and ioctl on this thread. */
int aemu32_install_syscall_trap(aemu32_syscall_hook_fn hook);

#ifdef __cplusplus
}
#endif
#endif
