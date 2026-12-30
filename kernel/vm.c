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

// UART and disk registers, kernel only.
int map_devices(uint64_t *t) {
  int perm = PTE_R | PTE_W | PTE_A | PTE_D;
  if (mappages(t, 0x10000000, 0x10000000, PGSIZE, perm)) return -1;
  return mappages(t, VIRTIO, VIRTIO, PGSIZE, perm);
}

void vm_switch(uint64_t *table) {
  asm volatile("sfence.vma");
  asm volatile("csrw satp, %0" : : "r"((8UL << 60) | ((uint64_t)table >> 12)));
  asm volatile("sfence.vma");
}

void vm_init(void) {
  kernel_table = kalloc();
  if (!kernel_table) panic("no memory");
  if (map_devices(kernel_table)) panic("map devices");
  if (mappages(kernel_table, 0x80200000, 0x80200000, PHYS_END - 0x80200000,
               PTE_R | PTE_W | PTE_X | PTE_A | PTE_D))
    panic("map kernel");
  vm_switch(kernel_table);
}

// A new address space: empty user memory plus the kernel (no U bit).
uint64_t *user_table(void) {
  uint64_t *t = kalloc();
  if (!t) return 0;
  t[2] = kernel_table[2];        // share the kernel's lower-level tables
  if (map_devices(t)) {
    user_free(t);
    return 0;
  }
  return t;
}

// Copy-on-write: share every page, and make writable ones read-only in both.
int user_copy(uint64_t *to, uint64_t *from) {
  for (uint64_t va = 0; va < USER_TOP; va += PGSIZE) {
    uint64_t *e = walk(from, va, 0);
    if (!e || !(*e & PTE_U)) continue;
    char *src = (char *)((*e >> 10) << 12);
#ifdef EAGER_FORK                       // the old way, kept for comparison
    char *page = kalloc();
    if (!page) return -1;
    for (int i = 0; i < PGSIZE; i++) page[i] = src[i];
    if (mappages(to, va, (uint64_t)page, PGSIZE, *e & 0x3FF)) {
      kfree(page);
      return -1;
    }
#else
    if (*e & PTE_W) *e = (*e & ~(uint64_t)PTE_W) | PTE_COW;
    if (mappages(to, va, (uint64_t)src, PGSIZE, *e & 0x3FF)) return -1;
    kref(src);
#endif
  }
  asm volatile("sfence.vma");           // the parent's entries changed
  return 0;
}

// A write hit a shared page: give this process its own writable copy.
int cow_fault(uint64_t *table, uint64_t va) {
  if (va >= USER_TOP) return -1;
  uint64_t *e = walk(table, va, 0);
  int need = PTE_V | PTE_U | PTE_COW;
  if (!e || (*e & need) != (uint64_t)need) return -1;
  char *old = (char *)((*e >> 10) << 12);
  uint64_t perm = (*e & 0x3FF & ~(uint64_t)PTE_COW) | PTE_W;
  if (krefcount(old) > 1) {
    char *page = kalloc();
    if (!page) return -1;
    for (int i = 0; i < PGSIZE; i++) page[i] = old[i];
    kfree(old);
    old = page;
  }
  *e = (((uint64_t)old >> 12) << 10) | perm;
  asm volatile("sfence.vma");
  return 0;
}

// Free user pages and this process's own tables. t[2] belongs to the kernel.
void user_free(uint64_t *t) {
  for (uint64_t va = 0; va < USER_TOP; va += PGSIZE) {
    uint64_t *e = walk(t, va, 0);
    if (e && (*e & PTE_U)) kfree((void *)((*e >> 10) << 12));
  }
  if (t[0] & PTE_V) {
    uint64_t *mid = (uint64_t *)((t[0] >> 10) << 12);
    for (int i = 0; i < 512; i++)
      if (mid[i] & PTE_V) kfree((void *)((mid[i] >> 10) << 12));
    kfree(mid);
  }
  kfree(t);
}

// Kernel address of a user byte, or 0 if the user may not access it.
char *user_byte(uint64_t *table, uint64_t va, int perm) {
  if (va >= USER_TOP) return 0;
  uint64_t *e = walk(table, va, 0);
  int need = PTE_V | PTE_U | perm;
  // the kernel writing for a user must also break sharing
  if (e && (perm & PTE_W) && (*e & PTE_COW) && cow_fault(table, va)) return 0;
  if (!e || (*e & need) != (uint64_t)need) return 0;
  return (char *)(((*e >> 10) << 12) + va % PGSIZE);
}
