#include "kernel.h"
#define TICK 1000000UL
void trapvec(void);

static void set_timer(void) {
  uint64_t now;
  asm volatile("rdtime %0" : "=r"(now));
  register uint64_t a0 asm("a0") = now + TICK;
  register uint64_t a6 asm("a6") = 0;
  register uint64_t a7 asm("a7") = 0x54494D45;
  asm volatile("ecall" : "+r"(a0) : "r"(a6), "r"(a7) : "a1", "memory");
}

void trap_init(void) {
  asm volatile("csrw sscratch, zero");
  asm volatile("csrw stvec, %0" : : "r"(trapvec));
  set_timer();
  asm volatile("csrs sie, %0" : : "r"(1UL << 5));
}

void trap(struct frame *f) {
  uint64_t cause, addr;
  asm volatile("csrr %0, scause" : "=r"(cause));
  asm volatile("csrr %0, stval" : "=r"(addr));
  int from_user = !(f->sstatus & 0x100);

  if (cause == ((1UL << 63) | 5)) {
    set_timer();
    if (from_user) yield();       // time slice is over
  } else if (from_user && cause == 8) {
    f->sepc += 4;                 // resume after the ecall
    syscall(f);
  } else if (from_user && cause == 15 && cow_fault(current->table, addr) == 0) {
    // copy made; the store runs again
  } else if (from_user) {
    kprintf("process %d killed: scause=%p address=%p\n", current->pid, cause, addr);
    proc_exit();
  } else {
    kprintf("scause=%p sepc=%p bad address=%p\n", cause, f->sepc, addr);
    panic("unexpected trap");
  }
}
