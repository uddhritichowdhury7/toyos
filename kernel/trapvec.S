# Saves caller-saved registers, calls trap(), restores them.
# Kernel traps only: user mode needs a separate path (stage 3).
.macro EACH op
    \op ra,0(sp)
    \op t0,8(sp)
    \op t1,16(sp)
    \op t2,24(sp)
    \op a0,32(sp)
    \op a1,40(sp)
    \op a2,48(sp)
    \op a3,56(sp)
    \op a4,64(sp)
    \op a5,72(sp)
    \op a6,80(sp)
    \op a7,88(sp)
    \op t3,96(sp)
    \op t4,104(sp)
    \op t5,112(sp)
    \op t6,120(sp)
.endm
.globl trapvec
.align 4
trapvec:
    addi sp, sp, -128
    EACH sd
    call trap
    EACH ld
    addi sp, sp, 128
    sret
