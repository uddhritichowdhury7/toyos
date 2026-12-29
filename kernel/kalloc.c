/* Free-list physical page allocator. */
#include "kernel.h"
extern char kernel_end[];
struct page { struct page *next; };
static struct page *freelist;

void kfree(void *p) {
  uint64_t a = (uint64_t)p;
  if (a % PGSIZE || a < (uint64_t)kernel_end || a >= PHYS_END) panic("kfree");
  struct page *pg = p;
  pg->next = freelist;
  freelist = pg;
}
void *kalloc(void) {
  struct page *pg = freelist;
  if (!pg) return 0;
  freelist = pg->next;
  uint64_t *w = (uint64_t *)pg;
  for (int i = 0; i < PGSIZE / 8; i++) w[i] = 0;
  return pg;
}
void kalloc_init(void) {
  for (uint64_t a = (uint64_t)kernel_end; a + PGSIZE <= PHYS_END; a += PGSIZE)
    kfree((void *)a);
}
