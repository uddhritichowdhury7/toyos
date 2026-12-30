#include "kernel.h"
#define NPROC 8

void swtch(struct context *old, struct context *new);
void trapret(void);

static struct proc procs[NPROC];
static struct context sched_ctx;
static int next_pid = 1;
struct proc *current;

static struct proc *alloc_proc(void) {
  for (struct proc *p = procs; p < procs + NPROC; p++) {
    if (p->state != UNUSED) continue;
    p->kstack = kalloc();
    if (!p->kstack) return 0;
    p->pid = next_pid++;
    p->parent = 0;
    // first switch to p "returns" into trapret with a frame on its stack
    p->ctx.sp = (uint64_t)(p->kstack + PGSIZE - sizeof(struct frame));
    p->ctx.ra = (uint64_t)trapret;
    return p;
  }
  return 0;
}

static void free_proc(struct proc *p) {
  user_free(p->table);
  kfree(p->kstack);
  p->state = UNUSED;
}

void proc_init(void) {           // the first process is the shell
  struct proc *p = alloc_proc();
  if (!p || !(p->table = user_table())) panic("no first process");
  struct frame *f = (struct frame *)p->ctx.sp;
  f->sepc = load_program(p->table, "sh");
  if (!f->sepc) panic("cannot load shell");
  f->sp = USER_TOP;
  f->sstatus = 1UL << 5;         // SPP = user, interrupts on after sret
  p->state = RUNNABLE;
}

int proc_fork(struct frame *f) {
  struct proc *p = alloc_proc();
  if (!p) return -1;
  p->table = user_table();
  if (!p->table) { kfree(p->kstack); return -1; }
  if (user_copy(p->table, current->table)) { free_proc(p); return -1; }
  struct frame *child = (struct frame *)p->ctx.sp;
  *child = *f;
  child->a0 = 0;                 // fork returns 0 in the child
  p->parent = current;
  p->state = RUNNABLE;
  return p->pid;
}

int proc_exec(const char *name, struct frame *f) {
  uint64_t *table = user_table();
  if (!table) return -1;
  uint64_t entry = load_program(table, name);
  if (!entry) { user_free(table); return -1; }   // old program keeps running
  uint64_t *old = current->table;
  current->table = table;
  vm_switch(table);
  user_free(old);
  f->sepc = entry;
  f->sp = USER_TOP;
  return 0;
}

int proc_wait(void) {
  for (;;) {
    int children = 0;
    for (struct proc *p = procs; p < procs + NPROC; p++) {
      if (p->state == UNUSED || p->parent != current) continue;
      children = 1;
      if (p->state == ZOMBIE) {
        int pid = p->pid;
        free_proc(p);
        return pid;
      }
    }
    if (!children) return -1;
    yield();
  }
}

void proc_exit(void) {
  for (struct proc *p = procs; p < procs + NPROC; p++)
    if (p->parent == current) p->parent = 0;     // orphans
  current->state = ZOMBIE;
  yield();
  panic("zombie ran");
}

void yield(void) { swtch(&current->ctx, &sched_ctx); }

void scheduler(void) {
  for (;;) {
    int ran = 0;
    asm volatile("csrs sstatus, %0" : : "r"(1UL << 1));   // let the timer in
    asm volatile("csrc sstatus, %0" : : "r"(1UL << 1));
    for (struct proc *p = procs; p < procs + NPROC; p++) {
      if (p->state == ZOMBIE && !p->parent) free_proc(p);
      if (p->state != RUNNABLE) continue;
      current = p;
      vm_switch(p->table);
      swtch(&sched_ctx, &p->ctx);
      vm_switch(kernel_table);   // never stay on a table we may free
      current = 0;
      ran = 1;
    }
    if (!ran) asm volatile("wfi");
  }
}
