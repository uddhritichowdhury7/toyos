// Loads the ELF programs that are built into the kernel (see programs.S).
#include "kernel.h"

struct ehdr {
  uint8_t ident[16]; uint16_t type, machine; uint32_t version;
  uint64_t entry, phoff, shoff; uint32_t flags;
  uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};
struct phdr {
  uint32_t type, flags;
  uint64_t offset, vaddr, paddr, filesz, memsz, align;
};
extern char sh_elf[], hello_elf[], forktest_elf[], spy_elf[], cowtest_elf[];
static struct { const char *name; char *image; } programs[] = {
  {"sh", sh_elf}, {"hello", hello_elf}, {"forktest", forktest_elf}, {"spy", spy_elf},
  {"cowtest", cowtest_elf},
};

static int same(const char *a, const char *b) {
  while (*a && *a == *b) a++, b++;
  return *a == *b;
}

static char *page_at(uint64_t *table, uint64_t va, int perm) {
  uint64_t *e = walk(table, va, 1);
  if (!e) return 0;
  if (*e & PTE_V) { *e |= perm; return (char *)((*e >> 10) << 12); }
  char *page = kalloc();
  if (!page) return 0;
  *e = (((uint64_t)page >> 12) << 10) | perm | PTE_V | PTE_U | PTE_A | PTE_D;
  return page;
}

// Returns the entry address, or 0 on failure.
uint64_t load_program(uint64_t *table, const char *name) {
  char *image = 0;
  for (unsigned i = 0; i < sizeof(programs) / sizeof(programs[0]); i++)
    if (same(name, programs[i].name)) image = programs[i].image;
  if (!image) return 0;

  struct ehdr *h = (struct ehdr *)image;
  struct phdr *ph = (struct phdr *)(image + h->phoff);
  for (int i = 0; i < h->phnum; i++, ph++) {
    if (ph->type != 1) continue;                  // 1 = loadable segment
    if (ph->vaddr + ph->memsz > USER_TOP - PGSIZE) return 0;
    int perm = (ph->flags & 4 ? PTE_R : 0) | (ph->flags & 2 ? PTE_W : 0) |
               (ph->flags & 1 ? PTE_X : 0);
    for (uint64_t off = 0; off < ph->memsz; off++) {
      uint64_t va = ph->vaddr + off;
      char *page = page_at(table, va - va % PGSIZE, perm);
      if (!page) return 0;
      if (off < ph->filesz) page[va % PGSIZE] = image[ph->offset + off];
    }
  }
  if (!page_at(table, USER_TOP - PGSIZE, PTE_R | PTE_W)) return 0;   // stack
  return h->entry;
}
