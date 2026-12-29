#include "kernel.h"

int vpn(uint64_t va, int level);

void kmain(void) {
  kprintf("toyos booting\n");
  kprintf("%d %d %d\n", vpn(0x80200000, 2), vpn(0x80200000, 1), vpn(0x80200000, 0));
  kalloc_init();
  void *a = kalloc(), *b = kalloc();
  if (!a || !b || a == b) panic("kalloc test");
  kfree(a); kfree(b);
  kprintf("kalloc ok\n");
  trap_init();
  for (;;) asm volatile("wfi");
}