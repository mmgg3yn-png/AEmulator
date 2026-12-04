.syntax unified
.arm
.text
.align 2

/* The seccomp filter allows svc only from this small trampoline. */
.global aemu32_raw_syscall6
.global aemu32_raw_syscall_begin
.global aemu32_raw_syscall_end
.type aemu32_raw_syscall6, %function

aemu32_raw_syscall_begin:
aemu32_raw_syscall6:
    push {r4-r7, lr}
    mov  r7, r0
    mov  r0, r1
    mov  r1, r2
    mov  r2, r3
    ldr  r3, [sp, #20]
    ldr  r4, [sp, #24]
    ldr  r5, [sp, #28]
    svc  #0
    pop  {r4-r7, pc}
aemu32_raw_syscall_end:
.size aemu32_raw_syscall6, .-aemu32_raw_syscall6
