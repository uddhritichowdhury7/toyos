#include "kernel.h"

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