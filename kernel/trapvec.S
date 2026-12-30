# sscratch is 0 in the kernel, and the kernel stack top while in user mode.
# Frame layout matches struct frame (272 bytes).
.macro REGS op
    \op ra,0(sp)
    \op gp,16(sp)
    \op tp,24(sp)
    \op t0,32(sp)
    \op t1,40(sp)
    \op t2,48(sp)
    \op s0,56(sp)
    \op s1,64(sp)
    \op a0,72(sp)
    \op a1,80(sp)
    \op a2,88(sp)
    \op a3,96(sp)
    \op a4,104(sp)
    \op a5,112(sp)
    \op a6,120(sp)
    \op a7,128(sp)
    \op s2,136(sp)
    \op s3,144(sp)
    \op s4,152(sp)
    \op s5,160(sp)
    \op s6,168(sp)
    \op s7,176(sp)
    \op s8,184(sp)
    \op s9,192(sp)
    \op s10,200(sp)
    \op s11,208(sp)
    \op t3,216(sp)
    \op t4,224(sp)
    \op t5,232(sp)
    \op t6,240(sp)
.endm

.globl trapvec, trapret
.align 4
trapvec:
    csrrw sp, sscratch, sp      # from user: sp = kernel stack
    bnez sp, 1f
    csrrw sp, sscratch, sp      # from kernel: undo the swap
1:  addi sp, sp, -272
    REGS sd
    csrrw t0, sscratch, zero    # user sp, or 0 if from kernel
    bnez t0, 2f
    addi t0, sp, 272            # kernel sp before the trap
2:  sd t0, 8(sp)
    csrr t0, sepc
    sd t0, 248(sp)
    csrr t0, sstatus
    sd t0, 256(sp)
    mv a0, sp
    call trap
trapret:                        # also where a forked child starts
    ld t0, 248(sp)
    csrw sepc, t0
    ld t0, 256(sp)
    csrw sstatus, t0
    andi t0, t0, 0x100          # SPP set: returning to the kernel
    bnez t0, 3f
    addi t0, sp, 272
    csrw sscratch, t0
3:  REGS ld
    ld sp, 8(sp)
    sret
