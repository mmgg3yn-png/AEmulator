#define _GNU_SOURCE
#include "arm32_syscall_trap.h"

#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/prctl.h>
#include <ucontext.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <sys/syscall.h>

#ifndef AUDIT_ARCH_ARM
#define AUDIT_ARCH_ARM 0x40000028u
#endif
#ifndef SECCOMP_RET_KILL_PROCESS
#define SECCOMP_RET_KILL_PROCESS SECCOMP_RET_KILL
#endif

static aemu32_syscall_hook_fn g_hook;
extern long aemu32_raw_syscall6(long nr, long a0, long a1, long a2, long a3, long a4, long a5);
extern char aemu32_raw_syscall_begin[];
extern char aemu32_raw_syscall_end[];

static void aemu32_sigsys(int signo, siginfo_t *info, void *opaque) {
    (void)signo;
    (void)info;
    ucontext_t *uc = (ucontext_t *)opaque;
    const uint32_t nr = (uint32_t)uc->uc_mcontext.arm_r7;
    uint32_t args[6] = {
        (uint32_t)uc->uc_mcontext.arm_r0,
        (uint32_t)uc->uc_mcontext.arm_r1,
        (uint32_t)uc->uc_mcontext.arm_r2,
        (uint32_t)uc->uc_mcontext.arm_r3,
        (uint32_t)uc->uc_mcontext.arm_r4,
        (uint32_t)uc->uc_mcontext.arm_r5
    };

    long result = AEMU32_SYSCALL_UNHANDLED;
    if ((nr == AEMU32_NR_IOCTL || nr == AEMU32_NR_OPENAT) && g_hook)
        result = g_hook(nr, args);
    if (result == AEMU32_SYSCALL_UNHANDLED)
        result = aemu32_raw_syscall6((long)nr, args[0], args[1], args[2], args[3], args[4], args[5]);

    /* ARM EABI returns syscall results in r0; the kernel resumes after svc. */
    uc->uc_mcontext.arm_r0 = (unsigned long)(uint32_t)result;
}

int aemu32_install_syscall_trap(aemu32_syscall_hook_fn hook) {
#if !defined(__arm__) || defined(__aarch64__)
    (void)hook;
    errno = ENOTSUP;
    return -1;
#else
    if (!hook) { errno = EINVAL; return -1; }
    struct sigaction sa;
    sa.sa_sigaction = aemu32_sigsys;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    if (sigaction(SIGSYS, &sa, 0) != 0) return -1;

    const uint32_t raw_begin = (uint32_t)(uintptr_t)aemu32_raw_syscall_begin;
    const uint32_t raw_end = (uint32_t)(uintptr_t)aemu32_raw_syscall_end;
    struct sock_filter filter[] = {
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, arch)),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_ARM, 1, 0),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_KILL_PROCESS),

        /* The raw syscall trampoline is the only code allowed to issue passthrough syscalls. */
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, 12),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0, 0, 2),
        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, 8),
        BPF_JUMP(BPF_JMP | BPF_JGE | BPF_K, raw_begin, 0, 2),
        BPF_JUMP(BPF_JMP | BPF_JGE | BPF_K, raw_end, 1, 0),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),

        BPF_STMT(BPF_LD | BPF_W | BPF_ABS, offsetof(struct seccomp_data, nr)),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AEMU32_NR_IOCTL, 1, 0),
        BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, AEMU32_NR_OPENAT, 0, 1),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_TRAP),
        BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW)
    };
    struct sock_fprog prog = {
        .len = (unsigned short)(sizeof(filter) / sizeof(filter[0])),
        .filter = filter
    };

    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) return -1;
    g_hook = hook;
    if (prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog) != 0) {
        g_hook = 0;
        return -1;
    }
    return 0;
#endif
}
