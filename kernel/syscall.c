#include "kernel.h"

// Never trust a user pointer: every byte must be on a readable user page.
static long sys_write(uint64_t va, uint64_t len) {
  if (len > PGSIZE) return -1;
  for (uint64_t i = 0; i < len; i++) {
    uint64_t a = va + i;
    if (a >= 0x40000000) return -1;
    uint64_t *e = walk(kernel_table, a, 0);
    if (!e || (*e & (1 | 2 | 16)) != (1 | 2 | 16)) return -1;
    uart_putc(*(char *)(((*e >> 10) << 12) + a % PGSIZE));
  }
  return len;
}

void syscall(struct frame *f) {
  if (f->a7 == 1) f->a0 = sys_write(f->a0, f->a1);
  else if (f->a7 == 2) thread_exit();
  else if (f->a7 == 3) yield();
  else f->a0 = -1;
}
