#include "kernel.h"
#define MAX_THREADS 4

struct context { uint64_t ra, sp, s[12]; };
void swtch(struct context *old, struct context *new);

static struct context ctx[MAX_THREADS];
static void (*entry[MAX_THREADS])(void);
static int count = 1;          // thread 0 is kmain
static int current;

static void thread_start(void) {
  asm volatile("csrs sstatus, %0" : : "r"(1UL << 1));  // interrupts on
  entry[current]();
  for (;;) asm volatile("wfi");
}

void thread_create(void (*fn)(void)) {
  if (count == MAX_THREADS) panic("too many threads");
  char *stack = kalloc();
  if (!stack) panic("no stack");
  entry[count] = fn;
  ctx[count].ra = (uint64_t)thread_start;
  ctx[count].sp = (uint64_t)(stack + PGSIZE);
  count++;
}

void yield(void) {             // round-robin
  int old = current;
  current = (current + 1) % count;
  if (current != old) swtch(&ctx[old], &ctx[current]);
}