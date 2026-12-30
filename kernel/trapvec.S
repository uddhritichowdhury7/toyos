# sscratch is 0 in the kernel, and the thread's kernel stack top in user mode.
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
    csrrw sp, sscratch, sp      # from user: sp = kernel stack
    bnez sp, 1f
    csrrw sp, sscratch, sp      # from kernel: undo the swap
1:  addi sp, sp, -144
    EACH sd
    csrrw t0, sscratch, zero    # user sp, or 0 if from kernel
    sd t0, 128(sp)
    mv a0, sp
    call trap
    csrr t0, sstatus
    andi t0, t0, 0x100          # SPP: 1 = returning to kernel
    bnez t0, 2f
    addi t0, sp, 144
    csrw sscratch, t0
    EACH ld
    ld sp, 128(sp)
    sret
2:  EACH ld
    addi sp, sp, 144
    sret

# enter_user(pc, user_sp): first jump into user mode
.globl enter_user
enter_user:
    csrci sstatus, 2            # no interrupts while switching
    csrw sscratch, sp
    csrw sepc, a0
    li t0, 0x100
    csrc sstatus, t0            # SPP = user
    li t0, 0x20
    csrs sstatus, t0            # interrupts on after sret
    mv sp, a1
    sret
