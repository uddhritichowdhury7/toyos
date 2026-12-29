#include "kernel.h"

int vpn(uint64_t va, int level);
uint64_t *walk(uint64_t *table, uint64_t va, int alloc);

void kmain(void) {
  kprintf("toyos booting\n");
  kprintf("%d %d %d\n", vpn(0x80200000, 2), vpn(0x80200000, 1), vpn(0x80200000, 0));
  kalloc_init();
  void *a = kalloc(), *b = kalloc();
  if (!a || !b || a == b) panic("kalloc test");
  kfree(a); kfree(b);
  kprintf("kalloc ok\n");

  uint64_t *top = kalloc();
  if (!top) panic("no memory");
  uint64_t *e = walk(top, 0x80200000, 1);
  if (!e || e != walk(top, 0x80200000, 0)) panic("walk test");
  kprintf("walk ok\n");

  trap_init();
  for (;;) asm volatile("wfi");
}