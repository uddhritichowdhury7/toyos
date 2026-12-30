#include "kernel.h"

void vm_init(void);
void thread_create(void (*fn)(void));
extern volatile int ticks;

static void worker(const char *name) {
  int last = -1;
  while (ticks < 20) {
    int now = ticks;
    if (now != last) {
      kprintf("thread %s at tick %d\n", name, now);
      last = now;
    }
  }
}
static void thread_a(void) { worker("A"); }
static void thread_b(void) { worker("B"); }
static void thread_c(void) { worker("C"); }

void kmain(void) {
  kprintf("toyos booting\n");
  kalloc_init();
  kprintf("kalloc ok\n");
  vm_init();
  kprintf("paging on\n");
  thread_create(thread_a);
  thread_create(thread_b);
  thread_create(thread_c);
  trap_init();
  for (;;) asm volatile("wfi");
}