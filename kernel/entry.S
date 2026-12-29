.section .text.entry
.globl _start
_start:                     # OpenSBI jumps here in S-mode
    la sp, stack_top
    la t0, __bss_start
    la t1, __bss_end
1:  bgeu t0, t1, 2f
    sd zero, 0(t0)
    addi t0, t0, 8
    j 1b
2:  call kmain
3:  wfi
    j 3b

.section .bss.stack
.align 12
    .space 16384
stack_top:
