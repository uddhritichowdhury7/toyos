#include "kernel.h"
#define CODE 0x1000UL
extern char user_start[], user_hello[], user_spy[], user_end[];

static void map_user_page(uint64_t va, void *page, int perm) {
  if (mappages(kernel_table, va, (uint64_t)page, PGSIZE, perm | 16 | 64 | 128))
    panic("map user");            // 16 = user may access
}

static void run_hello(void) { enter_user(CODE + (user_hello - user_start), 0x4000); }
static void run_spy(void)   { enter_user(CODE + (user_spy - user_start), 0x6000); }

void user_init(void) {
  char *code = kalloc(), *s1 = kalloc(), *s2 = kalloc();
  if (!code || !s1 || !s2) panic("no memory");
  for (long i = 0; i < user_end - user_start; i++) code[i] = user_start[i];
  map_user_page(CODE, code, 2 | 8);      // read, execute
  map_user_page(0x3000, s1, 2 | 4);      // stacks: read, write
  map_user_page(0x5000, s2, 2 | 4);
  asm volatile("sfence.vma");
  thread_create(run_hello);
  thread_create(run_spy);
}
