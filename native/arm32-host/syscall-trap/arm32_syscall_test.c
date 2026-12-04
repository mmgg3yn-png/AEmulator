#include "arm32_syscall_trap.h"
#include <stdio.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>

#define TEST_IOCTL _IO('A', 0x32)

static long test_hook(uint32_t nr, const uint32_t args[6]) {
    if (nr == AEMU32_NR_OPENAT) return AEMU32_SYSCALL_UNHANDLED;
    if (nr != AEMU32_NR_IOCTL) return AEMU32_SYSCALL_UNHANDLED;
    if ((int32_t)args[0] != -1 || args[1] != TEST_IOCTL) return -22;
    return 0xA32;
}

int main(void) {
    if (aemu32_install_syscall_trap(test_hook) != 0) {
        perror("aemu32_install_syscall_trap");
        return 2;
    }
    int fd = openat(AT_FDCWD, "/dev/null", O_RDONLY, 0);
    if (fd < 0) { perror("openat passthrough"); return 3; }
    close(fd);
    int rc = ioctl(-1, TEST_IOCTL, 0);
    if (rc != 0xA32) {
        fprintf(stderr, "FAIL: expected 0xA32, got %d\n", rc);
        return 1;
    }
    puts("PASS: ARM EABI openat passthrough + ioctl SIGSYS dispatch + r0 return");
    return 0;
}
