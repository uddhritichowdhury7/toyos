#include "kernel.h"

uint64_t *walk(uint64_t *table, uint64_t va, int alloc);
int mappages(uint64_t *table, uint64_t va, uint64_t pa, uint64_t size, int perm);

void kmain(void) {
  kprintf("toyos booting\n");
  kalloc_init();
  kprintf("kalloc ok\n");

  uint64_t *top = kalloc();
  if (!top) panic("no memory");
  // map the UART to its own address: 2 = read, 4 = write
  if (mappages(top, 0x10000000, 0x10000000, PGSIZE, 2 | 4) != 0) panic("mappages");
  uint64_t *e = walk(top, 0x10000000, 0);
  if (!e || (*e >> 10) << 12 != 0x10000000 || (*e & 7) != 7) panic("map test");
  kprintf("map ok\n");

  trap_init();
  for (;;) asm volatile("wfi");
}