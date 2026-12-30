#include "kernel.h"
// a7 = number: 1 write, 2 exit, 3 yield, 4 read, 5 fork, 6 exec, 7 wait,
// 8 writefile, 9 readfile, 10 remove, 11 list, 12 free pages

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

static char filebuf[FS_MAX];   // safe: the kernel is never preempted

static int get_name(uint64_t va, char *name) {
  for (int i = 0; i < FS_NAME; i++) {
    char *p = user_byte(current->table, va + i, PTE_R);
    if (!p) return -1;
    name[i] = *p;
    if (!name[i]) return 0;
  }
  return -1;
}

static long sys_writefile(uint64_t path, uint64_t va, uint64_t len) {
  char name[FS_NAME];
  if (get_name(path, name) || len > FS_MAX) return -1;
  for (uint64_t i = 0; i < len; i++) {
    char *p = user_byte(current->table, va + i, PTE_R);
    if (!p) return -1;
    filebuf[i] = *p;
  }
  return fs_write(name, filebuf, len);
}

static long sys_readfile(uint64_t path, uint64_t va, uint64_t max) {
  char name[FS_NAME];
  if (get_name(path, name)) return -1;
  int n = fs_read(name, filebuf, max < FS_MAX ? max : FS_MAX);
  for (int i = 0; i < n; i++) {
    char *p = user_byte(current->table, va + i, PTE_W);
    if (!p) return -1;
    *p = filebuf[i];
  }
  return n;
}

static long sys_remove(uint64_t path) {
  char name[FS_NAME];
  return get_name(path, name) ? -1 : fs_remove(name);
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
    case 8: f->a0 = sys_writefile(f->a0, f->a1, f->a2); break;
    case 9: f->a0 = sys_readfile(f->a0, f->a1, f->a2); break;
    case 10: f->a0 = sys_remove(f->a0); break;
    case 11: fs_list(); break;
    case 12: f->a0 = kfree_pages(); break;
    default: f->a0 = -1;
  }
}
