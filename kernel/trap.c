#include "kernel.h"
#define TICK 1000000UL          /* 0.1 s on QEMU's 10 MHz clock */
void trapvec(void);
static int ticks;

static void set_timer(void) {   /* SBI TIME extension */
  uint64_t now;
  asm volatile("rdtime %0" : "=r"(now));
  register uint64_t a0 asm("a0") = now + TICK;
  register uint64_t a6 asm("a6") = 0;
  register uint64_t a7 asm("a7") = 0x54494D45;
  asm volatile("ecall" : "+r"(a0) : "r"(a6), "r"(a7) : "a1", "memory");
}
void trap_init(void) {
  asm volatile("csrw stvec, %0" : : "r"(trapvec));
  set_timer();
  asm volatile("csrs sie, %0" : : "r"(1UL << 5));      /* timer */
  asm volatile("csrs sstatus, %0" : : "r"(1UL << 1));  /* global */
}
void trap(void) {
  uint64_t cause, epc;
  asm volatile("csrr %0, scause" : "=r"(cause));
  asm volatile("csrr %0, sepc" : "=r"(epc));
  if (cause == ((1UL << 63) | 5)) {
    if (++ticks <= 3) kprintf("tick %d\n", ticks);
    set_timer();
  } else {
    kprintf("scause=%p sepc=%p\n", cause, epc);
    panic("unexpected trap");
  }
}
