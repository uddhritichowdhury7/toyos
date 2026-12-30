#include "kernel.h"
// a7 = number: 1 write, 2 exit, 3 yield, 4 read, 5 fork, 6 exec, 7 wait

// Never trust a user pointer: every byte is checked.
static long sys_write(uint64_t va, uint64_t len) {
  if (len > PGSIZE) return -1;
  for (uint64_t i = 0; i < len; i++) {
    char *p = user_byte(current->table, va + i, PTE_R);
    if (!p) return -1;
    uart_putc(*p);
  }
  return len;
}

static long sys_read(uint64_t va) {          // one character
  int c;
  while ((c = uart_getc()) < 0) yield();
  char *p = user_byte(current->table, va, PTE_W);
  if (!p) return -1;
  *p = c;
  return 1;
}

static long sys_exec(uint64_t va, struct frame *f) {
  char name[16];
  for (int i = 0; i < 16; i++) {
    char *p = user_byte(current->table, va + i, PTE_R);
    if (!p) return -1;
    name[i] = *p;
    if (!name[i]) return proc_exec(name, f);
  }
  return -1;
}

void syscall(struct frame *f) {
  switch (f->a7) {
    case 1: f->a0 = sys_write(f->a0, f->a1); break;
    case 2: proc_exit(); break;
    case 3: yield(); break;
    case 4: f->a0 = sys_read(f->a0); break;
    case 5: f->a0 = proc_fork(f); break;
    case 6: f->a0 = sys_exec(f->a0, f); break;
    case 7: f->a0 = proc_wait(); break;
    default: f->a0 = -1;
  }
}
