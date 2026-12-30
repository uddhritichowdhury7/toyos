# Two tiny user programs. The kernel copies this block to address 0x1000.
# Syscalls: a7 = number (1 write, 2 exit, 3 yield), a0 and a1 = arguments.
.option norelax
.section .rodata
.align 4
.globl user_start, user_hello, user_spy, user_end
user_start:
user_hello:
    la a0, msg1
    la a1, msg1_end
    sub a1, a1, a0
    li a7, 1
    ecall
    li a7, 3
    ecall
    li a7, 2
    ecall
user_spy:
    la a0, msg2
    la a1, msg2_end
    sub a1, a1, a0
    li a7, 1
    ecall
    li t0, 0x80200000           # kernel memory: this must fault
    ld t1, 0(t0)
    li a7, 2
    ecall
msg1: .ascii "hello from user mode\n"
msg1_end:
msg2: .ascii "spy: trying to read the kernel\n"
msg2_end:
user_end:
