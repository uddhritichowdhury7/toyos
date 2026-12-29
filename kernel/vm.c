#include "kernel.h"

int vpn(uint64_t va, int level) {
  int shift = 12 + 9 * level;
  return (va >> shift) & 0x1FF;
}

uint64_t *walk(uint64_t *table, uint64_t va, int alloc) {
  for (int level = 2; level > 0; level--) {
    uint64_t *entry = &table[vpn(va, level)];
    if (*entry & 1) {                  // next table exists
      table = (uint64_t *)((*entry >> 10) << 12);
    } else {                           // it is missing
      if (!alloc) return 0;
      table = kalloc();
      if (!table) return 0;
      *entry = (((uint64_t)table >> 12) << 10) | 1;
    }
  }
  return &table[vpn(va, 0)];
}