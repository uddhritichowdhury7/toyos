#include "kernel.h"
void kmain(void) {
  kprintf("toyos booting\n");
  kalloc_init();
  void *a = kalloc(), *b = kalloc();
  if (!a || !b || a == b) panic("kalloc test");
  kfree(a); kfree(b);
  kprintf("kalloc ok\n");
  trap_init();
  for (;;) asm volatile("wfi");
}
