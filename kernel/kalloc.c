/* Free-list page allocator with reference counts, so pages can be shared. */
#include "kernel.h"
extern char kernel_end[];
struct page { struct page *next; };
static struct page *freelist;
static uint8_t refs[(PHYS_END - 0x80000000UL) / PGSIZE];
static uint64_t nfree;

static uint8_t *ref(void *p) { return &refs[((uint64_t)p - 0x80000000UL) / PGSIZE]; }

void kref(void *p) { (*ref(p))++; }
int krefcount(void *p) { return *ref(p); }
uint64_t kfree_pages(void) { return nfree; }

void kfree(void *p) {             // drop one reference; free at zero
  uint64_t a = (uint64_t)p;
  if (a % PGSIZE || a < (uint64_t)kernel_end || a >= PHYS_END) panic("kfree");
  if (*ref(p) > 1) { (*ref(p))--; return; }
  *ref(p) = 0;
  struct page *pg = p;
  pg->next = freelist;
  freelist = pg;
  nfree++;
}

void *kalloc(void) {
  struct page *pg = freelist;
  if (!pg) return 0;
  freelist = pg->next;
  nfree--;
  *ref(pg) = 1;
  uint64_t *w = (uint64_t *)pg;
  for (int i = 0; i < PGSIZE / 8; i++) w[i] = 0;
  return pg;
}

void kalloc_init(void) {
  for (uint64_t a = (uint64_t)kernel_end; a + PGSIZE <= PHYS_END; a += PGSIZE)
    kfree((void *)a);
}
