#include "kernel.h"
#define TICK 1000000UL
void trapvec(void);
void yield(void);
volatile int ticks;

static void set_timer(void) {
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
  asm volatile("csrs sie, %0" : : "r"(1UL << 5));
  asm volatile("csrs sstatus, %0" : : "r"(1UL << 1));
}

void trap(void) {
  uint64_t cause, epc, status;
  asm volatile("csrr %0, scause" : "=r"(cause));
  asm volatile("csrr %0, sepc" : "=r"(epc));
  asm volatile("csrr %0, sstatus" : "=r"(status));
  if (cause == ((1UL << 63) | 5)) {
    if (++ticks <= 3) kprintf("tick %d\n", ticks);
    set_timer();
    yield();   // other threads trap too, so restore our own values after
    asm volatile("csrw sepc, %0" : : "r"(epc));
    asm volatile("csrw sstatus, %0" : : "r"(status));
  } else {
    uint64_t addr;
    asm volatile("csrr %0, stval" : "=r"(addr));
    kprintf("scause=%p sepc=%p bad address=%p\n", cause, epc, addr);
    panic("unexpected trap");
  }
}