#include "kernel.h"

uint64_t *kernel_table;

int vpn(uint64_t va, int level) {
  int shift = 12 + 9 * level;
  return (va >> shift) & 0x1FF;
}

uint64_t *walk(uint64_t *table, uint64_t va, int alloc) {
  for (int level = 2; level > 0; level--) {
    uint64_t *entry = &table[vpn(va, level)];
    if (*entry & 1) {
      table = (uint64_t *)((*entry >> 10) << 12);
    } else {
      if (!alloc) return 0;
      table = kalloc();
      if (!table) return 0;
      *entry = (((uint64_t)table >> 12) << 10) | 1;
    }
  }
  return &table[vpn(va, 0)];
}

// va, pa and size must be multiples of 4096
int mappages(uint64_t *table, uint64_t va, uint64_t pa, uint64_t size, int perm) {
  for (uint64_t off = 0; off < size; off += PGSIZE) {
    uint64_t *entry = walk(table, va + off, 1);
    if (!entry) return -1;
    *entry = (((pa + off) >> 12) << 10) | perm | 1;
  }
  return 0;
}

void vm_init(void) {
  uint64_t *top = kalloc();
  if (!top) panic("no memory");
  // 2 = read, 4 = write, 8 = execute, 64 = accessed, 128 = dirty
  if (mappages(top, 0x10000000, 0x10000000, PGSIZE, 2 | 4 | 64 | 128))
    panic("map uart");
  if (mappages(top, 0x80200000, 0x80200000, PHYS_END - 0x80200000,
               2 | 4 | 8 | 64 | 128))
    panic("map kernel");
  uint64_t satp = (8UL << 60) | ((uint64_t)top >> 12);  // 8 = Sv39
  kernel_table = top;
  asm volatile("sfence.vma");
  asm volatile("csrw satp, %0" : : "r"(satp));
  asm volatile("sfence.vma");
}
